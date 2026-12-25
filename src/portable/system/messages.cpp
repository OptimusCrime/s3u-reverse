// The windows' messages (system/windowing.h): a queue for every thread, and the
// platform's events as messages (window_state.h).

#include "system/windowing.h"

#include "system/objects.h"
#include "system/texts.h"
#include "platform/platform.h"
#include "system/clock.h"
#include "system/languages.h"
#include "system/program.h"
#include "system/threads.h"
#include "window_events.h"
#include "window_state.h"

#include <algorithm>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <utility>

namespace s3re::portable {
namespace windows {
namespace {

constexpr std::uintptr_t kKeyShift = 0x10;
constexpr std::uintptr_t kKeyControl = 0x11;
constexpr std::uintptr_t kKeyAlt = 0x12;
constexpr std::uint32_t kStyleDoubleClicks = 8;  // WindowClass::style
constexpr std::uint32_t kDoubleClickTime = 500;
constexpr std::int32_t kDoubleClickDistance = 2;
constexpr std::uint32_t kTakeFromQueue = 1;     // LookForMessage
constexpr std::uint32_t kPumpEvery = 4;         // ms: how often a waiting window thread looks for events
constexpr std::uint32_t kWaitTimedOut = 0x102;  // WaitForSeveral
constexpr std::uint32_t kTookTooLong = 1460;    // LastSystemError

// A message sent (or work given) to another thread, which answers it when it asks for
// messages or waits for an answer itself.
struct Sent {
    void* window = nullptr;
    std::uint32_t message = 0;
    std::uintptr_t w = 0;
    std::intptr_t l = 0;
    std::function<void()> work;
    std::intptr_t result = 0;
    bool done = false;
};

struct Queue {
    std::deque<QueuedMessage> posted;
    std::deque<std::shared_ptr<Sent>> sent;
    bool quit = false;
    int quitCode = 0;
    PixelPoint lastPosition{};  // PointerPlaceOfMessage
};

// Under Lock().
std::map<std::uint32_t, Queue>& Queues() {
    static auto* const queues = new std::map<std::uint32_t, Queue>;
    return *queues;
}

std::atomic<bool> g_dropInput{false};
std::function<void(int, int)> g_moved;  // (set before the window is active)

QueuedMessage MessageAt(void* window, std::uint32_t message, std::uintptr_t w, std::intptr_t l) {
    return {static_cast<SystemWindow*>(window), message, w, l, MillisecondsSinceStart(), {g_mouseX, g_mouseY}};
}

void Post(std::uint32_t thread, const QueuedMessage& message) {
    {
        const std::lock_guard lock(Lock());
        std::deque<QueuedMessage>& posted = Queues()[thread].posted;
        if (message.message == kMouseMoved && !posted.empty() && posted.back().message == kMouseMoved) {
            posted.back() = message;  // (as Windows: only the last position counts)
        } else {
            posted.push_back(message);
        }
    }
    Changed().notify_all();
}

// Answers what other threads sent to this one.
void AnswerSent() {
    const std::uint32_t self = ThisThreadNumber();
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
            sent->result = Call(sent->window, sent->message, sent->w, sent->l);
        }
        {
            const std::lock_guard lock(Lock());
            sent->done = true;
        }
        Changed().notify_all();
    }
}

// False when `milliseconds` pass without an answer.
bool SendTo(std::uint32_t thread, const std::shared_ptr<Sent>& sent, std::uint32_t milliseconds) {
    {
        const std::lock_guard lock(Lock());
        Queues()[thread].sent.push_back(sent);
    }
    Changed().notify_all();
    const std::uint32_t self = ThisThreadNumber();
    const std::uint32_t start = MillisecondsSinceStart();
    for (;;) {
        AnswerSent();
        const std::uint32_t passed = MillisecondsSinceStart() - start;
        if (milliseconds != kForever && passed >= milliseconds) {
            const std::lock_guard lock(Lock());
            return sent->done;
        }
        WaitForObjectsOr(0, nullptr, 0, milliseconds == kForever ? kForever : milliseconds - passed,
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
    std::uintptr_t held = 0;  // left button 1, right button 2, Shift 4, Control 8, middle button 16
    std::uint32_t lastTime = 0;
    std::uint32_t lastButton = 3;
    PixelPoint lastPoint{};
    bool alt = false;
};
Buttons g_buttons;  // (the window thread's)

void OnButton(void* window, const platform::Event& event) {
    static constexpr std::uintptr_t kHeld[] = {1, 2, 16};
    std::uint32_t message = kLeftPressed + event.code * kMessagesPerButton;
    if (event.down) {
        g_buttons.held |= kHeld[event.code];
        const std::uint32_t now = MillisecondsSinceStart();
        bool doubles;
        {
            const std::lock_guard lock(Lock());
            const Window* const found = Find(window);
            doubles = found != nullptr && (found->kind.style & kStyleDoubleClicks) != 0;
        }
        const std::int32_t dx = event.x - g_buttons.lastPoint.x;
        const std::int32_t dy = event.y - g_buttons.lastPoint.y;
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
    Post(ThisThreadNumber(), MessageAt(window, message, g_buttons.held, PointParameter(event.x, event.y)));
}

void OnKey(void* window, const platform::Event& event) {
    if (event.code == kKeyAlt) {
        g_buttons.alt = event.down;
    }
    for (const auto& [key, held] : {std::pair<std::uintptr_t, std::uintptr_t>{kKeyShift, 4}, {kKeyControl, 8}}) {
        if (event.code == key) {
            g_buttons.held = event.down ? g_buttons.held | held : g_buttons.held & ~held;
        }
    }
    const bool withAlt = (g_buttons.alt || event.code == kKeyAlt) && (g_buttons.held & 8) == 0;
    std::uint32_t bits = 1 | event.scanCode << 16;
    if (withAlt && event.code != kKeyAlt) {
        bits |= 1u << 29;
    }
    if (event.repeated || !event.down) {
        bits |= 1u << 30;
    }
    if (!event.down) {
        bits |= 1u << 31;
    }
    const std::uint32_t message = withAlt ? (event.down ? kKeyPressedWithAlt : kKeyReleasedWithAlt)
                                          : (event.down ? kKeyPressed : kKeyReleased);
    Post(ThisThreadNumber(), MessageAt(window, message, event.code, static_cast<std::int32_t>(bits)));
}

void OnCharacter(void* window, const platform::Event& event) {
    const auto wide = static_cast<char16_t>(event.code);
    char narrow = 0;
    if (WideToBytes(0, false, &wide, 1, &narrow, 1, nullptr) == 1) {  // (0: the program's code page)
        Post(ThisThreadNumber(), MessageAt(window, kCharacterTyped, static_cast<unsigned char>(narrow), 1));
    }
}

void OnEvent(const platform::Event& event) {
    SystemWindow* const window = g_shown;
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
                Post(ThisThreadNumber(),
                     MessageAt(window, kMouseMoved, g_buttons.held, PointParameter(event.x, event.y)));
            }
            break;
        case platform::EventKind::MouseDelta:
            if (g_moved) {
                g_moved(event.x, event.y);
            }
            break;
        case platform::EventKind::Key: OnKey(window, event); break;
        case platform::EventKind::Character: OnCharacter(window, event); break;
        case platform::EventKind::Active:
            g_buttons = {};
            Call(window, kProgramActive, event.down ? 1 : 0, 0);
            break;
        case platform::EventKind::Close:
            Post(ThisThreadNumber(), MessageAt(window, kWindowMenuCommand, kMenuClose, 0));
            break;
    }
}

// ---------------------------------------------------------------------------
// The queues
// ---------------------------------------------------------------------------

// Takes (or looks at) the next message of this thread; false when there is none.
bool Next(QueuedMessage* message, void* window, std::uint32_t first, std::uint32_t last, bool remove) {
    Pump();
    AnswerSent();
    const std::lock_guard lock(Lock());
    Queue& queue = Queues()[ThisThreadNumber()];
    const auto found = std::find_if(queue.posted.begin(), queue.posted.end(), [&](const QueuedMessage& posted) {
        return (window == nullptr || posted.window == window) &&
               ((first == 0 && last == 0) || (posted.message >= first && posted.message <= last));
    });
    if (found != queue.posted.end()) {
        *message = *found;
        queue.lastPosition = found->cursor;
        if (remove) {
            queue.posted.erase(found);
        }
        return true;
    }
    if (queue.quit) {
        *message = MessageAt(nullptr, kQuitLoop, static_cast<std::uintptr_t>(queue.quitCode), 0);
        if (remove) {
            queue.quit = false;
        }
        return true;
    }
    return false;
}

bool HasInput() {  // (under Lock)
    const Queue& queue = Queues()[ThisThreadNumber()];
    return !queue.posted.empty() || !queue.sent.empty() || queue.quit;
}

}  // namespace

std::atomic<std::int32_t> g_mouseX{0};
std::atomic<std::int32_t> g_mouseY{0};

void Pump() {
    if (g_shownThread != ThisThreadNumber()) {
        return;
    }
    ShowPointer();
    platform::Event event;
    while (g_shown != nullptr && platform::Poll(&event)) {
        OnEvent(event);
    }
}

void SendToShownLater(std::uint32_t message, std::uintptr_t w, std::intptr_t l) {
    const auto sent = std::make_shared<Sent>();
    sent->window = g_shown;
    sent->message = message;
    sent->w = w;
    sent->l = l;
    {
        const std::lock_guard lock(Lock());
        Queues()[g_shownThread].sent.push_back(sent);
    }
    Changed().notify_all();
}

}  // namespace windows

