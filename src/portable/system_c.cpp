// msvc6/system_c.h without Microsoft's C library: files on our own OpenFileHandle
// (system/files.cpp: backslashes, any letter case), with text mode as Microsoft's
// _read and _write have it. What is not there: share modes (nobody is kept
// out of an open file), and a Ctrl-Z at the end of a text file opened for both reading and
// writing is not cut off.

#include "msvc6/system_c.h"

#include "log.h"
#include "platform/platform.h"
#include "system/c_library.h"
#include "system/numbers.h"
#include "system/texts.h"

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
    void* handle;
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

bool MayRead(const OpenFileEntry& file) { return (file.flags & kWriteOnly) == 0; }

bool MayWrite(const OpenFileEntry& file) { return (file.flags & (kWriteOnly | kReadWrite)) != 0; }

int ErrorNumber() {
    switch (LastSystemError()) {
    case kErrorFileNotFound:
    case kErrorPathNotFound: return ENOENT;
    case kErrorAccessDenied: return EACCES;
    case portable::kErrorFileExists: return EEXIST;
    default: return EINVAL;
    }
}

std::uint32_t ReadBytes(const OpenFileEntry& file, char* buffer, std::uint32_t size) {
    std::uint32_t done = 0;
    ReadFromFile(file.handle, buffer, size, &done, nullptr);
    return done;
}

}  // namespace

int Open(const char* name, int flags, int /*share*/) {
    std::uint32_t disposition = kFileOpenExisting;
    if ((flags & kCreate) != 0) {
        disposition = (flags & kExclusive) != 0  ? portable::kFileCreateNew
                      : (flags & kTruncate) != 0 ? kFileCreateAlways
                                                 : portable::kFileOpenAlways;
    } else if ((flags & kTruncate) != 0) {
        disposition = portable::kFileEmptyExisting;
    }
    const std::uint32_t access = (flags & kReadWrite) != 0   ? kFileReadAccess | kFileWriteAccess
                                 : (flags & kWriteOnly) != 0 ? kFileWriteAccess
                                                             : kFileReadAccess;
    void* const handle = OpenFileHandle(name, access, kFileShareRead, nullptr, disposition, kFileNormal, nullptr);
    if (handle == NoFile()) {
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
    return CloseObject(file->handle) ? 0 : -1;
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
    const std::uint32_t read = ReadBytes(*file, text, size);
    if ((file->flags & kText) == 0) {
        return static_cast<int>(read);
    }
    // CR LF becomes LF, in place.
    char* out = text;
    for (std::uint32_t k = 0; k < read; ++k) {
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
            MoveInFile(file->handle, -1, nullptr, kSeekFromHere);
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
        MoveInFile(file->handle, 0, nullptr, kSeekFromEnd);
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
    std::uint32_t done = 0;
    if (!WriteToFile(file->handle, bytes, static_cast<std::uint32_t>(length), &done, nullptr) && done == 0) {
        errno = ENOSPC;
        return -1;
    }
    if (done == length) {
        return static_cast<int>(size);
    }
    return static_cast<int>(done - ((file->flags & kText) != 0 ? std::count(bytes, bytes + done, '\r') : 0));
}

std::int32_t Seek(int number, std::int32_t offset, int origin) {
    const auto file = EntryOf(number);
    if (file == nullptr) {
        errno = EBADF;
        return -1;
    }
    file->ended = false;  // (also when it fails)
    const std::uint32_t from = origin == SEEK_SET ? kSeekFromStart : origin == SEEK_CUR ? kSeekFromHere : kSeekFromEnd;
    const std::uint32_t place = MoveInFile(file->handle, offset, nullptr, from);
    if (place == 0xffffffff) {
        errno = EINVAL;
        return -1;
    }
    return static_cast<std::int32_t>(place);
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

int NumberOf(Stream* stream) { return stream->number; }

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

int SeekStream(Stream* stream, std::int32_t offset, int origin, int* error) {
    if (origin == SEEK_CUR && stream->putBack != EOF) {
        --offset;
    }
    stream->putBack = EOF;
    stream->ended = false;
    const std::int32_t place = Seek(stream->number, offset, origin);
    *error = place < 0 ? errno : 0;
    return place < 0 ? -1 : 0;
}

std::int32_t PlaceOf(Stream* stream, int* error) {
    const std::int32_t place = Seek(stream->number, 0, SEEK_CUR);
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

bool AtEnd(Stream* stream) { return stream->ended; }

bool Failed(Stream* stream) { return stream->failed; }

std::FILE* OpenFile(const char* path, const char* mode) {
    return std::fopen(portable::FileOf(path).string().c_str(), mode);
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
        return Zone{static_cast<std::int32_t>(read.secondsWest),
                    static_cast<std::int32_t>(read.daylightBias),
                    read.hasDaylight,
                    {read.names[0], read.names[1]}};
    }();
    return zone;
}

bool LocalTime(std::int64_t seconds, std::tm* fields) { return platform::LocalTime(seconds, fields); }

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
