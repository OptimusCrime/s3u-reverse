// Host versions (S3RE_HOST_CRT, docs/standalone_plan.md "The host's C
// runtime") of the MSVC 6.0 C runtime's stdio functions the game uses.
//
// A file the host opens is a HostFile: an MSVC 6 FILE header (0x20 bytes,
// what game code may read: credits_view reads _flag's _IOERR after fread)
// followed by today's FILE*. The header's _flag carries the original's
// bits (_IOREAD 1, _IOWRT 2, _IORW 0x80, _IOEOF 0x10, _IOERR 0x20, the
// commit bit 0x4000); its buffer fields stay empty, today's stream does
// the buffering. String FILEs (_IOSTRG 0x40, sprintf / sscanf) are the
// original's own structures and handled exactly like the original.
//
//   0x00621543 fopen(name, mode): _fsopen(..., _SH_DENYNO) -> _openfile
//              0x628167: the first mode character r / w / a (anything
//              else: null), then '+', 't', 'b', 'c', 'n', 'D', 'R', 'S',
//              'T' until the end, an unknown or a repeated (conflicting)
//              one, which ends the mode without an error; _flag =
//              _commode (0) | _IOREAD / _IOWRT or _IORW | commit.
//   0x00621459 fclose: a string FILE: _flag = 0, EOF; else the stream
//              closed (EOF on failure), _flag = 0.
//   0x0062166d fread, 0x00621993 fseek (origin other than 0..2 or a
//              closed FILE: EINVAL, -1; clears _IOEOF; a "+" stream loses
//              _IOREAD / _IOWRT), 0x00621810 ftell.
//   0x006214d6 fprintf: the text formatted by _output 0x624cb0 (our
//              verified printf engine) into a string FILE, then written;
//              &_iob[1] / &_iob[2] write to today's stdout / stderr.
//   0x00624b98 _flsbuf, 0x0062839f _filbuf, 0x0062c1af _ungetc_lk: the
//              buffer refills of putc / getc / ungetc: string FILEs as in
//              the original (sprintf's end of buffer, sscanf's end of
//              text); for a HostFile one character through today's stream.

#include "game/call.h"
#include "game/globals.h"
#include "host/host_mode.h"
#include "log.h"
#include "msvc6/host_crt.h"
#include "test/difftest.h"

#include <windows.h>

#include <algorithm>
#include <cerrno>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_set>
#include <vector>

