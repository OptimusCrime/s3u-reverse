// Windows, their messages and the mouse pointer (docs/portable_plan.md, step 3).
//
// The game's one visible window is the platform's (platform/platform.h); the others
// (the CD music's) only get messages. Every thread has its queue. The platform's
// events become messages when the window's thread asks for messages or waits for them.
//
// "The screen" the game sees is the picture in the window: positions on it and in the
// window are the same.

#include "objects.h"

#include "game/globals.h"
#include "host/our_data.h"
#include "log.h"
#include "platform/platform.h"
#include "system/languages.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>
#include <deque>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace s3re::portable {
namespace {

constexpr UINT kWmQuit = 0x12;
constexpr UINT kWmActivateApp = 0x1c;
constexpr UINT kWmDisplayChange = 0x7e;
constexpr UINT kWmNcCreate = 0x81;
constexpr UINT kWmNcDestroy = 0x82;
constexpr UINT kWmKeyDown = 0x100;
constexpr UINT kWmKeyUp = 0x101;
constexpr UINT kWmChar = 0x102;
constexpr UINT kWmSysKeyDown = 0x104;
constexpr UINT kWmSysKeyUp = 0x105;
constexpr UINT kWmSysCommand = 0x112;
constexpr UINT kWmMouseMove = 0x200;
constexpr UINT kWmLeftDown = 0x201;  // then up and double click; the right and the middle button follow
constexpr UINT kMessagesPerButton = 3;
constexpr WPARAM kScClose = 0xf060;
constexpr WPARAM kKeyShift = 0x10;
constexpr WPARAM kKeyControl = 0x11;
constexpr WPARAM kKeyAlt = 0x12;
constexpr DWORD kStyleVisible = 0x10000000;  // raw-ok: WS_VISIBLE
constexpr UINT kStyleDoubleClicks = 8;       // CS_DBLCLKS
constexpr int kWindowProcedure = -4;         // GWLP_WNDPROC
constexpr int kWindowStyle = -16;            // GWL_STYLE
constexpr DWORD kDoubleClickTime = 500;
constexpr LONG kDoubleClickDistance = 2;
constexpr UINT kRemove = 1;                  // PM_REMOVE
constexpr DWORD kPumpEvery = 4;              // ms: how often a waiting window thread looks for events

struct Class {
    UINT style;
    WNDPROC procedure;
    int extraBytes;
};

// A message sent (or work given) to another thread, which answers it when it asks for
// messages or waits for an answer itself.
struct Sent {
    HWND window = nullptr;
    UINT message = 0;
    WPARAM wParam = 0;
    LPARAM lParam = 0;
    std::function<void()> work;
    LRESULT result = 0;
    bool done = false;
};

struct Queue {
    std::deque<MSG> posted;
    std::deque<std::shared_ptr<Sent>> sent;
    bool quit = false;
    int quitCode = 0;
    POINT lastPosition{};  // GetMessagePos
};

struct Window {
    Class kind;
    DWORD thread;
    LONG_PTR style;
    std::vector<std::uint8_t> extra;
};

// All under Lock().
std::map<std::string, Class>& Classes() {
    static auto* const classes = new std::map<std::string, Class>;
    return *classes;
}
std::map<DWORD, Queue>& Queues() {
    static auto* const queues = new std::map<DWORD, Queue>;
    return *queues;
}
std::map<HWND, std::unique_ptr<Window>>& Windows() {
    static auto* const windows = new std::map<HWND, std::unique_ptr<Window>>;
    return *windows;
}

Window* Find(HWND window) {
    const auto it = Windows().find(window);
    if (it == Windows().end()) {
        SetLastError(1400);  // ERROR_INVALID_WINDOW_HANDLE
        return nullptr;
    }
    return it->second.get();
}

// The window on the screen and its thread (0: none yet).
std::atomic<HWND> g_shown{nullptr};
std::atomic<DWORD> g_shownThread{0};
SIZE g_screen{640, 480};  // (under Lock)

std::atomic<LONG> g_mouseX{0};
std::atomic<LONG> g_mouseY{0};
std::atomic<bool> g_dropInput{false};
std::function<void(int, int)> g_moved;  // (set before the window is active)

// The pointer: SetCursor's shape and ShowCursor's count; brought to the platform by the
// window's thread.
struct Cursor {
    bool arrow = true;
    platform::PointerPicture picture;
};
std::atomic<const Cursor*> g_cursor{nullptr};
std::atomic<int> g_cursorCount{0};
std::atomic<bool> g_cursorChanged{false};

MSG MessageAt(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    MSG made{};
    made.hwnd = window;
    made.message = message;
    made.wParam = wParam;
    made.lParam = lParam;
    made.time = GetTickCount();
    made.pt = {g_mouseX, g_mouseY};
    return made;
}

void Post(DWORD thread, const MSG& message) {
    {
        const std::lock_guard lock(Lock());
        std::deque<MSG>& posted = Queues()[thread].posted;
        if (message.message == kWmMouseMove && !posted.empty() && posted.back().message == kWmMouseMove) {
            posted.back() = message;  // (as Windows: only the last position counts)
        } else {
            posted.push_back(message);
        }
    }
    Changed().notify_all();
}

LRESULT Call(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    WNDPROC procedure;
    {
        const std::lock_guard lock(Lock());
        const Window* const found = Find(window);
        if (found == nullptr) {
            return 0;
        }
        procedure = found->kind.procedure;
    }
    return procedure(window, message, wParam, lParam);
}

// Answers what other threads sent to this one.
void AnswerSent() {
    const DWORD self = GetCurrentThreadId();
    for (;;) {
        std::shared_ptr<Sent> sent;
        {
            const std::lock_guard lock(Lock());
            std::deque<std::shared_ptr<Sent>>& waiting = Queues()[self].sent;
            if (waiting.empty()) {
                return;
            }
            sent = waiting.front();
            waiting.pop_front();
        }
        if (sent->work) {
            sent->work();
        } else {
            sent->result = Call(sent->window, sent->message, sent->wParam, sent->lParam);
        }
        {
            const std::lock_guard lock(Lock());
            sent->done = true;
        }
        Changed().notify_all();
    }
}

// False when `milliseconds` pass without an answer.
bool SendTo(DWORD thread, const std::shared_ptr<Sent>& sent, DWORD milliseconds) {
    {
        const std::lock_guard lock(Lock());
        Queues()[thread].sent.push_back(sent);
    }
    Changed().notify_all();
    const DWORD self = GetCurrentThreadId();
    const DWORD start = GetTickCount();
    for (;;) {
        AnswerSent();
        const DWORD passed = GetTickCount() - start;
        if (milliseconds != INFINITE && passed >= milliseconds) {
            const std::lock_guard lock(Lock());
            return sent->done;
        }
        WaitForObjectsOr(0, nullptr, FALSE, milliseconds == INFINITE ? INFINITE : milliseconds - passed,
                         [&] { return sent->done || !Queues()[self].sent.empty(); });
        const std::lock_guard lock(Lock());
        if (sent->done) {
            return true;
        }
    }
}

// ---------------------------------------------------------------------------
// The platform's events
// ---------------------------------------------------------------------------

struct Buttons {
    WPARAM held = 0;  // MK_LBUTTON 1, MK_RBUTTON 2, MK_SHIFT 4, MK_CONTROL 8, MK_MBUTTON 16
    DWORD lastTime = 0;
    std::uint32_t lastButton = 3;
    POINT lastPoint{};
    bool alt = false;
};
Buttons g_buttons;  // (the window thread's)

LPARAM PointParameter(int x, int y) { return static_cast<LPARAM>((y & 0xffff) << 16 | (x & 0xffff)); }

void OnButton(HWND window, const platform::Event& event) {
    static constexpr WPARAM kHeld[] = {1, 2, 16};
    UINT message = kWmLeftDown + event.code * kMessagesPerButton;
    if (event.down) {
        g_buttons.held |= kHeld[event.code];
        const DWORD now = GetTickCount();
        bool doubles;
        {
            const std::lock_guard lock(Lock());
            const Window* const found = Find(window);
            doubles = found != nullptr && (found->kind.style & kStyleDoubleClicks) != 0;
        }
        const LONG dx = event.x - g_buttons.lastPoint.x;
        const LONG dy = event.y - g_buttons.lastPoint.y;
        if (doubles && event.code == g_buttons.lastButton && now - g_buttons.lastTime <= kDoubleClickTime &&
            dx >= -kDoubleClickDistance && dx <= kDoubleClickDistance && dy >= -kDoubleClickDistance &&
            dy <= kDoubleClickDistance) {
            message += 2;
            g_buttons.lastButton = 3;  // (a third click is a first one again)
        } else {
            g_buttons.lastButton = event.code;
        }
        g_buttons.lastTime = now;
        g_buttons.lastPoint = {event.x, event.y};
    } else {
        g_buttons.held &= ~kHeld[event.code];
        message += 1;
    }
    Post(GetCurrentThreadId(), MessageAt(window, message, g_buttons.held, PointParameter(event.x, event.y)));
}

void OnKey(HWND window, const platform::Event& event) {
    if (event.code == kKeyAlt) {
        g_buttons.alt = event.down;
    }
    for (const auto& [key, held] : {std::pair<WPARAM, WPARAM>{kKeyShift, 4}, {kKeyControl, 8}}) {
        if (event.code == key) {
            g_buttons.held = event.down ? g_buttons.held | held : g_buttons.held & ~held;
        }
    }
    const bool system = (g_buttons.alt || event.code == kKeyAlt) && (g_buttons.held & 8) == 0;
    std::uint32_t bits = 1 | event.scanCode << 16;
    if (system && event.code != kKeyAlt) {
        bits |= 1u << 29;
    }
    if (event.repeated || !event.down) {
        bits |= 1u << 30;
    }
    if (!event.down) {
        bits |= 1u << 31;
    }
    const UINT message = system ? (event.down ? kWmSysKeyDown : kWmSysKeyUp) : (event.down ? kWmKeyDown : kWmKeyUp);
    Post(GetCurrentThreadId(), MessageAt(window, message, event.code, static_cast<LONG>(bits)));
}

void OnEvent(const platform::Event& event) {
    const HWND window = g_shown;
    if (g_dropInput && event.kind != platform::EventKind::Active && event.kind != platform::EventKind::Close) {
        return;
    }
    switch (event.kind) {
        case platform::EventKind::MouseMove:
        case platform::EventKind::MouseButton:
            g_mouseX = event.x;
            g_mouseY = event.y;
            if (event.kind == platform::EventKind::MouseButton) {
                OnButton(window, event);
            } else {
                Post(GetCurrentThreadId(),
                     MessageAt(window, kWmMouseMove, g_buttons.held, PointParameter(event.x, event.y)));
            }
            break;
        case platform::EventKind::MouseDelta:
            if (g_moved) {
                g_moved(event.x, event.y);
            }
            break;
        case platform::EventKind::Key: OnKey(window, event); break;
        case platform::EventKind::Character: {
            const wchar_t wide = static_cast<wchar_t>(event.code);
            char narrow = 0;
            if (s3re::WideToBytes(1252, false, &wide, 1, &narrow, 1, nullptr) == 1) {
                Post(GetCurrentThreadId(), MessageAt(window, kWmChar, static_cast<unsigned char>(narrow), 1));
            }
            break;
        }
        case platform::EventKind::Active: {
            g_buttons = {};
            Call(window, kWmActivateApp, event.down ? TRUE : FALSE, 0);
            break;
        }
        case platform::EventKind::Close:
            Post(GetCurrentThreadId(), MessageAt(window, kWmSysCommand, kScClose, 0));
            break;
    }
}

// The window thread's look at the platform; nothing on the others.
void Pump() {
    if (g_shownThread != GetCurrentThreadId()) {
        return;
    }
    if (g_cursorChanged.exchange(false)) {
        const Cursor* const cursor = g_cursor;
        platform::SetPointer(cursor != nullptr && g_cursorCount >= 0,
                             cursor == nullptr || cursor->arrow ? nullptr : &cursor->picture);
    }
    platform::Event event;
    while (g_shown != nullptr && platform::Poll(&event)) {
        OnEvent(event);
    }
}

// Takes (or looks at) the next message of this thread; false when there is none.
bool Next(MSG* message, HWND window, UINT first, UINT last, bool remove) {
    Pump();
    AnswerSent();
    const std::lock_guard lock(Lock());
    Queue& queue = Queues()[GetCurrentThreadId()];
    const auto found = std::find_if(queue.posted.begin(), queue.posted.end(), [&](const MSG& posted) {
        return (window == nullptr || posted.hwnd == window) &&
               ((first == 0 && last == 0) || (posted.message >= first && posted.message <= last));
    });
    if (found != queue.posted.end()) {
        *message = *found;
        queue.lastPosition = found->pt;
        if (remove) {
            queue.posted.erase(found);
        }
        return true;
    }
    if (queue.quit) {
        *message = MessageAt(nullptr, kWmQuit, static_cast<WPARAM>(queue.quitCode), 0);
        if (remove) {
            queue.quit = false;
        }
        return true;
    }
    return false;
}

bool HasInput() {  // (under Lock)
    const Queue& queue = Queues()[GetCurrentThreadId()];
    return !queue.posted.empty() || !queue.sent.empty() || queue.quit;
}

// Waits for objects or a message, and looks at the platform meanwhile.
DWORD WaitWithMessages(DWORD count, const HANDLE* handles, BOOL all, DWORD milliseconds) {
    const bool pumps = g_shownThread == GetCurrentThreadId();
    const DWORD start = GetTickCount();
    for (;;) {
        Pump();
        const DWORD passed = GetTickCount() - start;
        DWORD left = milliseconds == INFINITE ? INFINITE : milliseconds > passed ? milliseconds - passed : 0;
        const bool last = !pumps || left <= kPumpEvery;
        if (!last) {
            left = kPumpEvery;
        }
        const DWORD result = WaitForObjectsOr(count, handles, all, left, HasInput);
        if (result != WAIT_TIMEOUT || last) {
            return result;
        }
    }
}

// ---------------------------------------------------------------------------
// The resources of S3.EXE
// ---------------------------------------------------------------------------

template <typename T>
T At(const std::uint8_t* bytes, std::size_t offset) {
    T value;
    std::memcpy(&value, bytes + offset, sizeof(T));
    return value;
}

// A cursor: the size and the hot spot, then a bitmap of two colours (or 16, 256) twice as
// high as the cursor, its lower half the mask, both from the bottom up.
bool ReadCursor(const std::uint8_t* data, platform::PointerPicture* picture) {
    picture->hotX = At<std::uint16_t>(data, 0);
    picture->hotY = At<std::uint16_t>(data, 2);
    const std::uint8_t* const header = data + 4;
    const int width = At<std::int32_t>(header, 4);
    const int height = At<std::int32_t>(header, 8) / 2;
    const int bits = At<std::uint16_t>(header, 14);
    if (At<std::uint32_t>(header, 0) != 40 || (bits != 1 && bits != 4 && bits != 8) || width <= 0 || height <= 0) {
        return false;
    }
    std::uint32_t colours = At<std::uint32_t>(header, 32);
    if (colours == 0) {
        colours = 1u << bits;
    }
    const std::uint8_t* const palette = header + 40;
    const std::uint8_t* const shape = palette + colours * 4;
    const std::size_t shapePitch = static_cast<std::size_t>((width * bits + 31) / 32 * 4);
    const std::uint8_t* const mask = shape + shapePitch * static_cast<std::size_t>(height);
    const std::size_t maskPitch = static_cast<std::size_t>((width + 31) / 32 * 4);
    picture->width = width;
    picture->height = height;
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            const std::uint8_t byte = shape[static_cast<std::size_t>(y) * shapePitch + static_cast<std::size_t>(x * bits / 8)];
            const int index = byte >> (8 - bits - x * bits % 8) & ((1 << bits) - 1);
            const bool clear =
                (mask[static_cast<std::size_t>(y) * maskPitch + static_cast<std::size_t>(x / 8)] >> (7 - x % 8) & 1) != 0;
            const std::uint32_t colour = At<std::uint32_t>(palette, static_cast<std::size_t>(index) * 4) & 0xffffff;
            // (Mask and colour both set: "invert what is there"; shown black.)
            picture->pixels.push_back(!clear ? 0xff000000 | colour : colour != 0 ? 0xff000000 : 0);
        }
    }
    return true;
}

}  // namespace

