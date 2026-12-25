// system_c.h with Microsoft's C library.

#include "msvc6/system_c.h"

#include <cerrno>
#include <cstdlib>
#include <cstring>

#include <fcntl.h>
#include <io.h>
#include <process.h>
#include <share.h>
#include <sys/stat.h>

namespace s3re::system_c {

static_assert(kReadOnly == _O_RDONLY && kWriteOnly == _O_WRONLY && kReadWrite == _O_RDWR && kAppend == _O_APPEND);
static_assert(kCreate == _O_CREAT && kTruncate == _O_TRUNC && kExclusive == _O_EXCL && kText == _O_TEXT &&
              kBinary == _O_BINARY);
static_assert(kDenyReadWrite == _SH_DENYRW && kDenyWrite == _SH_DENYWR && kDenyRead == _SH_DENYRD &&
              kDenyNone == _SH_DENYNO);

int Open(const char* name, int flags, int share) {
    int number = -1;
    _sopen_s(&number, name, flags, share, _S_IREAD | _S_IWRITE);
    return number;
}

int Close(int number) {
    return _close(number);
}

int Read(int number, void* buffer, unsigned size) {
    return _read(number, buffer, size);
}

int Write(int number, const void* buffer, unsigned size) {
    return _write(number, buffer, size);
}

std::int32_t Seek(int number, std::int32_t offset, int origin) {
    return _lseek(number, offset, origin);
}

bool IsText(int number) {
    const int previous = _setmode(number, _O_BINARY);
    if (previous == -1) {
        return false;
    }
    _setmode(number, previous);
    return previous == _O_TEXT;
}

namespace {

std::FILE* FileOf(Stream* stream) {
    return reinterpret_cast<std::FILE*>(stream);
}

Stream* StreamOf(std::FILE* file) {
    return reinterpret_cast<Stream*>(file);
}

}  // namespace

Stream* StandardOutput() {
    return StreamOf(stdout);
}

Stream* StandardError() {
    return StreamOf(stderr);
}

Stream* OpenStream(const char* name, const char* mode, int* error) {
    std::FILE* file = nullptr;
    *error = fopen_s(&file, name, mode);
    return *error == 0 ? StreamOf(file) : nullptr;
}

int CloseStream(Stream* stream) {
    return std::fclose(FileOf(stream));
}

int NumberOf(Stream* stream) {
    return _fileno(FileOf(stream));
}

std::size_t ReadItems(void* buffer, std::size_t size, std::size_t count, Stream* stream) {
    return std::fread(buffer, size, count, FileOf(stream));
}

std::size_t WriteItems(const void* buffer, std::size_t size, std::size_t count, Stream* stream) {
    return std::fwrite(buffer, size, count, FileOf(stream));
}

int SeekStream(Stream* stream, std::int32_t offset, int origin, int* error) {
    const int result = std::fseek(FileOf(stream), offset, origin);
    *error = errno;
    return result;
}

std::int32_t PlaceOf(Stream* stream, int* error) {
    const std::int32_t place = std::ftell(FileOf(stream));
    *error = errno;
    return place;
}

int ReadCharacter(Stream* stream) {
    return std::fgetc(FileOf(stream));
}

int WriteCharacter(int character, Stream* stream) {
    return std::fputc(character, FileOf(stream));
}

int PutBack(int character, Stream* stream) {
    return std::ungetc(character, FileOf(stream));
}

bool AtEnd(Stream* stream) {
    return std::feof(FileOf(stream)) != 0;
}

bool Failed(Stream* stream) {
    return std::ferror(FileOf(stream)) != 0;
}

std::FILE* OpenFile(const char* path, const char* mode) {
    std::FILE* file = nullptr;
    return fopen_s(&file, path, mode) == 0 ? file : nullptr;
}

int CompareIgnoringCase(const char* a, const char* b) {
    return _stricmp(a, b);
}

const Zone& LocalZone() {
    static const Zone zone = [] {
        _tzset();
        Zone read{};
        long secondsWest = 0;
        long daylightBias = 0;
        int daylight = 0;
        _get_timezone(&secondsWest);
        _get_daylight(&daylight);
        _get_dstbias(&daylightBias);
        read.secondsWest = secondsWest;
        read.daylightBias = daylightBias;
        read.hasDaylight = daylight != 0;
        for (int k = 0; k < 2; ++k) {
            constexpr std::size_t kLongestName = 64;
            char name[kLongestName] = {};
            std::size_t size = 0;
            if (_get_tzname(&size, name, sizeof(name), k) == 0) {
                read.names[k] = name;
            }
        }
        return read;
    }();
    return zone;
}

bool LocalTime(std::int64_t seconds, std::tm* fields) {
    const __time64_t time = seconds;
    return _localtime64_s(fields, &time) == 0;
}

std::int64_t SecondsOf(const std::tm& utc) {
    std::tm fields = utc;
    return _mkgmtime64(&fields);
}

std::intptr_t Spawn(int mode, const char* path, const char* const* arguments, int* error) {
    errno = 0;
    const std::intptr_t result = _spawnv(mode, path, arguments);
    *error = errno;
    return result;
}

}  // namespace s3re::system_c
