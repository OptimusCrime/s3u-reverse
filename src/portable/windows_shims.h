#pragma once

// Included by windows.h: Windows' names of functions that are answered under our own names
// (s3re/system, src/portable/system), for the files that still use them: windows_window.cpp and
// direct_input.cpp; s3re/host and src/host; and s3re/tooling, whose code also runs in the
// injected build, where the named functions go through S3.EXE's import table and these don't.

#include "system/c_library.h"
#include "system/environment.h"
#include "system/memory.h"
#include "system/times.h"

#include <cstring>

inline DWORD GetLastError() { return s3re::LastSystemError(); }
inline void SetLastError(DWORD error) { s3re::SetLastSystemError(error); }
inline DWORD GetEnvironmentVariableA(LPCSTR name, LPSTR value, DWORD size) { return s3re::LauncherOption(name, value, size); }
inline HANDLE GetCurrentProcess() { return s3re::ThisProgram(); }
inline DWORD GetCurrentProcessId() { return 1; }
inline DWORD GetCurrentThreadId() { return s3re::ThisThreadNumber(); }
inline DWORD GetModuleFileNameA(HMODULE, LPSTR buffer, DWORD size) {  // (null: this program's, not S3.EXE's)
    return s3re::ProgramPath(buffer, size) ? static_cast<DWORD>(std::strlen(buffer)) : 0;
}
inline void Sleep(DWORD milliseconds) { s3re::PauseThread(milliseconds); }
inline DWORD GetTickCount() { return s3re::MillisecondsSinceStart(); }
inline void GetLocalTime(SYSTEMTIME* time) {
    const s3re::CalendarTime now = s3re::portable::LocalNow();
    static_assert(sizeof(now) == sizeof(*time));
    std::memcpy(time, &now, sizeof(now));
}
inline SIZE_T VirtualQuery(LPCVOID address, MEMORY_BASIC_INFORMATION* info, SIZE_T bytes) {
    static_assert(sizeof(*info) == sizeof(s3re::MemoryRegion));
    return s3re::DescribeMemory(address, info, bytes);
}
inline BOOL CreateDirectoryA(LPCSTR path, SECURITY_ATTRIBUTES*) { return s3re::CreateFolder(path, nullptr); }
inline BOOL CloseHandle(HANDLE handle) { return s3re::CloseObject(handle); }
inline BOOL SetEvent(HANDLE event) { return s3re::RaiseSignal(event); }
inline DWORD WaitForMultipleObjects(DWORD count, const HANDLE* handles, BOOL all, DWORD milliseconds) {
    return s3re::WaitForSeveral(count, handles, all, milliseconds);
}
inline HANDLE CreateThread(SECURITY_ATTRIBUTES*, SIZE_T stack, LPTHREAD_START_ROUTINE start, void* parameter,
                           DWORD flags, DWORD* id) {
    return s3re::StartThread(nullptr, static_cast<std::uint32_t>(stack), start, parameter, flags, id);
}
inline HRESULT CoCreateGuid(GUID* guid) { return s3re::NewUniqueNumber(guid); }
// (DirectDraw's and DirectPlay's answers come before this one: host/display.cpp, host/direct_play.cpp.)
inline HRESULT CoCreateInstance(REFGUID, IUnknown*, DWORD, REFIID, void** object) {
    *object = nullptr;
    return static_cast<HRESULT>(0x80040154);  // REGDB_E_CLASSNOTREG
}