const std::uint8_t* ResourceOf(unsigned type, unsigned name, std::size_t* bytes) {
    const auto* const image = reinterpret_cast<const std::uint8_t*>(host::ImageBase());
    const std::size_t header = At<std::uint32_t>(image, 0x3c);
    constexpr std::size_t kResourceDirectory = 24 + 96 + 2 * 8;  // after the signature and the file header
    const std::uint8_t* const root = image + At<std::uint32_t>(image, header + kResourceDirectory);
    // Three levels: the type, the name, the language (the first one).
    std::size_t directory = 0;
    for (int level = 0; level < 3; ++level) {
        const unsigned named = At<std::uint16_t>(root, directory + 12);
        const unsigned numbered = At<std::uint16_t>(root, directory + 14);
        const unsigned wanted = level == 0 ? type : name;
        std::uint32_t next = 0;
        for (unsigned k = level == 2 ? 0 : named; k < named + numbered; ++k) {
            const std::size_t entry = directory + 16 + k * 8;
            if (level == 2 || At<std::uint32_t>(root, entry) == wanted) {
                next = At<std::uint32_t>(root, entry + 4);
                break;
            }
        }
        if (next == 0) {
            return nullptr;
        }
        directory = next & 0x7fffffff;
    }
    *bytes = At<std::uint32_t>(root, directory + 4);
    return image + At<std::uint32_t>(root, directory);
}

