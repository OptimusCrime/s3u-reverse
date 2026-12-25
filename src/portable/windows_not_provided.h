#pragma once

// Included by windows.h: functions for the screen, windows, the mouse, fonts
// and sound, to be replaced by a platform layer (docs/portable_plan.md, step
// 3). windows_not_provided.cpp ends the program with the name of the one
// called. (The timers are there: windows_objects.cpp.)

HDC BeginPaint(HWND window, PAINTSTRUCT* paint);
BOOL ClientToScreen(HWND window, POINT* point);
BOOL ClipCursor(const RECT* rect);
HRESULT CoCreateInstance(REFGUID id, IUnknown* outer, DWORD context, REFIID interfaceId, void** object);
HDC CreateCompatibleDC(HDC dc);
HBITMAP CreateDIBSection(HDC dc, const void* info, UINT usage, void** bits, HANDLE section, DWORD offset);
HFONT CreateFontA(int height, int width, int escapement, int orientation, int weight, DWORD italic, DWORD underline,
    DWORD strikeOut, DWORD charSet, DWORD outPrecision, DWORD clipPrecision, DWORD quality, DWORD pitchAndFamily,
    LPCSTR face);
HFONT CreateFontIndirectA(const LOGFONTA* font);
HGDIOBJ CreatePen(int style, int width, COLORREF colour);
HRGN CreateRectRgn(int left, int top, int right, int bottom);
HWND CreateWindowExA(DWORD exStyle, LPCSTR className, LPCSTR title, DWORD style, int x, int y, int width, int height,
    HWND parent, HMENU menu, HINSTANCE instance, void* parameter);
LRESULT DefWindowProcA(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
BOOL DeleteDC(HDC dc);
BOOL DeleteObject(HGDIOBJ object);
BOOL DestroyWindow(HWND window);
LRESULT DispatchMessageA(const MSG* message);
int DrawTextA(HDC dc, LPCSTR text, int length, RECT* rect, UINT format);
BOOL EndPaint(HWND window, const PAINTSTRUCT* paint);
BOOL GdiFlush();
HWND GetActiveWindow();
BOOL GetClientRect(HWND window, RECT* rect);
HGDIOBJ GetCurrentObject(HDC dc, UINT type);
BOOL GetCursorPos(POINT* point);
HDC GetDC(HWND window);
int GetDeviceCaps(HDC dc, int index);
HWND GetLastActivePopup(HWND window);
BOOL GetMessageA(MSG* message, HWND window, UINT first, UINT last);
DWORD GetMessagePos();
HGDIOBJ GetStockObject(int object);
int GetSystemMetrics(int index);
BOOL GetTextExtentExPointA(HDC dc, LPCSTR text, int length, int width, int* fits, int* widths, SIZE* size);
BOOL GetTextExtentPoint32A(HDC dc, LPCSTR text, int length, SIZE* size);
BOOL GetTextMetricsA(HDC dc, TEXTMETRICA* metrics);
LONG_PTR GetWindowLongPtrA(HWND window, int index);
BOOL LineTo(HDC dc, int x, int y);
HCURSOR LoadCursorA(HINSTANCE instance, LPCSTR name);
HICON LoadIconA(HINSTANCE instance, LPCSTR name);
BOOL mciGetErrorStringA(DWORD error, LPSTR text, UINT size);
DWORD mciSendStringA(LPCSTR command, LPSTR result, UINT size, HWND window);
int MessageBoxA(HWND window, LPCSTR text, LPCSTR caption, UINT type);
BOOL MoveToEx(HDC dc, int x, int y, POINT* previous);
BOOL MoveWindow(HWND window, int x, int y, int width, int height, BOOL repaint);
DWORD MsgWaitForMultipleObjects(DWORD count, const HANDLE* handles, BOOL all, DWORD milliseconds, DWORD wakeMask);
BOOL PeekMessageA(MSG* message, HWND window, UINT first, UINT last, UINT remove);
BOOL PostThreadMessageA(DWORD thread, UINT message, WPARAM wParam, LPARAM lParam);
using WNDENUMPROC = BOOL(CALLBACK*)(HWND window, LPARAM parameter);
BOOL EnumWindows(WNDENUMPROC each, LPARAM parameter);
DWORD GetWindowThreadProcessId(HWND window, DWORD* process);
BOOL PostMessageA(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
void PostQuitMessage(int code);
void RaiseException(DWORD code, DWORD flags, DWORD count, const ULONG_PTR* arguments);
ATOM RegisterClassA(const WNDCLASSA* windowClass);
ATOM RegisterClassExA(const WNDCLASSEXA* windowClass);
int ReleaseDC(HWND window, HDC dc);
int SelectClipRgn(HDC dc, HRGN region);
HGDIOBJ SelectObject(HDC dc, HGDIOBJ object);
LRESULT SendMessageA(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
LRESULT SendMessageTimeoutA(HWND window, UINT message, WPARAM wParam, LPARAM lParam, UINT flags, UINT timeout,
    DWORD_PTR* result);
COLORREF SetBkColor(HDC dc, COLORREF colour);
int SetBkMode(HDC dc, int mode);
HCURSOR SetCursor(HCURSOR cursor);
COLORREF SetTextColor(HDC dc, COLORREF colour);
LONG_PTR SetWindowLongPtrA(HWND window, int index, LONG_PTR value);
BOOL ShellExecuteExA(struct SHELLEXECUTEINFOA* info);
int ShowCursor(BOOL show);
BOOL ShowWindow(HWND window, int show);
BOOL TextOutA(HDC dc, int x, int y, LPCSTR text, int length);
DWORD timeBeginPeriod(UINT period);
DWORD timeEndPeriod(UINT period);
DWORD timeGetTime();
DWORD timeKillEvent(UINT id);
DWORD timeSetEvent(UINT delay, UINT resolution, void (*procedure)(UINT, UINT, DWORD_PTR, DWORD_PTR, DWORD_PTR),
    DWORD_PTR user, UINT flags);
BOOL TranslateMessage(const MSG* message);
LONG RpcStringFreeA(BYTE** text);
LONG UuidToStringA(const GUID* id, BYTE** text);