namespace s3re::msvc6 {

// Outside the anonymous namespace: other files call the host's stdio functions (S3RE_CALL).
// The MSVC 6 FILE.
struct Msvc6File {
    char* ptr;            // +0x00 _ptr
    std::int32_t cnt;     // +0x04 _cnt
    char* base;           // +0x08 _base
    std::int32_t flag;    // +0x0c _flag
    std::int32_t file;    // +0x10 _file
    std::int32_t charbuf; // +0x14 _charbuf
    std::int32_t bufsiz;  // +0x18 _bufsiz
    char* tmpfname;       // +0x1c _tmpfname
};
static_assert(sizeof(Msvc6File) == 0x20);

namespace {

constexpr std::int32_t kRead = 0x0001;         // _IOREAD
constexpr std::int32_t kWrite = 0x0002;        // _IOWRT
constexpr std::int32_t kOwnBuffer = 0x0008;    // _IOMYBUF
constexpr std::int32_t kEof = 0x0010;          // _IOEOF
constexpr std::int32_t kError = 0x0020;        // _IOERR
constexpr std::int32_t kString = 0x0040;       // _IOSTRG
constexpr std::int32_t kReadWrite = 0x0080;    // _IORW
constexpr std::int32_t kCommit = 0x4000;       // _IOCOMMIT
constexpr std::int32_t kEndOfFile = -1;        // EOF
constexpr std::int32_t kBufferSize = 0x1000;   // _INTERNAL_BUFSIZ

struct HostFile {
    Msvc6File header;
    std::FILE* stream;
};

std::mutex g_filesLock;
std::unordered_set<Msvc6File*>& OpenFiles() {
    static std::unordered_set<Msvc6File*> files;
    return files;
}

// The today's stream behind a FILE: a HostFile's, or stdout / stderr for
// &_iob[1] / &_iob[2]; null for anything else.
std::FILE* StreamOf(Msvc6File* file) {
    if (file == reinterpret_cast<Msvc6File*>(&game::g_crtStdout)) {
        return stdout;
    }
    if (file == reinterpret_cast<Msvc6File*>(&game::g_crtStderr)) {
        return stderr;
    }
    std::lock_guard<std::mutex> guard(g_filesLock);
    if (OpenFiles().count(file) == 0) {
        return nullptr;
    }
    return reinterpret_cast<HostFile*>(file)->stream;
}

// _IOEOF / _IOERR of the header from today's stream.
void SyncFlags(Msvc6File* file, std::FILE* stream) {
    file->flag &= ~(kEof | kError);
    if (std::feof(stream)) {
        file->flag |= kEof;
    }
    if (std::ferror(stream)) {
        file->flag |= kError;
    }
}

}  // namespace

// Purpose: fopen: opens a file as a stream (the credits text, the sync
// dump, PaintLib's trace file).
Msvc6File* __cdecl HostCrt_Fopen(const char* name, const char* mode) {
    std::int32_t streamFlag = 0;  // _commode (0x7e96f4) is 0
    std::string today;
    switch (mode[0]) {
    case 'r': streamFlag |= kRead; break;
    case 'w':
    case 'a': streamFlag |= kWrite; break;
    default: return nullptr;  // the original sets no errno here
    }
    today += mode[0];
    bool plus = false, textOrBinary = false, commitSeen = false, sequentialOrRandom = false;
    bool temporary = false, shortLived = false;
    std::string extra;
    for (const char* p = mode + 1; *p != '\0'; ++p) {
        bool stop = false;
        switch (*p) {
        case '+':
            if (plus) {
                stop = true;
            } else {
                plus = true;
                streamFlag = (streamFlag & ~(kRead | kWrite)) | kReadWrite;
            }
            break;
        case 't':
        case 'b':
            if (textOrBinary) {
                stop = true;
            } else {
                textOrBinary = true;
                extra += *p;
            }
            break;
        case 'c':
        case 'n':
            if (commitSeen) {
                stop = true;
            } else {
                commitSeen = true;
                if (*p == 'c') {
                    streamFlag |= kCommit;
                } else {
                    streamFlag &= ~kCommit;
                }
                extra += *p;
            }
            break;
        case 'S':
        case 'R':
            if (sequentialOrRandom) {
                stop = true;
            } else {
                sequentialOrRandom = true;
                extra += *p;
            }
            break;
        case 'D':
            if (temporary) {
                stop = true;
            } else {
                temporary = true;
                extra += *p;
            }
            break;
        case 'T':
            if (shortLived) {
                stop = true;
            } else {
                shortLived = true;
                extra += *p;
            }
            break;
        default: stop = true; break;
        }
        if (stop) {
            break;
        }
    }
    if (plus) {
        today += '+';
    }
    today += extra;
    std::FILE* stream = nullptr;
    const errno_t error = fopen_s(&stream, name, today.c_str());
    if (error != 0 || stream == nullptr) {
        host_crt::SetErrno(error);
        return nullptr;
    }
    auto* file = new HostFile{};
    file->header.flag = streamFlag;
    file->header.file = _fileno(stream);
    file->stream = stream;
    std::lock_guard<std::mutex> guard(g_filesLock);
    OpenFiles().insert(&file->header);
    return &file->header;
}

// Purpose: fclose: closes a stream.
std::int32_t __cdecl HostCrt_Fclose(Msvc6File* file) {
    if ((file->flag & kString) != 0) {
        file->flag = 0;
        return kEndOfFile;
    }
    std::FILE* stream = nullptr;
    {
        std::lock_guard<std::mutex> guard(g_filesLock);
        if (OpenFiles().erase(file) != 0) {
            stream = reinterpret_cast<HostFile*>(file)->stream;
        }
    }
    if (stream == nullptr) {
        file->flag = 0;
        return kEndOfFile;
    }
    const std::int32_t result = std::fclose(stream) == 0 ? 0 : kEndOfFile;
    delete reinterpret_cast<HostFile*>(file);
    return result;
}

// Purpose: fread: reads items from a stream.
std::uint32_t __cdecl HostCrt_Fread(void* buffer, std::uint32_t size, std::uint32_t count, Msvc6File* file) {
    std::FILE* stream = StreamOf(file);
    if (size == 0 || count == 0 || stream == nullptr) {
        return 0;
    }
    if ((file->flag & kReadWrite) != 0) {
        file->flag |= kRead;
    }
    const std::size_t read = std::fread(buffer, size, count, stream);
    SyncFlags(file, stream);
    return static_cast<std::uint32_t>(read);
}

// Purpose: fseek: moves a stream's position (the credits text's size).
std::int32_t __cdecl HostCrt_Fseek(Msvc6File* file, std::int32_t offset, std::int32_t origin) {
    std::FILE* stream = StreamOf(file);
    if ((file->flag & (kRead | kWrite | kReadWrite)) == 0 || origin < SEEK_SET || origin > SEEK_END ||
        stream == nullptr) {
        host_crt::SetErrno(host_crt::kErrnoInvalid);
        return -1;
    }
    file->flag &= ~kEof;
    if ((file->flag & kReadWrite) != 0) {
        file->flag &= ~(kRead | kWrite);
    }
    if (std::fseek(stream, offset, origin) != 0) {
        host_crt::SetErrno(errno);
        return -1;
    }
    return 0;
}

// Purpose: ftell: a stream's position.
std::int32_t __cdecl HostCrt_Ftell(Msvc6File* file) {
    std::FILE* stream = StreamOf(file);
    if (stream == nullptr) {
        host_crt::SetErrno(host_crt::kErrnoInvalid);
        return -1;
    }
    const long position = std::ftell(stream);
    if (position < 0) {
        host_crt::SetErrno(errno);
    }
    return position;
}

// Our replacement called here (S3RE_CALL, game/call.h; msvc6/crt_output.cpp).
// Its FILE struct is this file's Msvc6File, so it is called with this
// file's function type.
struct OutputFile;
std::int32_t __cdecl Crt_Output(OutputFile* stream, const char* format, char* argptr);

namespace {

using OutputFn = std::int32_t(__cdecl*)(Msvc6File* stream, const char* format, va_list arguments);
const auto CrtOutput = S3RE_CALL_AS(0x00624cb0, Crt_Output, OutputFn);  // _output (verified, crt_output.cpp)

constexpr std::int32_t kStringWrite = kWrite | kString;
constexpr std::uint32_t kFirstFormatSize = 512;

}  // namespace

// Purpose: fprintf: formatted text to a stream (the sync dump, PaintLib's
// trace, libpng's messages on stderr).
std::int32_t __cdecl HostCrt_Fprintf(Msvc6File* file, const char* format, ...) {
    std::FILE* stream = StreamOf(file);
    if (stream == nullptr) {
        return -1;
    }
    va_list arguments;
    va_start(arguments, format);
    std::vector<char> text(kFirstFormatSize);
    std::int32_t length;
    for (;;) {
        Msvc6File string{};
        string.ptr = text.data();
        string.base = text.data();
        string.cnt = static_cast<std::int32_t>(text.size());
        string.bufsiz = string.cnt;
        string.flag = kStringWrite;
        length = CrtOutput(&string, format, arguments);
        if (length >= 0 && static_cast<std::size_t>(length) < text.size()) {
            break;
        }
        text.resize(text.size() * 2);
    }
    va_end(arguments);
    if ((file->flag & kReadWrite) != 0) {
        file->flag |= kWrite;
    }
    const std::size_t written = std::fwrite(text.data(), 1, static_cast<std::size_t>(length), stream);
    SyncFlags(file, stream);
    return written == static_cast<std::size_t>(length) ? length : -1;
}

namespace {

std::int32_t PutThrough(std::uint32_t character, Msvc6File* file, std::FILE* stream) {
    const int result = std::fputc(static_cast<int>(character & 0xff), stream);
    SyncFlags(file, stream);
    return result == EOF ? kEndOfFile : static_cast<std::int32_t>(character & 0xff);
}

}  // namespace

// Purpose: _flsbuf: putc's slow path (sprintf: a full string buffer is an
// error).
std::int32_t __cdecl HostCrt_Flsbuf(std::uint32_t character, Msvc6File* file) {
    std::int32_t flag = file->flag;
    if ((flag & (kWrite | kReadWrite)) == 0 || (flag & kString) != 0) {
        file->flag = flag | kError;
        return kEndOfFile;
    }
    if ((flag & kRead) != 0) {
        file->cnt = 0;
        if ((flag & kEof) == 0) {
            file->flag = flag | kError;
            return kEndOfFile;
        }
        file->ptr = file->base;
        flag &= ~kRead;
        file->flag = flag;
    }
    file->cnt = 0;
    file->flag = (file->flag & ~kEof) | kWrite;
    std::FILE* stream = StreamOf(file);
    if (stream == nullptr) {
        file->flag |= kError;
        return kEndOfFile;
    }
    return PutThrough(character, file, stream);
}

// Purpose: _filbuf: getc's slow path (sscanf: the end of the text).
std::int32_t __cdecl HostCrt_Filbuf(Msvc6File* file) {
    const std::int32_t flag = file->flag;
    if ((flag & (kRead | kWrite | kReadWrite)) == 0 || (flag & kString) != 0) {
        return kEndOfFile;
    }
    if ((flag & kWrite) != 0) {
        file->flag = flag | kError;
        return kEndOfFile;
    }
    file->flag = flag | kRead;
    std::FILE* stream = StreamOf(file);
    if (stream == nullptr) {
        file->cnt = 0;
        file->flag |= kError;
        return kEndOfFile;
    }
    const int c = std::fgetc(stream);
    file->cnt = 0;
    SyncFlags(file, stream);
    return c == EOF ? kEndOfFile : c;
}

namespace {

// _getbuf 0x62b7c5: a buffer for a FILE without one (the host heap).
void GetBuffer(Msvc6File* file) {
    auto* buffer = static_cast<char*>(host_crt::Allocate(kBufferSize));
    if (buffer != nullptr) {
        file->flag |= kOwnBuffer;
        file->bufsiz = kBufferSize;
        file->base = buffer;
    } else {
        constexpr std::int32_t kNoBuffer = 0x0004;  // _IONBF
        file->flag |= kNoBuffer;
        file->base = reinterpret_cast<char*>(&file->charbuf);
        file->bufsiz = 2;
    }
    file->ptr = file->base;
    file->cnt = 0;
}

}  // namespace

// Purpose: ungetc without the lock: puts a character back (sscanf's look
// ahead).
std::int32_t __cdecl HostCrt_UngetcLocked(std::int32_t character, Msvc6File* file) {
    if (character == kEndOfFile) {
        return kEndOfFile;
    }
    const std::int32_t flag = file->flag;
    if ((flag & kRead) == 0 && ((flag & kReadWrite) == 0 || (flag & kWrite) != 0)) {
        return kEndOfFile;
    }
    if (std::FILE* stream = StreamOf(file); stream != nullptr && (flag & kString) == 0) {
        const int result = std::ungetc(character & 0xff, stream);
        if (result == EOF) {
            return kEndOfFile;
        }
        file->flag = (file->flag & ~kEof) | kRead;
        return character & 0xff;
    }
    if (file->base == nullptr) {
        GetBuffer(file);
    }
    if (file->ptr == file->base) {
        if (file->cnt != 0) {
            return kEndOfFile;
        }
        ++file->ptr;
    }
    if ((file->flag & kString) != 0) {
        --file->ptr;
        if (*file->ptr != static_cast<char>(character)) {
            ++file->ptr;
            return kEndOfFile;
        }
    } else {
        --file->ptr;
        *file->ptr = static_cast<char>(character);
    }
    ++file->cnt;
    file->flag = (file->flag & ~kEof) | kRead;
    return character & 0xff;
}

S3RE_HOST_CRT(0x00621543, fopen, HostCrt_Fopen);
S3RE_HOST_CRT(0x00621459, fclose, HostCrt_Fclose);
S3RE_HOST_CRT(0x0062166d, fread, HostCrt_Fread);
S3RE_HOST_CRT(0x00621993, fseek, HostCrt_Fseek);
S3RE_HOST_CRT(0x00621810, ftell, HostCrt_Ftell);
S3RE_HOST_CRT(0x006214d6, fprintf, HostCrt_Fprintf);
S3RE_HOST_CRT(0x00624b98, _flsbuf, HostCrt_Flsbuf);
S3RE_HOST_CRT(0x0062839f, _filbuf, HostCrt_Filbuf);
S3RE_HOST_CRT(0x0062c1af, _ungetc_lk, HostCrt_UngetcLocked);


#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the original stdio (with the injected build's original C runtime)
// and the host versions on the same files in a temporary folder. The FILE
// structures differ (the original's are buffered), so the comparison is of
// what callers see: null or not, errno, the _flag bits read, read bytes,
// positions, return values and the bytes written. String FILEs are compared
// field by field.

namespace {

using FopenFn = Msvc6File*(__cdecl*)(const char* name, const char* mode);
using FcloseFn = std::int32_t(__cdecl*)(Msvc6File* file);
using FreadFn = std::uint32_t(__cdecl*)(void* buffer, std::uint32_t size, std::uint32_t count, Msvc6File* file);
using FseekFn = std::int32_t(__cdecl*)(Msvc6File* file, std::int32_t offset, std::int32_t origin);
using FtellFn = std::int32_t(__cdecl*)(Msvc6File* file);
using FprintfFn = std::int32_t(__cdecl*)(Msvc6File* file, const char* format, ...);
using FlsbufFn = std::int32_t(__cdecl*)(std::uint32_t character, Msvc6File* file);
using FilbufFn = std::int32_t(__cdecl*)(Msvc6File* file);
using UngetcFn = std::int32_t(__cdecl*)(std::int32_t character, Msvc6File* file);

struct StdioFunctions {
    FopenFn fopen;
    FcloseFn fclose;
    FreadFn fread;
    FseekFn fseek;
    FtellFn ftell;
    FprintfFn fprintf;
    std::int32_t& (*errnoOf)();
};

std::int32_t& OriginalErrnoRef() {
    return CrtGetPtd()->errnoValue;
}
std::int32_t& HostErrnoRef() {
    return host_crt::CurrentThreadData()->errnoValue;
}

const StdioFunctions kOriginalStdio{reinterpret_cast<FopenFn>(0x00621543), reinterpret_cast<FcloseFn>(0x00621459),
                                    reinterpret_cast<FreadFn>(0x0062166d), reinterpret_cast<FseekFn>(0x00621993),
                                    reinterpret_cast<FtellFn>(0x00621810), reinterpret_cast<FprintfFn>(0x006214d6),
                                    &OriginalErrnoRef};
const StdioFunctions kHostStdio{&HostCrt_Fopen, &HostCrt_Fclose, &HostCrt_Fread, &HostCrt_Fseek,
                                &HostCrt_Ftell, &HostCrt_Fprintf, &HostErrnoRef};

// The _flag bits callers see (the original's buffer bits _IOMYBUF,
// _IOYOURBUF, ... are its own).
constexpr std::int32_t kVisibleFlags = kRead | kWrite | kEof | kError | kString | kReadWrite | kCommit;

std::string TempFolder() {
    char base[MAX_PATH];
    GetTempPathA(MAX_PATH, base);
    std::string folder = std::string(base) + "s3re_hostcrt_stdio_" + std::to_string(GetCurrentProcessId());
    CreateDirectoryA(folder.c_str(), nullptr);
    return folder;
}

void RemoveFolder(const std::string& folder) {
    WIN32_FIND_DATAA data;
    const HANDLE find = FindFirstFileA((folder + "\\*").c_str(), &data);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
                DeleteFileA((folder + "\\" + data.cFileName).c_str());
            }
        } while (FindNextFileA(find, &data));
        FindClose(find);
    }
    RemoveDirectoryA(folder.c_str());
}