void OnWindowThread(const std::function<void()>& work) {
    const DWORD thread = g_shownThread;
    if (thread == 0 || thread == GetCurrentThreadId()) {
        work();
        return;
    }
    const auto sent = std::make_shared<Sent>();
    sent->work = work;
    SendTo(thread, sent, INFINITE);
}

SIZE GameScreen() {
    const std::lock_guard lock(Lock());
    return g_screen;
}

void SetGameScreen(int width, int height) {
    {
        const std::lock_guard lock(Lock());
        g_screen = {width, height};
    }
    if (g_shown == nullptr) {
        return;
    }
    const char* const windowed = std::getenv("S3RE_WINDOWED");
    OnWindowThread([&] { platform::SetSize({width, height}, windowed == nullptr || *windowed != '1'); });
    // (Not waited for: the window's thread may be waiting for this one.)
    const auto sent = std::make_shared<Sent>();
    sent->window = g_shown;
    sent->message = kWmDisplayChange;
    sent->wParam = 32;
    sent->lParam = PointParameter(width, height);
    {
        const std::lock_guard lock(Lock());
        Queues()[g_shownThread].sent.push_back(sent);
    }
    Changed().notify_all();
}

bool GiveToWindow(UINT message, WPARAM wParam, LPARAM lParam, POINT at) {
    if (g_shown == nullptr) {
        return false;
    }
    OnWindowThread([&] {
        POINT before;
        {
            const std::lock_guard lock(Lock());
            before = std::exchange(Queues()[GetCurrentThreadId()].lastPosition, at);
        }
        Call(g_shown, message, wParam, lParam);
        const std::lock_guard lock(Lock());
        Queues()[GetCurrentThreadId()].lastPosition = before;
    });
    return true;
}