using namespace windows;

void OnWindowThread(const std::function<void()>& work) {
    const std::uint32_t thread = g_shownThread;
    if (thread == 0 || thread == ThisThreadNumber()) {
        work();
        return;
    }
    const auto sent = std::make_shared<Sent>();
    sent->work = work;
    SendTo(thread, sent, kForever);
}

std::uint32_t WaitWithMessages(std::uint32_t count, void* const* handles, std::int32_t all,
                               std::uint32_t milliseconds) {
    const bool pumps = g_shownThread == ThisThreadNumber();
    const std::uint32_t start = MillisecondsSinceStart();
    for (;;) {
        Pump();
        const std::uint32_t passed = MillisecondsSinceStart() - start;
        std::uint32_t left = milliseconds == kForever ? kForever : milliseconds > passed ? milliseconds - passed : 0;
        const bool last = !pumps || left <= kPumpEvery;
        if (!last) {
            left = kPumpEvery;
        }
        const std::uint32_t result = WaitForObjectsOr(count, handles, all, left, HasInput);
        if (result != kWaitTimedOut || last) {
            return result;
        }
    }
}

bool GiveToWindow(std::uint32_t message, std::uintptr_t w, std::intptr_t l, PixelPoint at) {
    if (g_shown == nullptr) {
        return false;
    }
    OnWindowThread([&] {
        PixelPoint before;
        {
            const std::lock_guard lock(Lock());
            before = std::exchange(Queues()[ThisThreadNumber()].lastPosition, at);
        }
        Call(g_shown, message, w, l);
        const std::lock_guard lock(Lock());
        Queues()[ThisThreadNumber()].lastPosition = before;
    });
    return true;
}

