#include "platform/platform_check.h"

#include <windows.h>

#include <cstdio>

namespace s3re::platform_check {

namespace {

bool Send(INPUT input) { return IsInFront() && SendInput(1, &input, sizeof(input)) == 1; }

}  // namespace

bool IsInFront() {
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    return process == GetCurrentProcessId();
}

bool PressKey(std::uint32_t scanCode, bool down) {
    INPUT input{};
    input.type = INPUT_KEYBOARD;
    input.ki.wScan = static_cast<WORD>(scanCode & 0xff);
    input.ki.dwFlags = KEYEVENTF_SCANCODE | ((scanCode & 0x100) != 0 ? KEYEVENTF_EXTENDEDKEY : 0u) |
                       (down ? 0u : KEYEVENTF_KEYUP);
    if (scanCode == 0x145) {  // (Num Lock's number alone means another key)
        input.ki.wVk = VK_NUMLOCK;
        input.ki.dwFlags &= ~static_cast<DWORD>(KEYEVENTF_SCANCODE);
    }
    return Send(input);
}

bool MoveMouse(int x, int y) {
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dx = x;
    input.mi.dy = y;
    input.mi.dwFlags = MOUSEEVENTF_MOVE;
    return Send(input);
}

bool PressButton(int button, bool down) {
    constexpr DWORD kFlags[3][2] = {{MOUSEEVENTF_LEFTUP, MOUSEEVENTF_LEFTDOWN},
                                    {MOUSEEVENTF_RIGHTUP, MOUSEEVENTF_RIGHTDOWN},
                                    {MOUSEEVENTF_MIDDLEUP, MOUSEEVENTF_MIDDLEDOWN}};
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = kFlags[button][down ? 1 : 0];
    return Send(input);
}

void PutPointer(int x, int y) {
    // (as a movement: SetCursorPos alone is told late)
    if (!IsInFront()) {
        SetCursorPos(x, y);
        return;
    }
    const auto across = [](int at, int size) { return (at * 65536 + size - 1) / size; };
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dx = across(x, GetSystemMetrics(SM_CXSCREEN));
    input.mi.dy = across(y, GetSystemMetrics(SM_CYSCREEN));
    input.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE;
    Send(input);
}

void WherePointer(int* x, int* y) {
    POINT point{};
    GetCursorPos(&point);
    *x = point.x;
    *y = point.y;
}

std::string DescribePointer() {
    CURSORINFO cursor{sizeof(cursor), 0, nullptr, {}};
    GetCursorInfo(&cursor);
    if ((cursor.flags & CURSOR_SHOWING) == 0 || cursor.hCursor == nullptr) {
        return "hidden";
    }
    ICONINFO icon{};
    GetIconInfo(cursor.hCursor, &icon);
    BITMAP bitmap{};
    GetObjectW(icon.hbmColor != nullptr ? icon.hbmColor : icon.hbmMask, sizeof(bitmap), &bitmap);
    std::uint32_t sum = 0;
    if (icon.hbmColor != nullptr) {
        // Drawn on grey, as the user sees it.
        BITMAPINFO info{};
        info.bmiHeader = {sizeof(info.bmiHeader), bitmap.bmWidth, -bitmap.bmHeight, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
        void* memory = nullptr;
        const HDC dc = CreateCompatibleDC(nullptr);
        const HBITMAP picture = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &memory, nullptr, 0);
        const HGDIOBJ before = SelectObject(dc, picture);
        const RECT all{0, 0, bitmap.bmWidth, bitmap.bmHeight};
        FillRect(dc, &all, static_cast<HBRUSH>(GetStockObject(GRAY_BRUSH)));
        DrawIconEx(dc, 0, 0, cursor.hCursor, 0, 0, 0, nullptr, DI_NORMAL);
        GdiFlush();
        for (long k = 0; k < bitmap.bmWidth * bitmap.bmHeight; ++k) {
            sum = sum * 31 + (static_cast<const std::uint32_t*>(memory)[k] & 0xffffff);
        }
        SelectObject(dc, before);
        DeleteObject(picture);
        DeleteDC(dc);
    }
    char text[120];
    std::snprintf(text, sizeof(text), "%ldx%ld hot %lu,%lu pixels %08x", bitmap.bmWidth, bitmap.bmHeight, icon.xHotspot,
                  icon.yHotspot, sum);
    DeleteObject(icon.hbmColor);
    DeleteObject(icon.hbmMask);
    return text;
}

bool CloseWindow() { return IsInFront() && PostMessageW(GetForegroundWindow(), WM_CLOSE, 0, 0) != 0; }

std::vector<std::uint32_t> ReadScreen(int* width, int* height) {
    *width = GetSystemMetrics(SM_CXSCREEN);
    *height = GetSystemMetrics(SM_CYSCREEN);
    std::vector<std::uint32_t> pixels(static_cast<std::size_t>(*width) * static_cast<std::size_t>(*height));
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(info.bmiHeader), *width, -*height, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    const HDC screen = GetDC(nullptr);
    const HDC dc = CreateCompatibleDC(screen);
    const HBITMAP bitmap = CreateCompatibleBitmap(screen, *width, *height);
    const HGDIOBJ before = SelectObject(dc, bitmap);
    BitBlt(dc, 0, 0, *width, *height, screen, 0, 0, SRCCOPY);
    SelectObject(dc, before);
    GetDIBits(dc, bitmap, 0, static_cast<UINT>(*height), pixels.data(), &info, DIB_RGB_COLORS);
    DeleteObject(bitmap);
    DeleteDC(dc);
    ReleaseDC(nullptr, screen);
    return pixels;
}

}  // namespace s3re::platform_check
