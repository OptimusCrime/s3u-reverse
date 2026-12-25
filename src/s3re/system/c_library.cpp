// The system behind our C runtime (system/c_library.h), with the functions the
// original's C runtime calls.

#include "system/c_library.h"

#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace s3re {

static_assert(sizeof(FoundFile) == sizeof(WIN32_FIND_DATAA));
static_assert(kErrorBoxStyle == (MB_OK | MB_ICONHAND | MB_SETFOREGROUND | MB_TASKMODAL));
static_assert(kErrorFileNotFound == ERROR_FILE_NOT_FOUND && kErrorPathNotFound == ERROR_PATH_NOT_FOUND &&
              kErrorAccessDenied == ERROR_ACCESS_DENIED && kErrorNotEnoughMemory == ERROR_NOT_ENOUGH_MEMORY &&
              kErrorNoMoreFiles == ERROR_NO_MORE_FILES);
static_assert(kNoAttributes == INVALID_FILE_ATTRIBUTES && kFileReadOnly == FILE_ATTRIBUTE_READONLY);

std::uint32_t LastSystemError() { return GetLastError(); }
void SetLastSystemError(std::uint32_t error) { SetLastError(error); }

bool RenameFile(const char* oldName, const char* newName) { return MoveFileA(oldName, newName) != 0; }
bool MakeFolder(const char* path) { return CreateDirectoryA(path, nullptr) != 0; }
std::uint32_t FileAttributes(const char* path) { return GetFileAttributesA(path); }

void* FindFirstFileLike(const char* pattern, FoundFile* found) {
    return FindFirstFileA(pattern, reinterpret_cast<WIN32_FIND_DATAA*>(found));
}
bool FindNextFileLike(void* search, FoundFile* found) {
    return FindNextFileA(search, reinterpret_cast<WIN32_FIND_DATAA*>(found)) != 0;
}
bool EndFileSearch(void* search) { return FindClose(search) != 0; }

std::vector<std::uint8_t> ReadWholeFile(const std::string& path) {
    std::vector<std::uint8_t> bytes;
    const HANDLE file = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return bytes;
    }
    bytes.resize(GetFileSize(file, nullptr));
    DWORD read = 0;
    if (ReadFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &read, nullptr) == 0) {
        read = 0;
    }
    bytes.resize(read);
    CloseHandle(file);
    return bytes;
}

bool WallClockTime(const FileTime& time, CalendarTime* calendar) {
    const FILETIME universal{time.low, time.high};
    FILETIME local;
    SYSTEMTIME fields;
    if (!FileTimeToLocalFileTime(&universal, &local) || !FileTimeToSystemTime(&local, &fields)) {
        return false;
    }
    static_assert(sizeof(*calendar) == sizeof(fields));
    std::memcpy(calendar, &fields, sizeof(fields));
    return true;
}

void CloseSystemHandle(void* handle) { CloseHandle(handle); }

std::uint32_t CurrentThreadNumber() { return GetCurrentThreadId(); }

void* StartThread(void* security, std::uint32_t stackBytes, ThreadBody body, void* argument, std::uint32_t flags,
                  std::uint32_t* threadNumber) {
    DWORD number = 0;
    HANDLE const thread = CreateThread(static_cast<SECURITY_ATTRIBUTES*>(security), stackBytes,
                                       reinterpret_cast<LPTHREAD_START_ROUTINE>(body), argument, flags, &number);
    if (thread != nullptr && threadNumber != nullptr) {
        *threadNumber = number;
    }
    return thread;
}

std::uint32_t RunThreadBody(ThreadBody body, void* argument, [[maybe_unused]] void (*onFault)(std::uint32_t code)) {
#ifdef S3RE_PORTABLE  // (a fault ends the program by itself there)
    return body(argument);
#else
    __try {
        return body(argument);
    } __except (UnhandledExceptionFilter(GetExceptionInformation())) {
        onFault(GetExceptionCode());
    }
    return 0;
#endif
}

char* ProgramCommandLine() { return GetCommandLineA(); }
int FirstWindowShow() {
#ifndef S3RE_PORTABLE
    STARTUPINFOA startup{};
    GetStartupInfoA(&startup);
    if ((startup.dwFlags & STARTF_USESHOWWINDOW) != 0) {
        return startup.wShowWindow;
    }
#endif
    return SW_SHOWDEFAULT;
}
void EndProgram(std::uint32_t code) { ExitProcess(code); }
void KillProgram(std::uint32_t code) {
    TerminateProcess(GetCurrentProcess(), code);
    std::abort();  // (not reached)
}

bool ProgramPath(char* path, std::uint32_t bytes) { return GetModuleFileNameA(nullptr, path, bytes) != 0; }

void WriteToErrorOutput(const char* text) {
#ifdef S3RE_PORTABLE
    std::fputs(text, stderr);
#else  // (at once, past the C library's buffer)
    DWORD written = 0;
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), text, static_cast<DWORD>(std::strlen(text)), &written, nullptr);
#endif
}

int ShowErrorBox(const char* text, const char* caption, std::uint32_t style) {
    HWND owner = GetActiveWindow();
    if (owner != nullptr) {
        owner = GetLastActivePopup(owner);
    }
    return MessageBoxA(owner, text, caption, style);
}

}  // namespace s3re
