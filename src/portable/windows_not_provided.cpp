// Windows functions the portable program has no replacement for yet: a call
// says which one and ends the program, so that no check passes without it.

#include "windows.h"

#include <cstdio>
#include <cstdlib>

namespace {

[[noreturn]] void NotProvided(const char* name) {
    std::fprintf(stderr, "s3re: the portable program has no %s yet\n", name);
    std::fflush(nullptr);
    std::_Exit(99);
}

}  // namespace

HDC BeginPaint(HWND, PAINTSTRUCT*) { NotProvided("BeginPaint"); }
BOOL ClientToScreen(HWND, POINT*) { NotProvided("ClientToScreen"); }
BOOL ClipCursor(const RECT*) { NotProvided("ClipCursor"); }
HRESULT CoCreateInstance(REFGUID, IUnknown*, DWORD, REFIID, void**) { NotProvided("CoCreateInstance"); }
HDC CreateCompatibleDC(HDC) { NotProvided("CreateCompatibleDC"); }
HBITMAP CreateDIBSection(HDC, const void*, UINT, void**, HANDLE, DWORD) { NotProvided("CreateDIBSection"); }
HFONT CreateFontA(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD,
    LPCSTR) { NotProvided("CreateFontA"); }
HFONT CreateFontIndirectA(const LOGFONTA*) { NotProvided("CreateFontIndirectA"); }
HGDIOBJ CreatePen(int, int, COLORREF) { NotProvided("CreatePen"); }
HRGN CreateRectRgn(int, int, int, int) { NotProvided("CreateRectRgn"); }
HWND CreateWindowExA(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE,
    void*) { NotProvided("CreateWindowExA"); }
LRESULT DefWindowProcA(HWND, UINT, WPARAM, LPARAM) { NotProvided("DefWindowProcA"); }
BOOL DeleteDC(HDC) { NotProvided("DeleteDC"); }
BOOL DeleteObject(HGDIOBJ) { NotProvided("DeleteObject"); }
BOOL DestroyWindow(HWND) { NotProvided("DestroyWindow"); }
LRESULT DispatchMessageA(const MSG*) { NotProvided("DispatchMessageA"); }
int DrawTextA(HDC, LPCSTR, int, RECT*, UINT) { NotProvided("DrawTextA"); }
BOOL EndPaint(HWND, const PAINTSTRUCT*) { NotProvided("EndPaint"); }
BOOL GdiFlush() { NotProvided("GdiFlush"); }
HWND GetActiveWindow() { NotProvided("GetActiveWindow"); }
BOOL GetClientRect(HWND, RECT*) { NotProvided("GetClientRect"); }
HGDIOBJ GetCurrentObject(HDC, UINT) { NotProvided("GetCurrentObject"); }
BOOL GetCursorPos(POINT*) { NotProvided("GetCursorPos"); }
HDC GetDC(HWND) { NotProvided("GetDC"); }
int GetDeviceCaps(HDC, int) { NotProvided("GetDeviceCaps"); }
HWND GetLastActivePopup(HWND) { NotProvided("GetLastActivePopup"); }
BOOL GetMessageA(MSG*, HWND, UINT, UINT) { NotProvided("GetMessageA"); }
DWORD GetMessagePos() { NotProvided("GetMessagePos"); }
HGDIOBJ GetStockObject(int) { NotProvided("GetStockObject"); }
int GetSystemMetrics(int) { NotProvided("GetSystemMetrics"); }
BOOL GetTextExtentExPointA(HDC, LPCSTR, int, int, int*, int*, SIZE*) { NotProvided("GetTextExtentExPointA"); }
BOOL GetTextExtentPoint32A(HDC, LPCSTR, int, SIZE*) { NotProvided("GetTextExtentPoint32A"); }
BOOL GetTextMetricsA(HDC, TEXTMETRICA*) { NotProvided("GetTextMetricsA"); }
LONG_PTR GetWindowLongPtrA(HWND, int) { NotProvided("GetWindowLongPtrA"); }
BOOL LineTo(HDC, int, int) { NotProvided("LineTo"); }
HCURSOR LoadCursorA(HINSTANCE, LPCSTR) { NotProvided("LoadCursorA"); }
HICON LoadIconA(HINSTANCE, LPCSTR) { NotProvided("LoadIconA"); }
BOOL mciGetErrorStringA(DWORD, LPSTR, UINT) { NotProvided("mciGetErrorStringA"); }
DWORD mciSendStringA(LPCSTR, LPSTR, UINT, HWND) { NotProvided("mciSendStringA"); }
int MessageBoxA(HWND, LPCSTR, LPCSTR, UINT) { NotProvided("MessageBoxA"); }
BOOL MoveToEx(HDC, int, int, POINT*) { NotProvided("MoveToEx"); }
BOOL MoveWindow(HWND, int, int, int, int, BOOL) { NotProvided("MoveWindow"); }
DWORD MsgWaitForMultipleObjects(DWORD, const HANDLE*, BOOL, DWORD,
    DWORD) { NotProvided("MsgWaitForMultipleObjects"); }
BOOL PeekMessageA(MSG*, HWND, UINT, UINT, UINT) { NotProvided("PeekMessageA"); }
BOOL PostMessageA(HWND, UINT, WPARAM, LPARAM) { NotProvided("PostMessageA"); }
void PostQuitMessage(int) { NotProvided("PostQuitMessage"); }
void RaiseException(DWORD, DWORD, DWORD, const ULONG_PTR*) { NotProvided("RaiseException"); }
ATOM RegisterClassA(const WNDCLASSA*) { NotProvided("RegisterClassA"); }
ATOM RegisterClassExA(const WNDCLASSEXA*) { NotProvided("RegisterClassExA"); }
int ReleaseDC(HWND, HDC) { NotProvided("ReleaseDC"); }
int SelectClipRgn(HDC, HRGN) { NotProvided("SelectClipRgn"); }
HGDIOBJ SelectObject(HDC, HGDIOBJ) { NotProvided("SelectObject"); }
LRESULT SendMessageA(HWND, UINT, WPARAM, LPARAM) { NotProvided("SendMessageA"); }
LRESULT SendMessageTimeoutA(HWND, UINT, WPARAM, LPARAM, UINT, UINT,
    DWORD_PTR*) { NotProvided("SendMessageTimeoutA"); }
COLORREF SetBkColor(HDC, COLORREF) { NotProvided("SetBkColor"); }
int SetBkMode(HDC, int) { NotProvided("SetBkMode"); }
HCURSOR SetCursor(HCURSOR) { NotProvided("SetCursor"); }
COLORREF SetTextColor(HDC, COLORREF) { NotProvided("SetTextColor"); }
LONG_PTR SetWindowLongPtrA(HWND, int, LONG_PTR) { NotProvided("SetWindowLongPtrA"); }
BOOL ShellExecuteExA(struct SHELLEXECUTEINFOA*) { NotProvided("ShellExecuteExA"); }
int ShowCursor(BOOL) { NotProvided("ShowCursor"); }
BOOL ShowWindow(HWND, int) { NotProvided("ShowWindow"); }
BOOL TextOutA(HDC, int, int, LPCSTR, int) { NotProvided("TextOutA"); }
BOOL TranslateMessage(const MSG*) { NotProvided("TranslateMessage"); }
LONG RpcStringFreeA(BYTE**) { NotProvided("RpcStringFreeA"); }
LONG UuidToStringA(const GUID*, BYTE**) { NotProvided("UuidToStringA"); }
