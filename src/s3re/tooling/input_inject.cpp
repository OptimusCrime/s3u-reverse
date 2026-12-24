// Scripted input as real window messages (input_inject.h).
//
// The game's input path: the console thread (the main thread) owns the game
// window; its window procedure (DirectX::CGameMainWindow::WindowProc) calls
// CSiedlerMainWindow's handlers (OnLButtonDown 0x45b630, OnKey 0x45b370,
// OnChar 0x45b420, OnMouseMove 0x45be80, ...), which push input messages on
// the console queue (CConsoleThread +0x48): in the menus the menu draw
// thread reads it, in a game the logic thread (it is CLogicThread's
// ui_events +0x3c0, read by ProcessEvents 0x524fa0 at the start of each
// step).
//
// An injected message is sent (SendMessageTimeout) to the game window as a
// registered private message whose wParam points at the real message; the
// game window is subclassed here, and the subclass procedure hands the
// real message to the game's window procedure (CallWindowProc), on the
// console thread, as Windows would dispatch it. Because the send is
// synchronous, the input message is on the console queue when the call
// returns: sent from the logic thread before its step (input_script.cpp),
// the step handles it, at a fixed tick.
//
// While an injected message is handled, GetMessagePos (which OnKey and
// OnChar use for the message's position) answers the last injected mouse
// point (a detour on user32's GetMessagePos, active only on that thread at
// that time). From the first injection on, real mouse and keyboard
// messages to the game window (posted by Windows for the user's mouse or
// keys) are dropped and counted, so that nothing the user does reaches the
// game during a scripted run.
//
// Mouse points are the game's screen coordinates: the handlers convert the
// client point with ClientToScreen, so the client point sent is the wanted
// point minus the client area's origin (0, 0 in full screen; the window's
// frame offset with --windowed).
//
// Tooling, not a reimplementation: the same in --original mode.

#include "tooling/input_inject.h"

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"

#include "log.h"

#include <windows.h>
#include <detours.h>

#include <atomic>
#include <cstdint>

namespace s3re::tooling {

namespace {

struct Injected {
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
};

UINT g_injectMessage = 0;
std::atomic<HWND> g_window{nullptr};
WNDPROC g_previousProc = nullptr;
std::atomic<DWORD> g_injectingThread{0};
std::atomic<LONG> g_pointX{0};
std::atomic<LONG> g_pointY{0};
std::atomic<bool> g_filter{false};
std::atomic<unsigned long> g_dropped{0};
CRITICAL_SECTION g_lock;
bool g_lockReady = false;

using GetMessagePosFn = DWORD(WINAPI*)();
GetMessagePosFn g_trueGetMessagePos = nullptr;

DWORD WINAPI InjectGetMessagePos() {
    if (g_injectingThread.load() == GetCurrentThreadId()) {
        return static_cast<DWORD>(MAKELONG(static_cast<WORD>(g_pointX.load()), static_cast<WORD>(g_pointY.load())));
    }
    return g_trueGetMessagePos();
}

bool IsUserInput(UINT message) {
    return (message >= WM_MOUSEFIRST && message <= WM_MOUSELAST) ||
           (message >= WM_KEYFIRST && message <= WM_KEYLAST);
}

LRESULT CALLBACK InjectWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == g_injectMessage && g_injectMessage != 0) {
        const auto* injected = reinterpret_cast<const Injected*>(wParam);
        g_injectingThread = GetCurrentThreadId();
        const LRESULT result =
            CallWindowProcA(g_previousProc, window, injected->message, injected->wParam, injected->lParam);
        g_injectingThread = 0;
        return result;
    }
    if (g_filter.load() && IsUserInput(message)) {
        const unsigned long dropped = ++g_dropped;
        if (dropped <= 5 || dropped % 1000 == 0) {
            S3RE_LOG("input: real input message 0x%x to the game window dropped (%lu so far)", message, dropped);
        }
        return 0;
    }
    return CallWindowProcA(g_previousProc, window, message, wParam, lParam);
}

struct FindState {
    HWND best = nullptr;
    LONG bestArea = -1;
};

BOOL CALLBACK FindWindowCallback(HWND window, LPARAM parameter) {
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    if (pid != GetCurrentProcessId() || !IsWindowVisible(window) || GetWindow(window, GW_OWNER) != nullptr) {
        return TRUE;
    }
    auto* state = reinterpret_cast<FindState*>(parameter);
    RECT rect{};
    GetWindowRect(window, &rect);
    const LONG area = (rect.right - rect.left) * (rect.bottom - rect.top);
    if (area > state->bestArea) {
        state->best = window;
        state->bestArea = area;
    }
    return TRUE;
}

// The game window, subclassed (once; again if it was replaced).
HWND GameWindow() {
    HWND window = g_window.load();
    if (window != nullptr && IsWindow(window)) {
        return window;
    }
    FindState state;
    EnumWindows(FindWindowCallback, reinterpret_cast<LPARAM>(&state));
    window = state.best;
    if (window == nullptr) {
        S3RE_LOG("input: the game window was not found");
        return nullptr;
    }
    char className[128] = {};
    GetClassNameA(window, className, sizeof(className));
    g_previousProc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrA(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&InjectWindowProc)));
    g_window = window;
    g_filter = true;
    S3RE_LOG("input: game window %p (class '%s', thread %lu) subclassed; real mouse and key input is dropped from now on",
             static_cast<void*>(window), className, GetWindowThreadProcessId(window, nullptr));
    return window;
}

