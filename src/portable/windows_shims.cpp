// The drawing and window functions that other files still call by Windows' names, answered
// by the ones of system/drawing.h and system/windowing.h. To be removed with their users:
//   host/display.cpp        CreateCompatibleDC, DeleteDC, CreateDIBSection, SelectObject,
//                           DeleteObject, GdiFlush
//   src/host/cd_audio.cpp   PostMessageA
//   system/c_library.cpp    GetActiveWindow, GetLastActivePopup, MessageBoxA
//   system/threads.cpp      MsgWaitForMultipleObjects (through the import table)

#include "windows.h"

#include "system/drawing.h"
#include "system/window_events.h"
#include "system/windowing.h"

HDC CreateCompatibleDC(HDC dc) { return static_cast<HDC>(s3re::NewDeviceContext(dc)); }
BOOL DeleteDC(HDC dc) { return s3re::DropDeviceContext(dc); }
HBITMAP CreateDIBSection(HDC dc, const void* info, UINT usage, void** bits, HANDLE section, DWORD offset) {
    return static_cast<HBITMAP>(s3re::NewDrawingPicture(dc, info, usage, bits, section, offset));
}
HGDIOBJ SelectObject(HDC dc, HGDIOBJ object) { return s3re::UseForDrawing(dc, object); }
BOOL DeleteObject(HGDIOBJ object) { return s3re::DropDrawingObject(object); }
BOOL GdiFlush() { return s3re::FinishDrawing(); }

BOOL PostMessageA(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    return s3re::PostToWindow(window, message, wParam, static_cast<std::uintptr_t>(lParam));
}

// (Whose message box it is makes no difference here: AskUser.)
HWND GetActiveWindow() { return nullptr; }
HWND GetLastActivePopup(HWND window) { return window; }
int MessageBoxA(HWND window, LPCSTR text, LPCSTR caption, UINT type) {
    return s3re::AskUser(window, text, caption, type);
}

DWORD MsgWaitForMultipleObjects(DWORD count, const HANDLE* handles, BOOL all, DWORD milliseconds, DWORD wakeMask) {
    return wakeMask == 0 ? WaitForMultipleObjects(count, handles, all, milliseconds)
                         : s3re::portable::WaitWithMessages(count, handles, all, milliseconds);
}