std::string ReadWhole(const std::string& path) {
    std::string bytes;
    const HANDLE handle = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                      OPEN_EXISTING, 0, nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
        return "(missing)";
    }
    char chunk[4096];
    DWORD got = 0;
    while (ReadFile(handle, chunk, sizeof(chunk), &got, nullptr) && got != 0) {
        bytes.append(chunk, got);
    }
    CloseHandle(handle);
    return bytes;
}

void WriteWhole(const std::string& path, const std::string& bytes) {
    const HANDLE handle = CreateFileA(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    DWORD written = 0;
    WriteFile(handle, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr);
    CloseHandle(handle);
}

void Note(std::string& log, const char* format, ...) {
    char line[512];
    va_list arguments;
    va_start(arguments, format);
    std::vsnprintf(line, sizeof(line), format, arguments);
    va_end(arguments);
    log += line;
    log += '\n';
}

// One scenario on a set of functions in its own folder; everything seen,
// as text.
std::string RunStdio(const StdioFunctions& f, const std::string& folder) {
    std::string log;
    const std::string missing = folder + "\\missing\\none.txt";
    f.errnoOf() = 0;
    Note(log, "open missing: %d errno %d", f.fopen(missing.c_str(), "r") != nullptr, f.errnoOf());

    // Modes: what opens, the flags, then closed.
    static const char* const kModes[] = {"w",  "wb",  "w+",  "a",   "a+t",  "r",   "rb",  "r+",   "rt",  "x",
                                         "",   "rw",  "r+b", "wbc", "wcn",  "w++", "wbt", "rtb+", "aS",  "wR",
                                         "wT", "r?b", "a+b", "w+c", "rbbb", "rSR", "wTT", "wbn",  "+r",  "W"};
    const std::string modeFile = folder + "\\modes.txt";
    WriteWhole(modeFile, "mode test\r\n");
    for (const char* mode : kModes) {
        f.errnoOf() = 0;
        Msvc6File* file = f.fopen(modeFile.c_str(), mode);
        Note(log, "mode '%s': %d flags 0x%x errno %d", mode, file != nullptr,
             file != nullptr ? (file->flag & kVisibleFlags) : 0, file != nullptr ? 0 : f.errnoOf());  // errno after a success is not defined
        if (file != nullptr) {
            Note(log, "  close %d flag 0x%x", f.fclose(file), file->flag);
        }
        WriteWhole(modeFile, "mode test\r\n");
    }

    // Writing with fprintf, text and binary.
    static const char kLong[] =
        "0123456789abcdefghijklmnopqrstuvwxyz0123456789abcdefghijklmnopqrstuvwxyz0123456789abcdefghijklmnop";
    for (const char* mode : {"w", "wb", "a+t"}) {
        const std::string path = folder + "\\printed_" + (mode[1] == 'b' ? "b" : mode[1] == '+' ? "a" : "t") + ".txt";
        Msvc6File* file = f.fopen(path.c_str(), mode);
        if (file == nullptr) {
            Note(log, "printed %s: not opened", mode);
            continue;
        }
        std::int32_t total = 0;
        total += f.fprintf(file, "line %d: %s %5.2f %c\n", 1, "text", 3.25, 'x');
        total += f.fprintf(file, "%s\r\n%%|%-8s|%08x|%u\n", "crlf", "left", 0xbeef, 4000000000u);
        for (int k = 0; k < 40; ++k) {
            total += f.fprintf(file, "%s%s%d\n", kLong, kLong, k);  // longer than the first format buffer
        }
        total += f.fprintf(file, "%s", "");
        total += f.fprintf(file, "\x1a after ctrl-z\n");
        Note(log, "printed %s: total %d flag 0x%x ftell %d", mode, total, file->flag & kVisibleFlags, f.ftell(file));
        Note(log, "  close %d", f.fclose(file));
        const std::string bytes = ReadWhole(path);
        Note(log, "  bytes %u hash %u", static_cast<unsigned>(bytes.size()),
             static_cast<unsigned>(std::hash<std::string>{}(bytes)));
    }

    // Reading the way the credits view does (fseek end, ftell, fseek set,
    // fread of the size), text and binary, also past the end.
    std::string content = "first\r\nsecond\nthird\r\r\n";
    for (int k = 0; k < 300; ++k) {
        content += "row " + std::to_string(k) + (k % 3 == 0 ? "\r\n" : "\n");
    }
    content += "end\x1a after";
    const std::string readFile = folder + "\\read.txt";
    WriteWhole(readFile, content);
    for (const char* mode : {"r", "rb", "r+", "rt"}) {
        Msvc6File* file = f.fopen(readFile.c_str(), mode);
        if (file == nullptr) {
            Note(log, "read %s: not opened", mode);
            continue;
        }
        Note(log, "read %s: seek end %d", mode, f.fseek(file, 0, SEEK_END));
        const std::int32_t size = f.ftell(file);
        Note(log, "  size %d flag 0x%x", size, file->flag & kVisibleFlags);
        Note(log, "  seek set %d flag 0x%x", f.fseek(file, 0, SEEK_SET), file->flag & kVisibleFlags);
        std::vector<char> buffer(static_cast<std::size_t>(size) + 64, '#');
        const std::uint32_t got = f.fread(buffer.data(), 1, static_cast<std::uint32_t>(size), file);
        Note(log, "  fread %u flag 0x%x ftell %d", got, file->flag & kVisibleFlags, f.ftell(file));
        Note(log, "  hash %u", static_cast<unsigned>(std::hash<std::string>{}(std::string(buffer.data(), buffer.size()))));
        Note(log, "  seek cur -5 %d ftell %d", f.fseek(file, -5, SEEK_CUR), f.ftell(file));
        char small[16] = {};
        Note(log, "  fread 4x3 %u '%.12s' flag 0x%x", f.fread(small, 4, 3, file), small, file->flag & kVisibleFlags);
        Note(log, "  fread 0 %u", f.fread(small, 0, 3, file));
        f.errnoOf() = 0;
        Note(log, "  seek origin 3 %d errno %d", f.fseek(file, 0, 3), f.errnoOf());
        f.errnoOf() = 0;
        Note(log, "  seek before start %d", f.fseek(file, -100, SEEK_SET));
        Note(log, "  seek 10 %d ftell %d", f.fseek(file, 10, SEEK_SET), f.ftell(file));
        Note(log, "  close %d", f.fclose(file));
    }

    // A write-only stream read: an error.
    {
        Msvc6File* file = f.fopen((folder + "\\wo.txt").c_str(), "w");
        char small[8];
        Note(log, "read write-only %u flag 0x%x", f.fread(small, 1, 4, file), file->flag & kVisibleFlags);
        f.fclose(file);
    }

    // fclose of a string FILE.
    Msvc6File string{};
    char text[8] = "abc";
    string.ptr = text;
    string.base = text;
    string.cnt = 3;
    string.flag = kRead | kString;
    Note(log, "close string %d flag 0x%x", f.fclose(&string), string.flag);
    return log;
}

void ReportLogDifference(test::Context& ctx, const std::string& a, const std::string& b) {
    std::size_t at = 0;
    while (at < a.size() && at < b.size() && a[at] == b[at]) {
        ++at;
    }
    const std::size_t from = a.rfind('\n', at) == std::string::npos ? 0 : a.rfind('\n', at) + 1;
    ctx.Fail(__FILE__, __LINE__, "stdio differs:\n  original: %.160s\n  host:     %.160s", a.c_str() + from,
             b.c_str() + std::min(from, b.size()));
}

void CompareStdio(test::Context& ctx, const StdioFunctions& host) {
    const std::string folderA = TempFolder() + "_a";
    const std::string folderB = TempFolder() + "_b";
    CreateDirectoryA(folderA.c_str(), nullptr);
    CreateDirectoryA(folderB.c_str(), nullptr);
    const std::string original = RunStdio(kOriginalStdio, folderA);
    const std::string ours = RunStdio(host, folderB);
    if (original != ours) {
        ReportLogDifference(ctx, original, ours);
    }
    RemoveFolder(folderA);
    RemoveFolder(folderB);
    RemoveFolder(TempFolder());
}

// Deliberately wrong: fread that leaves the end-of-file flag alone.
std::uint32_t __cdecl WrongFread(void* buffer, std::uint32_t size, std::uint32_t count, Msvc6File* file) {
    const std::int32_t before = file->flag & kEof;
    const std::uint32_t read = HostCrt_Fread(buffer, size, count, file);
    file->flag = (file->flag & ~kEof) | before;
    return read;
}

// Deliberately wrong: fopen that ignores '+'.
Msvc6File* __cdecl WrongFopen(const char* name, const char* mode) {
    Msvc6File* file = HostCrt_Fopen(name, mode);
    if (file != nullptr && (file->flag & kReadWrite) != 0) {
        file->flag = (file->flag & ~kReadWrite) | (mode[0] == 'r' ? kRead : kWrite);
    }
    return file;
}

// String FILEs: _flsbuf, _filbuf and _ungetc_lk on the same structures.
struct StringFunctions {
    FlsbufFn flsbuf;
    FilbufFn filbuf;
    UngetcFn ungetc;
};

const StringFunctions kOriginalString{reinterpret_cast<FlsbufFn>(0x00624b98), reinterpret_cast<FilbufFn>(0x0062839f),
                                      reinterpret_cast<UngetcFn>(0x0062c1af)};
const StringFunctions kHostString{&HostCrt_Flsbuf, &HostCrt_Filbuf, &HostCrt_UngetcLocked};

struct StringCase {
    Msvc6File file;
    char buffer[24];
};

// A string FILE (or a FILE whose flags make the functions return before
// they touch a handle) over the case's buffer.
void RandomStringFile(test::Rng& rng, StringCase& c, int function) {
    for (char& b : c.buffer) {
        b = static_cast<char>('a' + rng.Below(4));
    }
    static const std::int32_t kStringFlags[] = {kString | kRead,  kString | kWrite, kString | kReadWrite,
                                                kString | kRead | kEof, kString,   kString | kWrite | kEof,
                                                kString | kReadWrite | kWrite, kString | kRead | kError};
    // Flags without _IOSTRG that return before any handle is used.
    static const std::int32_t kFlsbufSafe[] = {0, kRead, kEof, kRead | kEof};
    static const std::int32_t kFilbufSafe[] = {0, kWrite, kWrite | kEof, kWrite | kReadWrite, kEof};
    static const std::int32_t kUngetcAny[] = {0, kRead, kWrite, kReadWrite, kReadWrite | kWrite, kRead | kEof,
                                              kRead | kError, kReadWrite | kRead};
    std::int32_t flag;
    if (rng.Chance(2, 3)) {
        flag = kStringFlags[rng.Below(8)];
    } else if (function == 0) {
        flag = kFlsbufSafe[rng.Below(4)];
    } else if (function == 1) {
        flag = kFilbufSafe[rng.Below(5)];
    } else {
        flag = kUngetcAny[rng.Below(8)];
    }
    if (function == 0 && (flag & kString) == 0 && (flag & (kWrite | kReadWrite)) != 0) {
        flag |= kString;
    }
    c.file = {};
    c.file.flag = flag | (rng.Chance(1, 4) ? kOwnBuffer : 0);
    c.file.base = c.buffer + 4;
    const std::uint32_t at = rng.Below(9);
    c.file.ptr = c.file.base + at;
    c.file.cnt = rng.Chance(1, 3) ? 0 : rng.Range(-2, 8);
    c.file.bufsiz = 16;
    c.file.file = -1;
}

void CompareStringFiles(test::Context& ctx, const StringFunctions& host) {
    test::Rng& rng = ctx.rng();
    for (int i = 0; i < 3000; ++i) {
        const int function = static_cast<int>(rng.Below(3));
        StringCase a;
        RandomStringFile(rng, a, function);
        StringCase b = a;
        b.file.ptr = b.buffer + (a.file.ptr - a.buffer);
        b.file.base = b.buffer + (a.file.base - a.buffer);
        std::int32_t character = rng.Chance(1, 8) ? -1 : static_cast<std::int32_t>('a' + rng.Below(4));
        if (rng.Chance(1, 8)) {
            character |= static_cast<std::int32_t>(rng.Next32() & 0xffffff00u);
        }
        std::int32_t ra, rb;
        switch (function) {
        case 0:
            ra = kOriginalString.flsbuf(static_cast<std::uint32_t>(character), &a.file);
            rb = host.flsbuf(static_cast<std::uint32_t>(character), &b.file);
            break;
        case 1:
            ra = kOriginalString.filbuf(&a.file);
            rb = host.filbuf(&b.file);
            break;
        default:
            ra = kOriginalString.ungetc(character, &a.file);
            rb = host.ungetc(character, &b.file);
            break;
        }
        const bool same = ra == rb && a.file.ptr - a.buffer == b.file.ptr - b.buffer && a.file.cnt == b.file.cnt &&
                          a.file.flag == b.file.flag && a.file.base - a.buffer == b.file.base - b.buffer &&
                          a.file.bufsiz == b.file.bufsiz && std::memcmp(a.buffer, b.buffer, sizeof(a.buffer)) == 0;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "string FILE function %d char 0x%x: result %d/%d flag 0x%x/0x%x cnt %d/%d",
                     function, character, ra, rb, a.file.flag, b.file.flag, a.file.cnt, b.file.cnt);
            return;
        }
    }
}