void DropRealInput() { g_dropInput = true; }

void SetMouseMovement(std::function<void(int x, int y)> moved) { g_moved = std::move(moved); }

}  // namespace s3re::portable

using namespace s3re::portable;

// ---------------------------------------------------------------------------
// Windows
// ---------------------------------------------------------------------------

ATOM RegisterClassA(const WNDCLASSA* windowClass) {
    const std::lock_guard lock(Lock());
    Classes()[windowClass->lpszClassName] = {windowClass->style, windowClass->lpfnWndProc, windowClass->cbWndExtra};
    return static_cast<ATOM>(0xc000 + Classes().size());
}

ATOM RegisterClassExA(const WNDCLASSEXA* windowClass) {
    const std::lock_guard lock(Lock());
    Classes()[windowClass->lpszClassName] = {windowClass->style, windowClass->lpfnWndProc, windowClass->cbWndExtra};
    return static_cast<ATOM>(0xc000 + Classes().size());
}

HWND CreateWindowExA(DWORD exStyle, LPCSTR className, LPCSTR title, DWORD style, int x, int y, int width, int height,
                     HWND parent, HMENU menu, HINSTANCE instance, void* parameter) {
    HWND window;
    {
        const std::lock_guard lock(Lock());
        const auto kind = Classes().find(className);
        if (kind == Classes().end()) {
            SetLastError(1407);  // ERROR_CANNOT_FIND_WND_CLASS
            return nullptr;
        }
        auto made = std::make_unique<Window>(
            Window{kind->second, GetCurrentThreadId(), static_cast<LONG_PTR>(style),
                   std::vector<std::uint8_t>(static_cast<std::size_t>(kind->second.extraBytes))});
        window = reinterpret_cast<HWND>(made.get());
        Windows()[window] = std::move(made);
    }
    CREATESTRUCTA create{};
    create.lpCreateParams = parameter;
    create.hInstance = instance;
    create.hMenu = menu;
    create.hwndParent = parent;
    create.cx = width;
    create.cy = height;
    create.x = x;
    create.y = y;
    create.style = static_cast<LONG>(style);
    create.lpszName = title;
    create.lpszClass = className;
    create.dwExStyle = exStyle;
    const LPARAM description = reinterpret_cast<LPARAM>(&create);
    if (Call(window, kWmNcCreate, 0, description) == FALSE || Call(window, WM_CREATE, 0, description) == -1) {
        DestroyWindow(window);
        return nullptr;
    }
    if ((style & kStyleVisible) != 0 && g_shown == nullptr) {
        if (!s3re::platform::Open(Utf8Of(title))) {
            S3RE_LOG("window: the system has none for us");
            DestroyWindow(window);
            return nullptr;
        }
        g_shown = window;
        g_shownThread = GetCurrentThreadId();
        g_cursorChanged = true;
        const SIZE size = GameScreen();
        S3RE_LOG("window: %s, %dx%d", title, static_cast<int>(size.cx), static_cast<int>(size.cy));
        Pump();  // (it becomes the active one)
    }
    return window;
}

