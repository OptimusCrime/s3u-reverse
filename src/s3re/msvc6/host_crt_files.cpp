// Host versions (S3RE_HOST_CRT, docs/standalone_plan.md "The host's C
// runtime") of the MSVC 6.0 C runtime's file system and process functions.
// The originals are thin layers over Win32; the host calls the same
// Win32 functions and maps errors with the original's _dosmaperr
// (host_crt::MapOsError).
//
//   0x0061f2d0 rename(old, new): MoveFileA; failure: _dosmaperr, -1.
//   0x0061f874 _access(path, mode): GetFileAttributesA (failure:
//              _dosmaperr, -1); a read-only file asked for writing (mode
//              bit 2): errno EACCES, _doserrno ERROR_ACCESS_DENIED, -1.
//   0x00621556 _mkdir(path): CreateDirectoryA.
//   0x006210de _findfirst(pattern, data), 0x006211ab _findnext(handle,
//              data), 0x00621273 _findclose(handle): FindFirstFileA /
//              FindNextFileA / FindClose; errors: ERROR_FILE_NOT_FOUND,
//              ERROR_PATH_NOT_FOUND, ERROR_NO_MORE_FILES -> ENOENT,
//              ERROR_NOT_ENOUGH_MEMORY -> ENOMEM, anything else EINVAL
//              (not _dosmaperr). The MSVC 6 _finddata_t: attrib
//              (FILE_ATTRIBUTE_NORMAL becomes 0), the three times as
//              32-bit time_t (___timet_from_ft 0x621293: a zero FILETIME
//              or a failed conversion is -1; local time back to UTC by
//              __loctotime_t 0x625e10 with _isindst 0x6259f9, here
//              today's time zone data; on the two change days _isindst
//              compares the time of day with tm_min / tm_sec that
//              __loctotime_t leaves uninitialized on its stack, so the
//              original's result there depends on stack garbage and the
//              host uses the real minutes), the low 32 bits of
//              the size, the name.
//   0x00620814 _spawnl(mode, path, arg0, ..., NULL), 0x0061f2fe
//              _execl(path, arg0, ..., NULL): today's _spawnv (the
//              arguments joined with spaces, the program's extension
//              searched like the original's _spawnve); _execl is
//              _P_OVERLAY: on success the host ends like _exit(0)
//              (host_crt::QuickExit), so _execl returns only on failure.

#include "host/host_mode.h"
#include "log.h"
#include "msvc6/crt_api_idioms.h"
#include "msvc6/host_crt.h"
#include "msvc6/host_crt_files.h"
#include "msvc6/system_c.h"
#include "system/c_library.h"

#include <cerrno>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <mutex>
#include <string>
#include <vector>

