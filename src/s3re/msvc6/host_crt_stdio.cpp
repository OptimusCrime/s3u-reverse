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
#include "msvc6/argument_list.h"
#include "msvc6/crt_file.h"
#include "msvc6/host_crt.h"
#include "msvc6/system_c.h"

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

struct HostFile : Msvc6File {
    system_c::Stream* stream;
};

std::mutex g_filesLock;
std::unordered_set<Msvc6File*>& OpenFiles() {
    static std::unordered_set<Msvc6File*> files;
    return files;
}

// The today's stream behind a FILE: a HostFile's, or stdout / stderr for
// &_iob[1] / &_iob[2]; null for anything else.
system_c::Stream* StreamOf(Msvc6File* file) {
    if (file == &game::g_crtStdout) {
        return system_c::StandardOutput();
    }
    if (file == &game::g_crtStderr) {
        return system_c::StandardError();
    }
    std::lock_guard<std::mutex> guard(g_filesLock);
    if (OpenFiles().count(file) == 0) {
        return nullptr;
    }
    return static_cast<HostFile*>(file)->stream;
}

// _IOEOF / _IOERR of the header from today's stream.
void SyncFlags(Msvc6File* file, system_c::Stream* stream) {
    file->flag &= ~(kEof | kError);
    if (system_c::AtEnd(stream)) {
        file->flag |= kEof;
    }
    if (system_c::Failed(stream)) {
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
    int error = 0;
    system_c::Stream* const stream = system_c::OpenStream(name, today.c_str(), &error);
    if (stream == nullptr) {
        host_crt::SetErrno(error);
        return nullptr;
    }
    auto* file = new HostFile{};
    file->flag = streamFlag;
    file->file = system_c::NumberOf(stream);
    file->stream = stream;
    std::lock_guard<std::mutex> guard(g_filesLock);
    OpenFiles().insert(file);
    return file;
}

// Purpose: fclose: closes a stream.
std::int32_t __cdecl HostCrt_Fclose(Msvc6File* file) {
    if ((file->flag & kString) != 0) {
        file->flag = 0;
        return kEndOfFile;
    }
    system_c::Stream* stream = nullptr;
    {
        std::lock_guard<std::mutex> guard(g_filesLock);
        if (OpenFiles().erase(file) != 0) {
            stream = static_cast<HostFile*>(file)->stream;
        }
    }
    if (stream == nullptr) {
        file->flag = 0;
        return kEndOfFile;
    }
    const std::int32_t result = system_c::CloseStream(stream) == 0 ? 0 : kEndOfFile;
    delete static_cast<HostFile*>(file);
    return result;
}

// Purpose: fread: reads items from a stream.
std::uint32_t __cdecl HostCrt_Fread(void* buffer, std::uint32_t size, std::uint32_t count, Msvc6File* file) {
    system_c::Stream* stream = StreamOf(file);
    if (size == 0 || count == 0 || stream == nullptr) {
        return 0;
    }
    if ((file->flag & kReadWrite) != 0) {
        file->flag |= kRead;
    }
    const std::size_t read = system_c::ReadItems(buffer, size, count, stream);
    SyncFlags(file, stream);
    return static_cast<std::uint32_t>(read);
}

// Purpose: fseek: moves a stream's position (the credits text's size).
std::int32_t __cdecl HostCrt_Fseek(Msvc6File* file, std::int32_t offset, std::int32_t origin) {
    system_c::Stream* stream = StreamOf(file);
    if ((file->flag & (kRead | kWrite | kReadWrite)) == 0 || origin < SEEK_SET || origin > SEEK_END ||
        stream == nullptr) {
        host_crt::SetErrno(host_crt::kErrnoInvalid);
        return -1;
    }
    file->flag &= ~kEof;
    if ((file->flag & kReadWrite) != 0) {
        file->flag &= ~(kRead | kWrite);
    }
    int error = 0;
    if (system_c::SeekStream(stream, offset, origin, &error) != 0) {
        host_crt::SetErrno(error);
        return -1;
    }
    return 0;
}

// Purpose: ftell: a stream's position.
std::int32_t __cdecl HostCrt_Ftell(Msvc6File* file) {
    system_c::Stream* stream = StreamOf(file);
    if (stream == nullptr) {
        host_crt::SetErrno(host_crt::kErrnoInvalid);
        return -1;
    }
    int error = 0;
    const std::int32_t position = system_c::PlaceOf(stream, &error);
    if (position < 0) {
        host_crt::SetErrno(error);
    }
    return position;
}

// Our replacement called here (S3RE_CALL, game/call.h; msvc6/crt_output.cpp).
std::int32_t __cdecl Crt_Output(Msvc6File* stream, const char* format, ArgumentList argptr);

namespace {

const auto CrtOutput = S3RE_CALL(0x00624cb0, Crt_Output);  // _output (verified, crt_output.cpp)

constexpr std::int32_t kStringWrite = kWrite | kString;
constexpr std::uint32_t kFirstFormatSize = 512;

}  // namespace

// Purpose: fprintf: formatted text to a stream (the sync dump, PaintLib's
// trace, libpng's messages on stderr).
std::int32_t __cdecl HostCrt_Fprintf(Msvc6File* file, const char* format, ...) {
    system_c::Stream* stream = StreamOf(file);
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
        length = CrtOutput(&string, format, ListOf(arguments));
        if (length >= 0 && static_cast<std::size_t>(length) < text.size()) {
            break;
        }
        text.resize(text.size() * 2);
    }
    va_end(arguments);
    if ((file->flag & kReadWrite) != 0) {
        file->flag |= kWrite;
    }
    const std::size_t written = system_c::WriteItems(text.data(), 1, static_cast<std::size_t>(length), stream);
    SyncFlags(file, stream);
    return written == static_cast<std::size_t>(length) ? length : -1;
}

namespace {

std::int32_t PutThrough(std::uint32_t character, Msvc6File* file, system_c::Stream* stream) {
    const int result = system_c::WriteCharacter(static_cast<int>(character & 0xff), stream);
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
    system_c::Stream* stream = StreamOf(file);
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
    system_c::Stream* stream = StreamOf(file);
    if (stream == nullptr) {
        file->cnt = 0;
        file->flag |= kError;
        return kEndOfFile;
    }
    const int c = system_c::ReadCharacter(stream);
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
        file->base = file->charbuf;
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
    if (system_c::Stream* stream = StreamOf(file); stream != nullptr && (flag & kString) == 0) {
        const int result = system_c::PutBack(character & 0xff, stream);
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

}  // namespace s3re::msvc6