BOOL DestroyWindow(HWND window) {
    {
        const std::lock_guard lock(Lock());
        if (Find(window) == nullptr) {
            return FALSE;
        }
    }
    Call(window, WM_DESTROY, 0, 0);
    Call(window, kWmNcDestroy, 0, 0);
    if (g_shown == window) {
        g_shown = nullptr;
        g_shownThread = 0;
        s3re::platform::Close();
    }
    const std::lock_guard lock(Lock());
    Windows().erase(window);
    return TRUE;
}

LRESULT DefWindowProcA(HWND window, UINT message, WPARAM wParam, LPARAM) {
    switch (message) {
        case kWmNcCreate: return TRUE;
        case WM_CLOSE: DestroyWindow(window); return 0;
        case kWmSysCommand:
            if ((wParam & 0xfff0) == kScClose) {
                SendMessageA(window, WM_CLOSE, 0, 0);
            }
            return 0;
        default: return 0;
    }
}

LONG_PTR GetWindowLongPtrA(HWND window, int index) {
    const std::lock_guard lock(Lock());
    const Window* const found = Find(window);
    if (found == nullptr) {
        return 0;
    }
    if (index == kWindowProcedure) {
        return reinterpret_cast<LONG_PTR>(found->kind.procedure);
    }
    if (index == kWindowStyle) {
        return found->style;
    }
    LONG_PTR value = 0;
    if (index >= 0 && static_cast<std::size_t>(index) + sizeof(value) <= found->extra.size()) {
        std::memcpy(&value, found->extra.data() + index, sizeof(value));
    }
    return value;
}

