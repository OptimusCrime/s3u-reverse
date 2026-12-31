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

int Close(int number) { return _close(number); }

int Read(int number, void* buffer, unsigned size) { return _read(number, buffer, size); }

int Write(int number, const void* buffer, unsigned size) { return _write(number, buffer, size); }

std::int32_t Seek(int number, std::int32_t offset, int origin) { return _lseek(number, offset, origin); }

std::FILE* OpenFile(const char* path, const char* mode) {
    std::FILE* file = nullptr;
    return fopen_s(&file, path, mode) == 0 ? file : nullptr;
}

int CompareIgnoringCase(const char* a, const char* b) { return _stricmp(a, b); }

bool LocalTime(std::int64_t seconds, std::tm* fields) {
    const __time64_t time = seconds;
    return _localtime64_s(fields, &time) == 0;
}

std::intptr_t Spawn(int mode, const char* path, const char* const* arguments, int* error) {
    errno = 0;
    const std::intptr_t result = _spawnv(mode, path, arguments);
    *error = errno;
    return result;
}

}  // namespace s3re::system_c