bool Send(UINT message, WPARAM wParam, LPARAM lParam) {
    if (g_injectMessage == 0) {
        g_injectMessage = RegisterWindowMessageA("s3re input injection");
    }
    if (!g_lockReady) {
        S3RE_LOG("input: injection not installed (no input or menu script)");
        return false;
    }
    EnterCriticalSection(&g_lock);
    const HWND window = GameWindow();
    bool ok = false;
    if (window != nullptr) {
        Injected injected{message, wParam, lParam};
        DWORD_PTR result = 0;
        ok = SendMessageTimeoutA(window, g_injectMessage, reinterpret_cast<WPARAM>(&injected), 0, SMTO_NORMAL, 10000,
                                 &result) != 0;
        if (!ok) {
            S3RE_LOG("input: message 0x%x not delivered (SendMessageTimeout error %lu)", message, GetLastError());
        }
    }
    LeaveCriticalSection(&g_lock);
    return ok;
}

bool EnvironmentSet(const char* name) {
    return GetEnvironmentVariableA(name, nullptr, 0) > 0;
}

}  // namespace

void InstallInputInjection() {
    if (!EnvironmentSet("S3RE_INPUT_SCRIPT") && !EnvironmentSet("S3RE_MENU_SCRIPT") &&
        !EnvironmentSet("S3RE_LAN_CELLS") && !EnvironmentSet("S3RE_LAN_SETUP_TEAMS")) {
        return;
    }
    InitializeCriticalSection(&g_lock);
    g_lockReady = true;
    g_injectMessage = RegisterWindowMessageA("s3re input injection");
    g_trueGetMessagePos =
        reinterpret_cast<GetMessagePosFn>(GetProcAddress(GetModuleHandleA("user32.dll"), "GetMessagePos"));
    if (g_trueGetMessagePos == nullptr) {
        S3RE_LOG("input: GetMessagePos not found; key positions are the real ones");
        return;
    }
    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    DetourAttach(reinterpret_cast<void**>(&g_trueGetMessagePos), reinterpret_cast<void*>(&InjectGetMessagePos));
    const LONG error = DetourTransactionCommit();
    S3RE_LOG("input: injection ready (GetMessagePos detour: %ld)", error);
}

bool InjectMouse(unsigned message, std::uint32_t keys, int x, int y) {
    g_pointX = x;
    g_pointY = y;
    HWND window = g_window.load();
    if (window == nullptr || !IsWindow(window)) {
        if (!g_lockReady) {
            return false;
        }
        EnterCriticalSection(&g_lock);
        window = GameWindow();
        LeaveCriticalSection(&g_lock);
        if (window == nullptr) {
            return false;
        }
    }
    POINT origin{0, 0};
    ClientToScreen(window, &origin);
    const LPARAM lParam = MAKELPARAM(static_cast<WORD>(static_cast<short>(x - origin.x)),
                                     static_cast<WORD>(static_cast<short>(y - origin.y)));
    return Send(message, keys, lParam);
}

bool InjectKey(unsigned vk, bool down) {
    const UINT scan = MapVirtualKeyA(vk, 0);  // MAPVK_VK_TO_VSC
    LPARAM lParam = 1 | static_cast<LPARAM>(scan << 16);
    if (!down) {
        lParam |= static_cast<LPARAM>(0xC0000000u);  // previous state down, transition up
    }
    return Send(down ? WM_KEYDOWN : WM_KEYUP, vk, lParam);
}

bool InjectChar(unsigned ch) {
    return Send(WM_CHAR, ch, 1);
}

bool InjectMessage(unsigned message, std::uintptr_t wParam, std::intptr_t lParam) {
    return Send(message, static_cast<WPARAM>(wParam), static_cast<LPARAM>(lParam));
}

void InjectClick(int x, int y, bool right) {
    InjectMouse(WM_MOUSEMOVE, 0, x, y);
    InjectMouse(right ? WM_RBUTTONDOWN : WM_LBUTTONDOWN, right ? MK_RBUTTON : MK_LBUTTON, x, y);
    InjectMouse(right ? WM_RBUTTONUP : WM_LBUTTONUP, 0, x, y);
}

namespace {

// The CScreenElement virtual base of a control or group, whatever its class:
// all have their vbptr right after the vptr.
const game::ui::CScreenElement* ElementOf(std::uintptr_t object) {
    const std::uintptr_t place = object + sizeof(void*);
    const auto* vbtable = *reinterpret_cast<const std::int32_t* const*>(place);  // raw-ok: the vbptr
    return reinterpret_cast<const game::ui::CScreenElement*>(place + vbtable[1]);
}

}  // namespace

RECT ControlRect(std::uintptr_t object) {
    return ElementOf(object)->rect;
}

bool ListViewCellCenter(std::uintptr_t view, std::uint32_t line, std::uint32_t column, int* x, int* y) {
    const auto& list = *reinterpret_cast<const game::ui::CListView*>(view);
    const watcom::VectorBase& lines = *list.lines.Plain();
    const watcom::VectorBase& columns = *list.columns.Plain();
    if (line >= lines.length || column >= columns.length) {
        return false;
    }
    const auto& entry = static_cast<const game::ListLine*>(lines.data)[line];
    const auto& col = static_cast<const game::ListColumn*>(columns.data)[column];
    *x = col.x + col.width / 2;
    *y = entry.y + entry.height / 2;
    return true;
}

void ListBoxLineCenter(std::uintptr_t listBox, std::uint32_t line, int* x, int* y) {
    const auto& box = *reinterpret_cast<const game::ui::CListBox*>(listBox);
    const auto lineHeight = static_cast<std::int32_t>(box.line_height);
    *x = (box.text_rect.left + box.text_rect.right) / 2;
    *y = box.text_rect.top + (static_cast<int>(line) - box.first_visible) * lineHeight + lineHeight / 2;
}

void LastInjectedPoint(int* x, int* y) {
    *x = g_pointX.load();
    *y = g_pointY.load();
}

}  // namespace s3re::tooling