// Deliberately wrong: ungetc on a string that writes the character back.
std::int32_t __cdecl WrongUngetc(std::int32_t character, Msvc6File* file) {
    if ((file->flag & kString) != 0 && character != kEndOfFile && file->ptr != file->base) {
        const std::int32_t saved = file->flag;
        file->flag &= ~kString;
        const std::int32_t result = HostCrt_UngetcLocked(character, file);
        file->flag = (file->flag & ~kString) | (saved & kString);
        return result;
    }
    return HostCrt_UngetcLocked(character, file);
}

}  // namespace

S3RE_TEST(HostCrtStdio_FilesMatchOriginal) {
    CompareStdio(ctx, kHostStdio);
}

S3RE_TEST(HostCrtStdio_StringFilesMatchOriginal) {
    CompareStringFiles(ctx, kHostString);
}

S3RE_TEST(HostCrtStdio_ComparisonDetectsWrongImplementation) {
    StdioFunctions wrong = kHostStdio;
    wrong.fread = &WrongFread;
    test::Context probe(ctx.name(), 0x4C0A3001, true);
    CompareStdio(probe, wrong);
    S3RE_EXPECT(probe.failures() > 0);
    wrong = kHostStdio;
    wrong.fopen = &WrongFopen;
    test::Context probe2(ctx.name(), 0x4C0A3002, true);
    CompareStdio(probe2, wrong);
    S3RE_EXPECT(probe2.failures() > 0);
    StringFunctions wrongString = kHostString;
    wrongString.ungetc = &WrongUngetc;
    test::Context probe3(ctx.name(), 0x4C0A3003, true);
    CompareStringFiles(probe3, wrongString);
    S3RE_EXPECT(probe3.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
