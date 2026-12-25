#pragma once

// Included by windows.h: functions around the screen and the sound. Those for drawing and
// windows are in windows_shims.cpp, until their last users call system/drawing.h and
// system/windowing.h; the timers in windows_objects.cpp; the others in
// windows_not_provided.cpp, which ends the program with the name of one it doesn't have.

HRESULT CoCreateInstance(REFGUID id, IUnknown* outer, DWORD context, REFIID interfaceId, void** object);
HDC CreateCompatibleDC(HDC dc);
HBITMAP CreateDIBSection(HDC dc, const void* info, UINT usage, void** bits, HANDLE section, DWORD offset);
BOOL DeleteDC(HDC dc);
BOOL DeleteObject(HGDIOBJ object);
BOOL GdiFlush();
HWND GetActiveWindow();
HWND GetLastActivePopup(HWND window);
BOOL mciGetErrorStringA(DWORD error, LPSTR text, UINT size);
DWORD mciSendStringA(LPCSTR command, LPSTR result, UINT size, HWND window);
int MessageBoxA(HWND window, LPCSTR text, LPCSTR caption, UINT type);
DWORD MsgWaitForMultipleObjects(DWORD count, const HANDLE* handles, BOOL all, DWORD milliseconds, DWORD wakeMask);
BOOL PostMessageA(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
void RaiseException(DWORD code, DWORD flags, DWORD count, const ULONG_PTR* arguments);
HGDIOBJ SelectObject(HDC dc, HGDIOBJ object);
BOOL ShellExecuteExA(struct SHELLEXECUTEINFOA* info);
DWORD timeBeginPeriod(UINT period);
DWORD timeEndPeriod(UINT period);
DWORD timeGetTime();
DWORD timeKillEvent(UINT id);
DWORD timeSetEvent(UINT delay, UINT resolution, void (*procedure)(UINT, UINT, DWORD_PTR, DWORD_PTR, DWORD_PTR),
    DWORD_PTR user, UINT flags);
LONG RpcStringFreeA(BYTE** text);
LONG UuidToStringA(const GUID* id, BYTE** text);