LONG_PTR SetWindowLongPtrA(HWND window, int index, LONG_PTR value) {
    const LONG_PTR before = GetWindowLongPtrA(window, index);
    const std::lock_guard lock(Lock());
    Window* const found = Find(window);
    if (found == nullptr) {
        return 0;
    }
    if (index == kWindowProcedure) {
        found->kind.procedure = reinterpret_cast<WNDPROC>(value);
    } else if (index == kWindowStyle) {
        found->style = value;
    } else if (index >= 0 && static_cast<std::size_t>(index) + sizeof(value) <= found->extra.size()) {
        std::memcpy(found->extra.data() + index, &value, sizeof(value));
    }
    return before;
}

BOOL GetClientRect(HWND, RECT* rect) {
    const SIZE size = GameScreen();
    *rect = {0, 0, size.cx, size.cy};
    return TRUE;
}

BOOL ClientToScreen(HWND, POINT*) { return TRUE; }  // (the same)
BOOL MoveWindow(HWND, int, int, int, int, BOOL) { return TRUE; }
BOOL ShowWindow(HWND, int) { return TRUE; }
HWND GetActiveWindow() { return s3re::platform::IsActive() ? g_shown.load() : nullptr; }
HWND GetLastActivePopup(HWND window) { return window; }

// The platform keeps the picture: there is nothing to paint.
HDC BeginPaint(HWND window, PAINTSTRUCT* paint) {
    *paint = {};
    paint->hdc = GetDC(window);
    return paint->hdc;
}
BOOL EndPaint(HWND window, const PAINTSTRUCT* paint) { return ReleaseDC(window, paint->hdc); }

