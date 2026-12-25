// msvc6/system_c.h without Microsoft's C library: files on our own CreateFileA
// (windows_files.cpp: backslashes, any letter case), with text mode as Microsoft's
// _read and _write have it. What is not there: share modes (nobody is kept
// out of an open file), and a Ctrl-Z at the end of a text file opened for both reading and
// writing is not cut off.

#include "msvc6/system_c.h"

#include "log.h"
#include "platform/platform.h"
#include "windows.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

namespace s3re::system_c {
namespace {

constexpr int kFirstNumber = 3;  // after the standard streams'
constexpr int kStandardOutput = 1;
constexpr int kStandardError = 2;
constexpr char kEndOfText = 0x1a;  // Ctrl-Z ends a text file

struct OpenFileEntry {
    HANDLE handle;
    int flags;
    bool ended = false;  // a Ctrl-Z was read; until the next Seek
};

std::mutex g_lock;
std::map<int, std::shared_ptr<OpenFileEntry>> g_files;

std::shared_ptr<OpenFileEntry> EntryOf(int number) {
    const std::lock_guard<std::mutex> guard(g_lock);
    const auto found = g_files.find(number);
    return found == g_files.end() ? nullptr : found->second;
}

bool MayRead(const OpenFileEntry& file) {
    return (file.flags & kWriteOnly) == 0;
}

bool MayWrite(const OpenFileEntry& file) {
    return (file.flags & (kWriteOnly | kReadWrite)) != 0;
}

int ErrorNumber() {
    switch (GetLastError()) {
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND: return ENOENT;
    case ERROR_ACCESS_DENIED: return EACCES;
    case ERROR_FILE_EXISTS: return EEXIST;
    default: return EINVAL;
    }
}

DWORD ReadBytes(const OpenFileEntry& file, char* buffer, DWORD size) {
    DWORD done = 0;
    ReadFile(file.handle, buffer, size, &done, nullptr);
    return done;
}

}  // namespace

int Open(const char* name, int flags, int /*share*/) {
    DWORD disposition = OPEN_EXISTING;
    if ((flags & kCreate) != 0) {
        disposition = (flags & kExclusive) != 0  ? CREATE_NEW
                      : (flags & kTruncate) != 0 ? CREATE_ALWAYS
                                                 : OPEN_ALWAYS;
    } else if ((flags & kTruncate) != 0) {
        disposition = TRUNCATE_EXISTING;
    }
    const DWORD access = (flags & kReadWrite) != 0 ? GENERIC_READ | GENERIC_WRITE
                         : (flags & kWriteOnly) != 0 ? GENERIC_WRITE
                                                     : GENERIC_READ;
    const HANDLE handle = CreateFileA(name, access, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, disposition,
                                      FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
        errno = ErrorNumber();
        return -1;
    }
    const std::lock_guard<std::mutex> guard(g_lock);
    int number = kFirstNumber;
    while (g_files.count(number) != 0) {
        ++number;
    }
    g_files[number] = std::make_shared<OpenFileEntry>(OpenFileEntry{handle, flags});
    return number;
}

int Close(int number) {
    std::shared_ptr<OpenFileEntry> file;
    {
        const std::lock_guard<std::mutex> guard(g_lock);
        const auto found = g_files.find(number);
        if (found == g_files.end()) {
            errno = EBADF;
            return -1;
        }
        file = found->second;
        g_files.erase(found);
    }
    return CloseHandle(file->handle) ? 0 : -1;
}

int Read(int number, void* buffer, unsigned size) {
    if (size == 0) {
        return 0;
    }
    const auto file = EntryOf(number);
    if (file == nullptr || !MayRead(*file)) {
        errno = EBADF;
        return -1;
    }
    if (file->ended) {
        return 0;
    }
    char* const text = static_cast<char*>(buffer);
    const DWORD read = ReadBytes(*file, text, size);
    if ((file->flags & kText) == 0) {
        return static_cast<int>(read);
    }
    // CR LF becomes LF, in place.
    char* out = text;
    for (DWORD k = 0; k < read; ++k) {
        if (text[k] == kEndOfText) {
            file->ended = true;
            break;
        }
        if (text[k] != '\r') {
            *out++ = text[k];
            continue;
        }
        if (k + 1 < read) {
            if (text[k + 1] == '\n') {
                ++k;
                *out++ = '\n';
            } else {
                *out++ = '\r';
            }
            continue;
        }
        // The last one: what comes after it decides, and stays to be read next unless
        // there would be nothing to return.
        char next = 0;
        if (ReadBytes(*file, &next, 1) == 0) {
            *out++ = '\r';
        } else if (next == '\n' && out == text) {
            *out++ = '\n';
        } else {
            SetFilePointer(file->handle, -1, nullptr, FILE_CURRENT);
            if (next != '\n') {
                *out++ = '\r';
            }
        }
    }
    return static_cast<int>(out - text);
}

int Write(int number, const void* buffer, unsigned size) {
    if (size == 0) {
        return 0;
    }
    if (number == kStandardOutput || number == kStandardError) {
        return static_cast<int>(std::fwrite(buffer, 1, size, number == kStandardOutput ? stdout : stderr));
    }
    const auto file = EntryOf(number);
    if (file == nullptr || !MayWrite(*file)) {
        errno = EBADF;
        return -1;
    }
    if ((file->flags & kAppend) != 0) {
        SetFilePointer(file->handle, 0, nullptr, FILE_END);
    }
    const char* const text = static_cast<const char*>(buffer);
    std::vector<char> lines;
    const char* bytes = text;
    std::size_t length = size;
    if ((file->flags & kText) != 0) {
        lines.reserve(size + size / 16);
        for (unsigned k = 0; k < size; ++k) {
            if (text[k] == '\n') {
                lines.push_back('\r');
            }
            lines.push_back(text[k]);
        }
        bytes = lines.data();
        length = lines.size();
    }
    DWORD done = 0;
    if (!WriteFile(file->handle, bytes, static_cast<DWORD>(length), &done, nullptr) && done == 0) {
        errno = ENOSPC;
        return -1;
    }
    if (done == length) {
        return static_cast<int>(size);
    }
    return static_cast<int>(done - ((file->flags & kText) != 0 ? std::count(bytes, bytes + done, '\r') : 0));
}

long Seek(int number, long offset, int origin) {
    const auto file = EntryOf(number);
    if (file == nullptr) {
        errno = EBADF;
        return -1;
    }
    file->ended = false;  // (also when it fails)
    const DWORD from = origin == SEEK_SET ? FILE_BEGIN : origin == SEEK_CUR ? FILE_CURRENT : FILE_END;
    const DWORD place = SetFilePointer(file->handle, static_cast<LONG>(offset), nullptr, from);
    if (place == 0xffffffff) {
        errno = EINVAL;
        return -1;
    }
    return static_cast<long>(place);
}

bool IsText(int number) {
    const auto file = EntryOf(number);
    return file != nullptr && (file->flags & kText) != 0;
}

// A stream has no buffer of its own: the game reads and writes whole blocks.
struct Stream {
    int number;
    int putBack = EOF;
    bool ended = false;
    bool failed = false;
};

Stream* StandardOutput() {
    static Stream stream{kStandardOutput};
    return &stream;
}

Stream* StandardError() {
    static Stream stream{kStandardError};
    return &stream;
}

Stream* OpenStream(const char* name, const char* mode, int* error) {
    const bool both = std::strchr(mode, '+') != nullptr;
    int flags = both ? kReadWrite : mode[0] == 'r' ? kReadOnly : kWriteOnly;
    if (mode[0] != 'r') {
        flags |= kCreate | (mode[0] == 'w' ? kTruncate : kAppend);
    }
    flags |= std::strchr(mode, 'b') != nullptr ? kBinary : kText;
    const int number = Open(name, flags, kDenyNone);
    *error = number < 0 ? errno : 0;
    return number < 0 ? nullptr : new Stream{number};
}

int CloseStream(Stream* stream) {
    const int result = Close(stream->number);
    delete stream;
    return result == 0 ? 0 : EOF;
}

int NumberOf(Stream* stream) {
    return stream->number;
}

std::size_t ReadItems(void* buffer, std::size_t size, std::size_t count, Stream* stream) {
    char* const out = static_cast<char*>(buffer);
    const std::size_t wanted = size * count;
    std::size_t done = 0;
    if (wanted != 0 && stream->putBack != EOF) {
        out[done++] = static_cast<char>(stream->putBack);
        stream->putBack = EOF;
    }
    while (done < wanted) {
        const int read = Read(stream->number, out + done, static_cast<unsigned>(wanted - done));
        if (read <= 0) {
            (read == 0 ? stream->ended : stream->failed) = true;
            break;
        }
        done += static_cast<std::size_t>(read);
    }
    return size == 0 ? 0 : done / size;
}

std::size_t WriteItems(const void* buffer, std::size_t size, std::size_t count, Stream* stream) {
    if (size == 0 || count == 0) {
        return 0;
    }
    const int written = Write(stream->number, buffer, static_cast<unsigned>(size * count));
    if (written < 0 || static_cast<std::size_t>(written) != size * count) {
        stream->failed = true;
    }
    return written < 0 ? 0 : static_cast<std::size_t>(written) / size;
}

int SeekStream(Stream* stream, long offset, int origin, int* error) {
    if (origin == SEEK_CUR && stream->putBack != EOF) {
        --offset;
    }
    stream->putBack = EOF;
    stream->ended = false;
    const long place = Seek(stream->number, offset, origin);
    *error = place < 0 ? errno : 0;
    return place < 0 ? -1 : 0;
}

long PlaceOf(Stream* stream, int* error) {
    const long place = Seek(stream->number, 0, SEEK_CUR);
    *error = place < 0 ? errno : 0;
    return place > 0 && stream->putBack != EOF ? place - 1 : place;
}

int ReadCharacter(Stream* stream) {
    unsigned char character = 0;
    return ReadItems(&character, 1, 1, stream) == 1 ? character : EOF;
}

int WriteCharacter(int character, Stream* stream) {
    const auto byte = static_cast<unsigned char>(character);
    return WriteItems(&byte, 1, 1, stream) == 1 ? byte : EOF;
}

int PutBack(int character, Stream* stream) {
    if (character == EOF || stream->putBack != EOF) {
        return EOF;
    }
    stream->putBack = character & 0xff;
    stream->ended = false;
    return stream->putBack;
}

bool AtEnd(Stream* stream) {
    return stream->ended;
}

bool Failed(Stream* stream) {
    return stream->failed;
}

std::FILE* OpenFile(const char* path, const char* mode) {
    return std::fopen(path, mode);
}

int CompareIgnoringCase(const char* a, const char* b) {
    for (;; ++a, ++b) {
        const int left = std::tolower(static_cast<unsigned char>(*a));
        const int right = std::tolower(static_cast<unsigned char>(*b));
        if (left != right || left == 0) {
            return left - right;
        }
    }
}

const Zone& LocalZone() {
    static const Zone zone = [] {
        const platform::Zone read = platform::LocalZone();
        return Zone{read.secondsWest, read.daylightBias, read.hasDaylight, {read.names[0], read.names[1]}};
    }();
    return zone;
}

bool LocalTime(std::int64_t seconds, std::tm* fields) {
    return platform::LocalTime(seconds, fields);
}

std::int64_t SecondsOf(const std::tm& utc) {
    using namespace std::chrono;
    const auto day = sys_days(year(utc.tm_year + 1900) / month(static_cast<unsigned>(utc.tm_mon + 1)) /
                              std::chrono::day(static_cast<unsigned>(utc.tm_mday)));
    return duration_cast<seconds>(day.time_since_epoch() + hours(utc.tm_hour) + minutes(utc.tm_min) +
                                  seconds(utc.tm_sec))
        .count();
}

// The help viewer, the patch program and the mission CD's converter are Windows programs.
std::intptr_t Spawn(int /*mode*/, const char* path, const char* const* /*arguments*/, int* error) {
    S3RE_LOG("not started, it is a Windows program: %s", path);
    *error = ENOENT;
    return -1;
}

}  // namespace s3re::system_c