namespace s3re::msvc6 {

namespace {

constexpr std::int32_t kFailed = -1;
constexpr std::uint32_t kAccessWrite = 2;  // _access mode bit: write permission

void FailWithOsError() {
    host_crt::MapOsError(LastSystemError());
}

}  // namespace

// Purpose: rename: renames a file (the console's map renaming).
std::int32_t __cdecl HostCrt_Rename(const char* oldName, const char* newName) {
    if (MoveFileTo(oldName, newName) == 0) {
        FailWithOsError();
        return kFailed;
    }
    return 0;
}

// Purpose: _access: whether a file exists and may be written (the game
// configuration's CD checks).
std::int32_t __cdecl HostCrt_Access(const char* path, std::uint32_t mode) {
    const std::uint32_t attributes = FileAttributes(path);
    if (attributes == kNoAttributes) {
        FailWithOsError();
        return kFailed;
    }
    if ((attributes & kFileReadOnly) != 0 && (mode & kAccessWrite) != 0) {
        host_crt::SetErrno(host_crt::kErrnoAccess);
        host_crt::CurrentThreadData()->osErrno = kErrorAccessDenied;
        return kFailed;
    }
    return 0;
}

// Purpose: _mkdir: creates a folder (the savegame folder).
std::int32_t __cdecl HostCrt_Mkdir(const char* path) {
    if (CreateFolder(path, nullptr) == 0) {
        FailWithOsError();
        return kFailed;
    }
    return 0;
}

namespace {

// The years __loctotime_t accepts (1970..2038).
constexpr int kFirstYear = 1970;
constexpr int kLastYear = 2038;

// ___timet_from_ft 0x621293.
std::int32_t TimeFromFileTime(const FileTime& file) {
    if (file.low == 0 && file.high == 0) {
        return kFailed;
    }
    CalendarTime system;
    if (!WallClockTime(file, &system)) {
        return kFailed;
    }
    if (system.year < kFirstYear || system.year > kLastYear) {
        return kFailed;
    }
    std::tm fields{};
    fields.tm_year = system.year - 1900;
    fields.tm_mon = system.month - 1;
    fields.tm_mday = system.day;
    fields.tm_hour = system.hour;
    fields.tm_min = system.minute;
    fields.tm_sec = system.second;
    // __loctotime_t: the local seconds plus _timezone, plus _dstbias when
    // _isindst says the wall time is daylight time: here when, read as
    // standard time or as daylight time, it falls into daylight time (the
    // skipped spring hour and the repeated autumn hour count as daylight
    // time).
    const system_c::Zone& zone = system_c::LocalZone();
    const std::int64_t standard = system_c::SecondsOf(fields) + zone.secondsWest;
    const std::int64_t summer = standard + zone.daylightBias;
    const auto inDaylight = [](std::int64_t t) {
        std::tm local{};
        return system_c::LocalTime(t, &local) && local.tm_isdst > 0;
    };
    if (zone.hasDaylight && (inDaylight(standard) || inDaylight(summer))) {
        return static_cast<std::int32_t>(summer);
    }
    return static_cast<std::int32_t>(standard);
}

void FillFindData(Msvc6FindData* data, const FoundFile& found) {
    data->attrib = found.attributes == kFileNormal ? 0 : found.attributes;
    data->timeCreate = TimeFromFileTime(found.created);
    data->timeAccess = TimeFromFileTime(found.last_read);
    data->timeWrite = TimeFromFileTime(found.last_written);
    data->size = found.size_low;
    std::strcpy(data->name, found.name);
}

// The find functions' own error mapping.
void FailFind() {
    const std::uint32_t error = LastSystemError();
    switch (error) {
    case kErrorFileNotFound:
    case kErrorPathNotFound:
    case kErrorNoMoreFiles: host_crt::SetErrno(host_crt::kErrnoNoEntry); break;
    case kErrorNotEnoughMemory: host_crt::SetErrno(host_crt::kErrnoNoMemory); break;
    default: host_crt::SetErrno(host_crt::kErrnoInvalid); break;
    }
}

}  // namespace

// Purpose: _findfirst: the first file matching a pattern (the savegame and
// map lists).
std::intptr_t __cdecl HostCrt_FindFirst(const char* pattern, Msvc6FindData* data) {
    FoundFile found;
    void* const handle = FindFirst(pattern, &found);
    if (handle == NoFile()) {
        FailFind();
        return kFailed;
    }
    FillFindData(data, found);
    return CrtHandleNumber(handle);
}

// Purpose: _findnext: the next matching file.
std::int32_t __cdecl HostCrt_FindNext(std::intptr_t handle, Msvc6FindData* data) {
    FoundFile found;
    if (!FindNextFileLike(HandleOfCrtNumber(handle), &found)) {
        FailFind();
        return kFailed;
    }
    FillFindData(data, found);
    return 0;
}

// Purpose: _findclose: ends a search.
std::int32_t __cdecl HostCrt_FindClose(std::intptr_t handle) {
    if (FindEnd(HandleOfCrtNumber(handle)) == 0) {
        host_crt::SetErrno(host_crt::kErrnoInvalid);
        return kFailed;
    }
    return 0;
}

namespace {

constexpr std::int32_t kWait = 0;     // _P_WAIT
constexpr std::int32_t kNoWait = 1;   // _P_NOWAIT
constexpr std::int32_t kOverlay = 2;  // _P_OVERLAY
constexpr std::int32_t kDetach = 4;   // _P_DETACH

// The spawn behind _spawnl and _execl.
std::intptr_t Spawn(std::int32_t mode, const char* path, const char* const* arguments) {
    if (path == nullptr || *path == '\0' || arguments == nullptr || arguments[0] == nullptr ||
        *arguments[0] == '\0' || mode < kWait || mode > kDetach) {
        host_crt::SetErrno(host_crt::kErrnoInvalid);
        return kFailed;
    }
    const int todayMode = mode == kOverlay ? kNoWait : mode;
    int error = 0;
    const std::intptr_t result = system_c::Spawn(todayMode, path, arguments, &error);
    if (result == -1) {
        host_crt::SetErrno(error);
        return kFailed;
    }
    if (mode == kOverlay) {
        CloseObject(HandleOfCrtNumber(result));
        host_crt::QuickExit(0);
    }
    return result;
}

// The arguments after `first`, up to and with the null that ends them.
std::vector<const char*> ArgumentsFrom(const char* first, va_list rest) {
    std::vector<const char*> arguments{first};
    while (arguments.back() != nullptr) {
        arguments.push_back(va_arg(rest, const char*));
    }
    return arguments;
}

}  // namespace

// Purpose: _spawnl: starts a program (the help viewer).
std::intptr_t __cdecl HostCrt_Spawnl(std::int32_t mode, const char* path, const char* arg0, ...) {
    va_list rest;
    va_start(rest, arg0);
    const std::vector<const char*> arguments = ArgumentsFrom(arg0, rest);
    va_end(rest);
    return Spawn(mode, path, arguments.data());
}

// Purpose: _execl: replaces the game by a program (the patch runner, the
// mission CD's FileConvert); returns only on failure.
std::intptr_t __cdecl HostCrt_Execl(const char* path, const char* arg0, ...) {
    va_list rest;
    va_start(rest, arg0);
    const std::vector<const char*> arguments = ArgumentsFrom(arg0, rest);
    va_end(rest);
    return Spawn(kOverlay, path, arguments.data());
}

// Purpose: fflush of the old iostreams' stdout and stderr, only called for
// a stream with ios::stdio set, which the game never sets. The host has no
// MSVC 6.0 stdio, so there is nothing to write out.
std::int32_t __cdecl HostCrt_Fflush(void* /*file*/) {
    return 0;
}

S3RE_HOST_CRT(0x00622ac7, fflush, HostCrt_Fflush);
S3RE_HOST_CRT(0x0061f2d0, rename, HostCrt_Rename);
S3RE_HOST_CRT(0x0061f874, _access, HostCrt_Access);
S3RE_HOST_CRT(0x00621556, _mkdir, HostCrt_Mkdir);
S3RE_HOST_CRT(0x006210de, _findfirst, HostCrt_FindFirst);
S3RE_HOST_CRT(0x006211ab, _findnext, HostCrt_FindNext);
S3RE_HOST_CRT(0x00621273, _findclose, HostCrt_FindClose);
S3RE_HOST_CRT(0x00620814, _spawnl, HostCrt_Spawnl);
S3RE_HOST_CRT(0x0061f2fe, _execl, HostCrt_Execl);

}  // namespace s3re::msvc6