int GetSystemMetrics(int index) {
    const SIZE size = GameScreen();
    return index == SM_CXSCREEN ? size.cx : index == SM_CYSCREEN ? size.cy : 0;
}

int MessageBoxA(HWND, LPCSTR text, LPCSTR caption, UINT type) {
    constexpr UINT kKinds = 0xf;
    constexpr UINT kYesNo = 4;
    constexpr int kOk = 1, kCancel = 2, kYes = 6, kNo = 7;
    const UINT kind = type & kKinds;
    bool yes = false;
    S3RE_LOG("message box: %s: %s", caption != nullptr ? caption : "", text);
    OnWindowThread([&] {
        yes = s3re::platform::Message(Utf8Of(caption != nullptr ? caption : "Error"), Utf8Of(text), kind != MB_OK);
    });
    if (kind == kYesNo) {
        return yes ? kYes : kNo;
    }
    return yes || kind == MB_OK ? kOk : kCancel;
}

// ---------------------------------------------------------------------------
// Messages
// ---------------------------------------------------------------------------

BOOL GetMessageA(MSG* message, HWND window, UINT first, UINT last) {
    while (!Next(message, window, first, last, true)) {
        WaitWithMessages(0, nullptr, FALSE, INFINITE);
    }
    return message->message != kWmQuit;
}

BOOL PeekMessageA(MSG* message, HWND window, UINT first, UINT last, UINT remove) {
    return Next(message, window, first, last, (remove & kRemove) != 0);
}

BOOL TranslateMessage(const MSG*) { return TRUE; }  // (the platform tells the characters itself)

LRESULT DispatchMessageA(const MSG* message) {
    return message->hwnd == nullptr ? 0 : Call(message->hwnd, message->message, message->wParam, message->lParam);
}

BOOL EnumWindows(WNDENUMPROC each, LPARAM parameter) {
    std::vector<HWND> windows;
    {
        const std::lock_guard lock(Lock());
        for (const auto& [handle, window] : Windows()) {
            windows.push_back(handle);
        }
    }
    return std::all_of(windows.begin(), windows.end(), [&](HWND window) { return each(window, parameter) != FALSE; });
}

DWORD GetWindowThreadProcessId(HWND window, DWORD* process) {
    const std::lock_guard lock(Lock());
    const auto found = Windows().find(window);
    if (found == Windows().end()) {
        return 0;
    }
    if (process != nullptr) {
        *process = GetCurrentProcessId();
    }
    return found->second->thread;
}

BOOL PostMessageA(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    DWORD thread = GetCurrentThreadId();
    if (window != nullptr) {
        const std::lock_guard lock(Lock());
        const Window* const found = Find(window);
        if (found == nullptr) {
            return FALSE;
        }
        thread = found->thread;
    }
    Post(thread, MessageAt(window, message, wParam, lParam));
    return TRUE;
}

BOOL PostThreadMessageA(DWORD thread, UINT message, WPARAM wParam, LPARAM lParam) {
    Post(thread, MessageAt(nullptr, message, wParam, lParam));
    return TRUE;
}

void PostQuitMessage(int code) {
    {
        const std::lock_guard lock(Lock());
        Queue& queue = Queues()[GetCurrentThreadId()];
        queue.quit = true;
        queue.quitCode = code;
    }
    Changed().notify_all();
}

