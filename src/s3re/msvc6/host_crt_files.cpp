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
#include "test/difftest.h"

#include <windows.h>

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
    host_crt::MapOsError(GetLastError());
}

}  // namespace

// Purpose: rename: renames a file (the console's map renaming).
std::int32_t __cdecl HostCrt_Rename(const char* oldName, const char* newName) {
    if (!MoveFileA(oldName, newName)) {
        FailWithOsError();
        return kFailed;
    }
    return 0;
}

// Purpose: _access: whether a file exists and may be written (the game
// configuration's CD checks).
std::int32_t __cdecl HostCrt_Access(const char* path, std::uint32_t mode) {
    const DWORD attributes = GetFileAttributesA(path);
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        FailWithOsError();
        return kFailed;
    }
    if ((attributes & FILE_ATTRIBUTE_READONLY) != 0 && (mode & kAccessWrite) != 0) {
        host_crt::SetErrno(host_crt::kErrnoAccess);
        host_crt::CurrentThreadData()->osErrno = ERROR_ACCESS_DENIED;
        return kFailed;
    }
    return 0;
}

// Purpose: _mkdir: creates a folder (the savegame folder).
std::int32_t __cdecl HostCrt_Mkdir(const char* path) {
    if (!CreateDirectoryA(path, nullptr)) {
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
std::int32_t TimeFromFileTime(const FILETIME& file) {
    if (file.dwLowDateTime == 0 && file.dwHighDateTime == 0) {
        return kFailed;
    }
    FILETIME local;
    SYSTEMTIME system;
    if (!FileTimeToLocalFileTime(&file, &local) || !FileTimeToSystemTime(&local, &system)) {
        return kFailed;
    }
    if (system.wYear < kFirstYear || system.wYear > kLastYear) {
        return kFailed;
    }
    std::tm fields{};
    fields.tm_year = system.wYear - 1900;
    fields.tm_mon = system.wMonth - 1;
    fields.tm_mday = system.wDay;
    fields.tm_hour = system.wHour;
    fields.tm_min = system.wMinute;
    fields.tm_sec = system.wSecond;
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

void FillFindData(Msvc6FindData* data, const WIN32_FIND_DATAA& found) {
    data->attrib = found.dwFileAttributes == FILE_ATTRIBUTE_NORMAL ? 0 : found.dwFileAttributes;
    data->timeCreate = TimeFromFileTime(found.ftCreationTime);
    data->timeAccess = TimeFromFileTime(found.ftLastAccessTime);
    data->timeWrite = TimeFromFileTime(found.ftLastWriteTime);
    data->size = found.nFileSizeLow;
    std::strcpy(data->name, found.cFileName);
}

// The find functions' own error mapping.
void FailFind() {
    const DWORD error = GetLastError();
    switch (error) {
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
    case ERROR_NO_MORE_FILES: host_crt::SetErrno(host_crt::kErrnoNoEntry); break;
    case ERROR_NOT_ENOUGH_MEMORY: host_crt::SetErrno(host_crt::kErrnoNoMemory); break;
    default: host_crt::SetErrno(host_crt::kErrnoInvalid); break;
    }
}

}  // namespace

// Purpose: _findfirst: the first file matching a pattern (the savegame and
// map lists).
std::intptr_t __cdecl HostCrt_FindFirst(const char* pattern, Msvc6FindData* data) {
    WIN32_FIND_DATAA found;
    const HANDLE handle = FindFirstFileA(pattern, &found);
    if (handle == INVALID_HANDLE_VALUE) {
        FailFind();
        return kFailed;
    }
    FillFindData(data, found);
    return CrtHandleNumber(handle);
}

// Purpose: _findnext: the next matching file.
std::int32_t __cdecl HostCrt_FindNext(std::intptr_t handle, Msvc6FindData* data) {
    WIN32_FIND_DATAA found;
    if (!FindNextFileA(HandleOfCrtNumber(handle), &found)) {
        FailFind();
        return kFailed;
    }
    FillFindData(data, found);
    return 0;
}

// Purpose: _findclose: ends a search.
std::int32_t __cdecl HostCrt_FindClose(std::intptr_t handle) {
    if (!FindClose(HandleOfCrtNumber(handle))) {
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
        CloseHandle(HandleOfCrtNumber(result));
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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the originals (injected build) and the host versions on the same
// temporary folders; errno and _doserrno of each side's own thread data.

namespace {

using RenameFn = std::int32_t(__cdecl*)(const char* oldName, const char* newName);
using AccessFn = std::int32_t(__cdecl*)(const char* path, std::uint32_t mode);
using MkdirFn = std::int32_t(__cdecl*)(const char* path);
using FindFirstFn = std::intptr_t(__cdecl*)(const char* pattern, Msvc6FindData* data);
using FindNextFn = std::int32_t(__cdecl*)(std::intptr_t handle, Msvc6FindData* data);
using FindCloseFn = std::int32_t(__cdecl*)(std::intptr_t handle);
using SpawnlFn = std::intptr_t(__cdecl*)(std::int32_t mode, const char* path, const char* arg0, ...);
using ExeclFn = std::intptr_t(__cdecl*)(const char* path, const char* arg0, ...);

struct FileFunctions {
    RenameFn rename;
    AccessFn access;
    MkdirFn mkdir;
    FindFirstFn findFirst;
    FindNextFn findNext;
    FindCloseFn findClose;
    SpawnlFn spawnl;
    ExeclFn execl;
    ThreadData* (*threadData)();
};

ThreadData* OriginalThreadData() {
    return CrtGetPtd();
}

const FileFunctions kOriginalFiles{
    reinterpret_cast<RenameFn>(0x0061f2d0),    reinterpret_cast<AccessFn>(0x0061f874),
    reinterpret_cast<MkdirFn>(0x00621556),     reinterpret_cast<FindFirstFn>(0x006210de),
    reinterpret_cast<FindNextFn>(0x006211ab),  reinterpret_cast<FindCloseFn>(0x00621273),
    reinterpret_cast<SpawnlFn>(0x00620814),    reinterpret_cast<ExeclFn>(0x0061f2fe),
    &OriginalThreadData};
const FileFunctions kHostFiles{&HostCrt_Rename,    &HostCrt_Access,    &HostCrt_Mkdir,
                               &HostCrt_FindFirst, &HostCrt_FindNext,  &HostCrt_FindClose,
                               &HostCrt_Spawnl,    &HostCrt_Execl,     &host_crt::CurrentThreadData};

void Note(std::string& log, const char* format, ...) {
    char line[600];
    va_list arguments;
    va_start(arguments, format);
    std::vsnprintf(line, sizeof(line), format, arguments);
    va_end(arguments);
    log += line;
    log += '\n';
}

void ResetErrors(const FileFunctions& f) {
    f.threadData()->errnoValue = 0;
    f.threadData()->osErrno = 0;
}

std::string Errors(const FileFunctions& f) {
    return " errno " + std::to_string(f.threadData()->errnoValue) + " doserrno " +
           std::to_string(f.threadData()->osErrno);
}

void MakeFile(const std::string& path, std::uint32_t size, std::uint64_t fileTime) {
    const HANDLE handle = CreateFileA(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    std::vector<char> bytes(size, 'x');
    DWORD written = 0;
    WriteFile(handle, bytes.data(), size, &written, nullptr);
    FILETIME time{static_cast<DWORD>(fileTime), static_cast<DWORD>(fileTime >> 32)};
    SetFileTime(handle, &time, &time, &time);
    CloseHandle(handle);
}

void SetFolderTime(const std::string& path, std::uint64_t fileTime) {
    const HANDLE handle = CreateFileA(path.c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                      nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    FILETIME time{static_cast<DWORD>(fileTime), static_cast<DWORD>(fileTime >> 32)};
    SetFileTime(handle, &time, &time, &time);
    CloseHandle(handle);
}

// FILETIME of a UTC calendar time.
std::uint64_t FileTimeOf(WORD year, WORD month, WORD day, WORD hour, WORD minute) {
    SYSTEMTIME system{};
    system.wYear = year;
    system.wMonth = month;
    system.wDay = day;
    system.wHour = hour;
    system.wMinute = minute;
    FILETIME file;
    SystemTimeToFileTime(&system, &file);
    return (static_cast<std::uint64_t>(file.dwHighDateTime) << 32) | file.dwLowDateTime;
}

void DeleteTree(const std::string& folder) {
    WIN32_FIND_DATAA data;
    const HANDLE find = FindFirstFileA((folder + "\\*").c_str(), &data);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            const std::string name = data.cFileName;
            if (name == "." || name == "..") {
                continue;
            }
            const std::string path = folder + "\\" + name;
            if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
                DeleteTree(path);
            } else {
                SetFileAttributesA(path.c_str(), FILE_ATTRIBUTE_NORMAL);
                DeleteFileA(path.c_str());
            }
        } while (FindNextFileA(find, &data));
        FindClose(find);
    }
    RemoveDirectoryA(folder.c_str());
}

// The same files in a fresh folder: times in winter, summer and on the days
// next to the daylight saving changes of 2030, in Central Europe also as
// local dates (not on them: there the original's _isindst reads tm_min and
// tm_sec, 0x625b98 / 0x625b9e, which __loctotime_t never stores), sizes, a
// read-only file, a sub-folder.
void MakeTree(const std::string& folder) {
    DeleteTree(folder);
    CreateDirectoryA(folder.c_str(), nullptr);
    MakeFile(folder + "\\a.txt", 10, FileTimeOf(2000, 1, 15, 12, 0));
    MakeFile(folder + "\\b.txt", 0, FileTimeOf(2000, 7, 15, 12, 0));
    MakeFile(folder + "\\c.sav", 70000, FileTimeOf(2030, 3, 30, 0, 30));
    MakeFile(folder + "\\d.sav", 5, FileTimeOf(2030, 10, 26, 21, 30));
    MakeFile(folder + "\\e.sav", 5, FileTimeOf(2030, 10, 28, 1, 30));
    MakeFile(folder + "\\old.txt", 1, FileTimeOf(1970, 1, 2, 0, 0));
    MakeFile(folder + "\\late.txt", 1, FileTimeOf(2040, 1, 1, 0, 0));
    MakeFile(folder + "\\readonly.txt", 3, FileTimeOf(2010, 5, 5, 5, 5));
    SetFileAttributesA((folder + "\\readonly.txt").c_str(), FILE_ATTRIBUTE_READONLY);
    CreateDirectoryA((folder + "\\sub").c_str(), nullptr);
    SetFolderTime(folder + "\\sub", FileTimeOf(2015, 8, 8, 8, 8));
    SetFolderTime(folder, FileTimeOf(2016, 9, 9, 9, 9));
}

std::string ListFiles(const FileFunctions& f, const std::string& pattern) {
    std::string log;
    Msvc6FindData data;
    std::memset(&data, 0xcc, sizeof(data));
    ResetErrors(f);
    const std::intptr_t handle = f.findFirst(pattern.c_str(), &data);
    Note(log, "findfirst %s: %d%s", handle == -1 ? "-1" : "ok", 0, Errors(f).c_str());
    if (handle == -1) {
        return log;
    }
    for (int k = 0; k < 64; ++k) {
        // "." and "..": their access times change as they are listed.
        if (std::strcmp(data.name, "..") != 0 && std::strcmp(data.name, ".") != 0) {
            Note(log, "  %s attrib 0x%x times %d %d %d size %u", data.name, data.attrib, data.timeCreate,
                 data.timeAccess, data.timeWrite, data.size);
        } else {
            Note(log, "  %s attrib 0x%x", data.name, data.attrib);
        }
        std::memset(&data, 0xcc, sizeof(data));
        ResetErrors(f);
        if (f.findNext(handle, &data) != 0) {
            Note(log, "  end%s", Errors(f).c_str());
            break;
        }
    }
    Note(log, "findclose %d", f.findClose(handle));
    return log;
}

std::string RunFiles(const FileFunctions& f, const std::string& folder) {
    std::string log;
    MakeTree(folder);
    log += ListFiles(f, folder + "\\*");
    log += ListFiles(f, folder + "\\*.sav");
    log += ListFiles(f, folder + "\\*.none");
    log += ListFiles(f, folder + "\\missing\\*");
    log += ListFiles(f, folder + "\\a.txt");
    log += ListFiles(f, folder + "\\sub");

    for (const char* name : {"a.txt", "readonly.txt", "sub", "missing.txt", "missing\\x.txt", ""}) {
        for (std::uint32_t mode : {0u, 2u, 4u, 6u}) {
            ResetErrors(f);
            const std::int32_t result = f.access((folder + "\\" + name).c_str(), mode);
            Note(log, "access %s %u: %d%s", name, mode, result, Errors(f).c_str());
        }
    }

    const auto mkdir = [&](const std::string& name) {
        ResetErrors(f);
        const std::int32_t result = f.mkdir((folder + "\\" + name).c_str());
        Note(log, "mkdir %s: %d%s", name.c_str(), result, Errors(f).c_str());
    };
    mkdir("new");
    mkdir("new");
    mkdir("a.txt");
    mkdir("missing\\deeper");
    mkdir("bad<name");

    const auto rename = [&](const std::string& from, const std::string& to) {
        ResetErrors(f);
        const std::int32_t result = f.rename((folder + "\\" + from).c_str(), (folder + "\\" + to).c_str());
        Note(log, "rename %s %s: %d%s", from.c_str(), to.c_str(), result, Errors(f).c_str());
    };
    rename("a.txt", "a2.txt");
    rename("a.txt", "a3.txt");
    rename("b.txt", "c.sav");
    rename("b.txt", "missing\\b.txt");
    rename("sub", "sub2");
    rename("a2.txt", "sub2\\a.txt");
    log += ListFiles(f, folder + "\\*");
    DeleteTree(folder);
    return log;
}

std::string RunSpawn(const FileFunctions& f) {
    std::string log;
    char system[MAX_PATH];
    GetSystemDirectoryA(system, MAX_PATH);
    const std::string cmd = std::string(system) + "\\cmd.exe";
    ResetErrors(f);
    Note(log, "spawn wait: %d%s", static_cast<int>(f.spawnl(kWait, cmd.c_str(), "cmd", "/c", "exit 7", nullptr)),
         Errors(f).c_str());
    ResetErrors(f);
    const std::intptr_t process = f.spawnl(1, cmd.c_str(), "cmd", "/c", "exit 3", nullptr);
    DWORD code = 0;
    if (process != -1) {
        WaitForSingleObject(reinterpret_cast<HANDLE>(process), INFINITE);
        GetExitCodeProcess(reinterpret_cast<HANDLE>(process), &code);
        CloseHandle(reinterpret_cast<HANDLE>(process));
    }
    Note(log, "spawn nowait: %d code %u%s", process != -1, code, Errors(f).c_str());
    ResetErrors(f);
    Note(log, "spawn without extension: %d%s",
         static_cast<int>(f.spawnl(kWait, (std::string(system) + "\\cmd").c_str(), "cmd", "/c", "exit 5", nullptr)),
         Errors(f).c_str());
    ResetErrors(f);
    Note(log, "spawn missing: %d%s",
         static_cast<int>(f.spawnl(kWait, "C:\\s3re-missing-folder\\none.exe", "none", nullptr)), Errors(f).c_str());
    ResetErrors(f);
    Note(log, "execl missing: %d%s", static_cast<int>(f.execl("C:\\s3re-missing-folder\\none.exe", "none", nullptr)),
         Errors(f).c_str());
    return log;
}

std::string TempPath(const char* suffix) {
    char base[MAX_PATH];
    GetTempPathA(MAX_PATH, base);
    return std::string(base) + "s3re_hostcrt_files_" + std::to_string(GetCurrentProcessId()) + suffix;
}

void ReportDifference(test::Context& ctx, const std::string& a, const std::string& b) {
    std::size_t at = 0;
    while (at < a.size() && at < b.size() && a[at] == b[at]) {
        ++at;
    }
    const std::size_t line = a.rfind('\n', at);
    const std::size_t from = line == std::string::npos ? 0 : line + 1;
    ctx.Fail(__FILE__, __LINE__, "files differ:\n  original: %.200s\n  host:     %.200s", a.c_str() + from,
             b.c_str() + (from < b.size() ? from : b.size()));
}

void CompareFiles(test::Context& ctx, const FileFunctions& host, bool spawn) {
    // The same folder name for both, so names in the log match.
    const std::string folder = TempPath("");
    const std::string original = RunFiles(kOriginalFiles, folder);
    const std::string ours = RunFiles(host, folder);
    if (original != ours) {
        ReportDifference(ctx, original, ours);
    }
    if (spawn) {
        const std::string originalSpawn = RunSpawn(kOriginalFiles);
        const std::string ourSpawn = RunSpawn(host);
        if (originalSpawn != ourSpawn) {
            ReportDifference(ctx, originalSpawn, ourSpawn);
        }
    }
}

// Deliberately wrong versions.
std::int32_t __cdecl WrongAccess(const char* path, std::uint32_t mode) {
    return GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES ? HostCrt_Access(path, mode) : 0;
}

std::intptr_t __cdecl WrongFindFirst(const char* pattern, Msvc6FindData* data) {
    const std::intptr_t handle = HostCrt_FindFirst(pattern, data);
    if (handle != -1) {
        data->size ^= 1;
    }
    return handle;
}

}  // namespace

S3RE_TEST(HostCrtFiles_MatchOriginal) {
    CompareFiles(ctx, kHostFiles, true);
}

S3RE_TEST(HostCrtFiles_ComparisonDetectsWrongImplementation) {
    FileFunctions wrong = kHostFiles;
    wrong.access = &WrongAccess;
    test::Context probe(ctx.name(), 0x4C0A5001, true);
    CompareFiles(probe, wrong, false);
    S3RE_EXPECT(probe.failures() > 0);
    wrong = kHostFiles;
    wrong.findFirst = &WrongFindFirst;
    test::Context probe2(ctx.name(), 0x4C0A5002, true);
    CompareFiles(probe2, wrong, false);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
