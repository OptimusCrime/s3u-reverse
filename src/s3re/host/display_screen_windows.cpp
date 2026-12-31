// The screen under our own DirectDraw on Windows (display_screen.h).

#include "host/display_screen.h"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <mutex>
#include <vector>

#include <dwmapi.h>

#include "log.h"

#pragma comment(lib, "dwmapi.lib")

namespace s3re::host::screen {

namespace {

std::recursive_mutex g_lock;

struct Screen {
    HWND window = nullptr;
    WNDPROC gameProcedure = nullptr;  // the window's own procedure
    std::uint32_t width = 0;          // the game's mode (0: none set)
    std::uint32_t height = 0;
    bool active = true;        // the game is the active program
    bool modeChanged = false;  // the desktop's mode is not in place
};
Screen g_screen;

}  // namespace

std::recursive_mutex& Lock() { return g_lock; }

void Prepare() {
    SetProcessDPIAware();  // (else Windows scales the window, in the game's screen mode too)
}

Size DesktopSize() {
    DEVMODEA mode{};
    mode.dmSize = sizeof(mode);
    EnumDisplaySettingsA(nullptr, ENUM_CURRENT_SETTINGS, &mode);
    return {mode.dmPelsWidth, mode.dmPelsHeight};
}

Size GameSize() { return g_screen.width != 0 ? Size{g_screen.width, g_screen.height} : DesktopSize(); }

bool HasMode() { return g_screen.width != 0; }

std::vector<Size> Sizes() {
    std::vector<Size> sizes;
    DEVMODEA mode{};
    mode.dmSize = sizeof(mode);
    for (DWORD k = 0; EnumDisplaySettingsA(nullptr, k, &mode); ++k) {
        const Size size{mode.dmPelsWidth, mode.dmPelsHeight};
        const bool known = std::any_of(sizes.begin(), sizes.end(), [&](const Size& other) {
            return other.width == size.width && other.height == size.height;
        });
        if (!known) {
            sizes.push_back(size);
        }
    }
    return sizes;
}

namespace {

void CoverScreen() {
    if (g_screen.window == nullptr) {
        return;
    }
    const Size size = DesktopSize();
    // (not waited for when another thread owns the window: that one may be waiting for this one)
    const bool own = GetWindowThreadProcessId(g_screen.window, nullptr) == GetCurrentThreadId();
    SetWindowPos(g_screen.window, HWND_TOPMOST, 0, 0, static_cast<int>(size.width), static_cast<int>(size.height),
                 SWP_NOACTIVATE | SWP_SHOWWINDOW | (own ? 0 : SWP_ASYNCWINDOWPOS));
}

void SetMode() {
    DEVMODEA mode{};
    mode.dmSize = sizeof(mode);
    mode.dmPelsWidth = g_screen.width;
    mode.dmPelsHeight = g_screen.height;
    mode.dmBitsPerPel = 32;
    mode.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL;
    const LONG result = ChangeDisplaySettingsExA(nullptr, &mode, nullptr, CDS_FULLSCREEN, nullptr);
    g_screen.modeChanged = result == DISP_CHANGE_SUCCESSFUL;
    if (!g_screen.modeChanged) {
        S3RE_LOG("display: the screen has no mode %ux%u (%ld): the picture is scaled", g_screen.width, g_screen.height,
                 result);
    }
    CoverScreen();
}

void RestoreMode() {
    if (g_screen.modeChanged) {
        ChangeDisplaySettingsExA(nullptr, nullptr, nullptr, 0, nullptr);
    }
    g_screen.modeChanged = false;
}

LRESULT CALLBACK ScreenWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_ACTIVATEAPP) {
        const std::lock_guard<std::recursive_mutex> guard(g_lock);
        const bool active = wParam != 0;
        if (g_screen.width != 0 && active != g_screen.active) {
            g_screen.active = active;
            if (active) {
                ShowWindow(window, SW_RESTORE);
                SetMode();
            } else {
                RestoreMode();
                SetWindowPos(window, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                ShowWindow(window, SW_MINIMIZE);
            }
        }
        g_screen.active = active;
    }
    return CallWindowProcA(g_screen.gameProcedure, window, message, wParam, lParam);
}

}  // namespace

void UseWindow(void* handle) {
    const auto window = static_cast<HWND>(handle);
    if (window == nullptr || window == g_screen.window) {
        CoverScreen();
        return;
    }
    if (g_screen.window != nullptr && IsWindow(g_screen.window)) {
        SetWindowLongPtrA(g_screen.window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_screen.gameProcedure));
    }
    g_screen.window = window;
    g_screen.gameProcedure = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrA(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&ScreenWindowProc)));
    CoverScreen();
}

void EnterMode(Size size) {
    g_screen.width = size.width;
    g_screen.height = size.height;
    SetMode();
}

void LeaveMode() {
    RestoreMode();
    g_screen.width = 0;
    g_screen.height = 0;
}

// As large as fits into the window, in the middle.
void Show(const std::uint8_t* pixels, Size size) {
    if (g_screen.window == nullptr || !g_screen.active) {
        return;
    }
    RECT client;
    if (!GetClientRect(g_screen.window, &client) || client.right <= 0 || client.bottom <= 0) {
        return;
    }
    const double scale =
        (std::min)(static_cast<double>(client.right) / size.width, static_cast<double>(client.bottom) / size.height);
    const int width = static_cast<int>(size.width * scale + 0.5);
    const int height = static_cast<int>(size.height * scale + 0.5);
    const HDC dc = GetDC(g_screen.window);
    if (dc == nullptr) {
        return;
    }
    struct {
        BITMAPINFOHEADER header;
        std::uint32_t masks[3];
    } info{};
    info.header.biSize = sizeof(info.header);
    info.header.biWidth = static_cast<LONG>(size.width);
    info.header.biHeight = -static_cast<LONG>(size.height);  // the top row first
    info.header.biPlanes = 1;
    info.header.biBitCount = 16;
    info.header.biCompression = BI_BITFIELDS;
    info.masks[0] = 0xf800;
    info.masks[1] = 0x07e0;
    info.masks[2] = 0x001f;
    SetStretchBltMode(dc, COLORONCOLOR);
    StretchDIBits(dc, (client.right - width) / 2, (client.bottom - height) / 2, width, height, 0, 0,
                  static_cast<int>(size.width), static_cast<int>(size.height), pixels,
                  reinterpret_cast<const BITMAPINFO*>(&info), DIB_RGB_COLORS, SRCCOPY);
    ReleaseDC(g_screen.window, dc);
}

void WaitForRefresh() { DwmFlush(); }

}  // namespace s3re::host::screen