void DropRealInput() { g_dropInput = true; }

void SetMouseMovement(std::function<void(int x, int y)> moved) { g_moved = std::move(moved); }

}  // namespace s3re::portable

namespace s3re {

using namespace portable;
using namespace portable::windows;

int NextMessage(void* message, void* window, std::uint32_t first, std::uint32_t last) {
    auto* const next = static_cast<QueuedMessage*>(message);
    while (!Next(next, window, first, last, true)) {
        WaitWithMessages(0, nullptr, 0, kForever);
    }
    return next->message != kQuitLoop ? 1 : 0;
}

int LookForMessage(void* msg, void* window, std::uint32_t first, std::uint32_t last, std::uint32_t remove) {
    return Next(static_cast<QueuedMessage*>(msg), window, first, last, (remove & kTakeFromQueue) != 0) ? 1 : 0;
}

std::int32_t MakeCharacters(const void*) { return 1; }  // (the platform tells the characters itself)

std::int32_t DeliverMessage(const void* message) {
    const auto& given = *static_cast<const QueuedMessage*>(message);
    return given.window == nullptr ? 0 : static_cast<std::int32_t>(Call(given.window, given.message, given.w, given.l));
}

int PostToWindow(void* window, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) {
    std::uint32_t thread = ThisThreadNumber();
    if (window != nullptr) {
        const std::lock_guard lock(Lock());
        const Window* const found = Find(window);
        if (found == nullptr) {
            return 0;
        }
        thread = found->thread;
    }
    Post(thread, MessageAt(window, message, wParam, static_cast<std::intptr_t>(lParam)));
    return 1;
}

int PostToThread(std::uint32_t thread, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) {
    Post(thread, MessageAt(nullptr, message, wParam, static_cast<std::intptr_t>(lParam)));
    return 1;
}

void PostQuit(std::int32_t exitCode) {
    {
        const std::lock_guard lock(Lock());
        Queue& queue = Queues()[ThisThreadNumber()];
        queue.quit = true;
        queue.quitCode = exitCode;
    }
    Changed().notify_all();
}

std::int32_t SendToWindow(void* window, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) {
    std::uintptr_t result = 0;
    SendToWindowWithin(window, message, wParam, lParam, 0, kForever, &result);
    return static_cast<std::int32_t>(result);
}

std::uint32_t SendToWindowWithin(void* window, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam,
                                 std::uint32_t, std::uint32_t timeout, std::uintptr_t* result) {
    std::uint32_t thread;
    {
        const std::lock_guard lock(Lock());
        const Window* const found = Find(window);
        if (found == nullptr) {
            return 0;
        }
        thread = found->thread;
    }
    std::intptr_t answer;
    if (thread == ThisThreadNumber()) {
        answer = Call(window, message, wParam, static_cast<std::intptr_t>(lParam));
    } else {
        const auto sent = std::make_shared<Sent>();
        sent->window = window;
        sent->message = message;
        sent->w = wParam;
        sent->l = static_cast<std::intptr_t>(lParam);
        if (!SendTo(thread, sent, timeout)) {
            SetLastSystemError(kTookTooLong);
            return 0;
        }
        answer = sent->result;
    }
    if (result != nullptr) {
        *result = static_cast<std::uintptr_t>(answer);
    }
    return 1;
}

std::uint32_t PointerPlaceOfMessage() {
    const std::lock_guard lock(Lock());
    const PixelPoint point = Queues()[ThisThreadNumber()].lastPosition;
    return static_cast<std::uint32_t>(point.y & 0xffff) << 16 | static_cast<std::uint32_t>(point.x & 0xffff);
}

}  // namespace s3re