LRESULT SendMessageA(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    DWORD_PTR result = 0;
    SendMessageTimeoutA(window, message, wParam, lParam, 0, INFINITE, &result);
    return static_cast<LRESULT>(result);
}

LRESULT SendMessageTimeoutA(HWND window, UINT message, WPARAM wParam, LPARAM lParam, UINT, UINT milliseconds,
                            DWORD_PTR* result) {
    DWORD thread;
    {
        const std::lock_guard lock(Lock());
        const Window* const found = Find(window);
        if (found == nullptr) {
            return 0;
        }
        thread = found->thread;
    }
    LRESULT answer;
    if (thread == GetCurrentThreadId()) {
        answer = Call(window, message, wParam, lParam);
    } else {
        const auto sent = std::make_shared<Sent>();
        sent->window = window;
        sent->message = message;
        sent->wParam = wParam;
        sent->lParam = lParam;
        if (!SendTo(thread, sent, milliseconds)) {
            SetLastError(1460);  // ERROR_TIMEOUT
            return 0;
        }
        answer = sent->result;
    }
    if (result != nullptr) {
        *result = static_cast<DWORD_PTR>(answer);
    }
    return TRUE;
}

DWORD MsgWaitForMultipleObjects(DWORD count, const HANDLE* handles, BOOL all, DWORD milliseconds, DWORD wakeMask) {
    return wakeMask == 0 ? WaitForMultipleObjects(count, handles, all, milliseconds)
                         : WaitWithMessages(count, handles, all, milliseconds);
}

DWORD GetMessagePos() {
    const std::lock_guard lock(Lock());
    const POINT point = Queues()[GetCurrentThreadId()].lastPosition;
    return static_cast<DWORD>(point.y & 0xffff) << 16 | static_cast<DWORD>(point.x & 0xffff);
}

// ---------------------------------------------------------------------------
// The mouse pointer
// ---------------------------------------------------------------------------

BOOL GetCursorPos(POINT* point) {
    *point = {g_mouseX, g_mouseY};
    return TRUE;
}

BOOL ClipCursor(const RECT* rect) {
    OnWindowThread([&] { s3re::platform::HoldPointer(rect != nullptr); });
    return TRUE;
}

HCURSOR SetCursor(HCURSOR cursor) {
    const Cursor* const before = g_cursor.exchange(reinterpret_cast<const Cursor*>(cursor));
    g_cursorChanged = true;
    return reinterpret_cast<HCURSOR>(const_cast<Cursor*>(before));
}

int ShowCursor(BOOL show) {
    g_cursorChanged = true;
    return g_cursorCount += show != FALSE ? 1 : -1;
}

HCURSOR LoadCursorA(HINSTANCE instance, LPCSTR name) {
    static Cursor arrow;
    static auto* const loaded = new std::map<unsigned, std::unique_ptr<Cursor>>;  // (under Lock)
    if (instance == nullptr) {
        return reinterpret_cast<HCURSOR>(&arrow);
    }
    const auto id = static_cast<unsigned>(reinterpret_cast<ULONG_PTR>(name));
    const std::lock_guard lock(Lock());
    std::unique_ptr<Cursor>& cursor = (*loaded)[id];
    if (cursor == nullptr) {
        constexpr unsigned kCursor = 1;        // RT_CURSOR
        constexpr unsigned kCursorGroup = 12;  // RT_GROUP_CURSOR
        std::size_t bytes = 0;
        const std::uint8_t* const group = ResourceOf(kCursorGroup, id, &bytes);
        const std::uint8_t* const data =
            group == nullptr ? nullptr : ResourceOf(kCursor, At<std::uint16_t>(group, 6 + 12), &bytes);
        auto made = std::make_unique<Cursor>();
        made->arrow = false;
        if (data == nullptr || !ReadCursor(data, &made->picture)) {
            S3RE_LOG("window: no cursor %u", id);
            SetLastError(1814);  // ERROR_RESOURCE_NAME_NOT_FOUND
            return nullptr;
        }
        cursor = std::move(made);
    }
    return reinterpret_cast<HCURSOR>(cursor.get());
}

HICON LoadIconA(HINSTANCE, LPCSTR) {
    static char icon = 0;  // (the window has the system's)
    return reinterpret_cast<HICON>(&icon);
}
