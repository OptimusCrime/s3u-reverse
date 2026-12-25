// Windows (system/windowing.h): their classes, procedures and values, and the one the
// platform shows (window_state.h). Messages: messages.cpp; the mouse pointer: pointer.cpp.

#include "system/windowing.h"

#include "log.h"
#include "system/objects.h"
#include "system/texts.h"
#include "platform/platform.h"
#include "system/drawing.h"
#include "system/program.h"
#include "system/threads.h"
#include "window_events.h"
#include "window_state.h"

#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace s3re::portable {
namespace windows {
namespace {

constexpr std::uint32_t kStyleVisible = 0x10000000;  // raw-ok: a window's style
constexpr std::int32_t kValueProcedure = -4;         // WindowValue
constexpr std::int32_t kValueStyle = -16;
constexpr std::uint32_t kNoSuchWindow = 1400;  // LastSystemError
constexpr std::uint32_t kNoSuchClass = 1407;

// All under Lock().
std::map<std::string, Class>& Classes() {
    static auto* const classes = new std::map<std::string, Class>;
    return *classes;
}
std::map<void*, std::unique_ptr<Window>>& Windows() {
    static auto* const windows = new std::map<void*, std::unique_ptr<Window>>;
    return *windows;
}
PixelSize g_screen{640, 480};

template <typename Description>
std::uint16_t AddClass(const void* description) {
    const auto& wanted = *static_cast<const Description*>(description);
    const std::lock_guard lock(Lock());
    Classes()[wanted.name] = {wanted.style, reinterpret_cast<WindowProcedure>(wanted.procedure),
                              wanted.window_extra_bytes};
    return static_cast<std::uint16_t>(0xc000 + Classes().size());
}

}  // namespace

std::atomic<SystemWindow*> g_shown{nullptr};
std::atomic<std::uint32_t> g_shownThread{0};

Window* Find(void* window) {
    const auto it = Windows().find(window);
    if (it == Windows().end()) {
        SetLastSystemError(kNoSuchWindow);
        return nullptr;
    }
    return it->second.get();
}

std::intptr_t Call(void* window, std::uint32_t message, std::uintptr_t w, std::intptr_t l) {
    WindowProcedure procedure;
    {
        const std::lock_guard lock(Lock());
        const Window* const found = Find(window);
        if (found == nullptr) {
            return 0;
        }
        procedure = found->kind.procedure;
    }
    return procedure(static_cast<SystemWindow*>(window), message, w, l);
}

}  // namespace windows

using namespace windows;

PixelSize GameScreen() {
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
    constexpr std::uintptr_t kBitsPerPixel = 32;
    SendToShownLater(kScreenChanged, kBitsPerPixel, PointParameter(width, height));
}

void CloseAllWindows() {
    std::vector<void*> all;
    {
        const std::lock_guard lock(Lock());
        for (const auto& [handle, window] : Windows()) {
            all.push_back(handle);
        }
    }
    for (void* const window : all) {
        PostToWindow(window, kCloseWindow, 0, 0);
    }
}

}  // namespace s3re::portable

namespace s3re {

using namespace portable;
using namespace portable::windows;

std::uint16_t AddWindowClass(const void* windowClass) { return AddClass<WindowClass>(windowClass); }
std::uint16_t AddSizedWindowClass(const void* windowClass) { return AddClass<SizedWindowClass>(windowClass); }

void* NewWindow(std::uint32_t exStyle, const char* className, const char* title, std::uint32_t style, std::int32_t x,
                std::int32_t y, std::int32_t width, std::int32_t height, void* parent, void* menu, void* instance,
                void* param) {
    SystemWindow* window;
    {
        const std::lock_guard lock(Lock());
        const auto kind = Classes().find(className);
        if (kind == Classes().end()) {
            SetLastSystemError(kNoSuchClass);
            return nullptr;
        }
        auto made = std::make_unique<Window>(
            Window{kind->second, ThisThreadNumber(), static_cast<std::intptr_t>(style),
                   std::vector<std::uint8_t>(static_cast<std::size_t>(kind->second.extraBytes))});
        window = reinterpret_cast<SystemWindow*>(made.get());
        Windows()[window] = std::move(made);
    }
    const WindowCreation creation{param, instance, menu, parent, height, width, y, x, style, title, className, exStyle};
    const auto description = reinterpret_cast<std::intptr_t>(&creation);
    if (Call(window, kFrameCreated, 0, description) == 0 || Call(window, kWindowCreated, 0, description) == -1) {
        DropWindow(window);
        return nullptr;
    }
    if ((style & kStyleVisible) != 0 && g_shown == nullptr) {
        if (!platform::Open(Utf8Of(title))) {
            S3RE_LOG("window: the system has none for us");
            DropWindow(window);
            return nullptr;
        }
        g_shown = window;
        g_shownThread = ThisThreadNumber();
        PointerChanged();
        const PixelSize size = GameScreen();
        S3RE_LOG("window: %s, %dx%d", title, static_cast<int>(size.width), static_cast<int>(size.height));
        Pump();  // (it becomes the active one)
    }
    return window;
}

int DropWindow(void* handle) {
    {
        const std::lock_guard lock(Lock());
        if (Find(handle) == nullptr) {
            return 0;
        }
    }
    Call(handle, kWindowDestroyed, 0, 0);
    Call(handle, kFrameDestroyed, 0, 0);
    if (g_shown == handle) {
        g_shown = nullptr;
        g_shownThread = 0;
        platform::Close();
    }
    const std::lock_guard lock(Lock());
    Windows().erase(handle);
    return 1;
}

std::uintptr_t AnswerAsUsual(void* window, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t) {
    switch (message) {
        case kFrameCreated: return 1;
        case kCloseWindow: DropWindow(window); return 0;
        case kWindowMenuCommand:
            if ((wParam & 0xfff0) == kMenuClose) {
                SendToWindow(window, kCloseWindow, 0, 0);
            }
            return 0;
        default: return 0;
    }
}

std::intptr_t WindowValue(void* window, std::int32_t index) {
    const std::lock_guard lock(Lock());
    const Window* const found = Find(window);
    if (found == nullptr) {
        return 0;
    }
    if (index == kValueProcedure) {
        return reinterpret_cast<std::intptr_t>(found->kind.procedure);
    }
    if (index == kValueStyle) {
        return found->style;
    }
    std::intptr_t value = 0;
    if (index >= 0 && static_cast<std::size_t>(index) + sizeof(value) <= found->extra.size()) {
        std::memcpy(&value, found->extra.data() + index, sizeof(value));
    }
    return value;
}

std::intptr_t SetWindowValue(void* window, std::int32_t index, std::intptr_t value) {
    const std::intptr_t before = WindowValue(window, index);
    const std::lock_guard lock(Lock());
    Window* const found = Find(window);
    if (found == nullptr) {
        return 0;
    }
    if (index == kValueProcedure) {
        found->kind.procedure = reinterpret_cast<WindowProcedure>(value);
    } else if (index == kValueStyle) {
        found->style = value;
    } else if (index >= 0 && static_cast<std::size_t>(index) + sizeof(value) <= found->extra.size()) {
        std::memcpy(found->extra.data() + index, &value, sizeof(value));
    }
    return before;
}

std::int32_t InsideOfWindow(void*, void* rect) {
    const PixelSize size = GameScreen();
    *static_cast<PixelRect*>(rect) = {0, 0, size.width, size.height};
    return 1;
}

std::int32_t PointOnScreen(void*, void*) { return 1; }  // (the same)
std::int32_t PlaceWindow(void*, std::int32_t, std::int32_t, std::int32_t, std::int32_t, std::int32_t) { return 1; }
int ChangeWindowShow(void*, std::int32_t) { return 1; }

// The platform keeps the picture: there is nothing to paint.
void* StartPainting(void* window, void* paint) {
    auto& painting = *static_cast<WindowPainting*>(paint);
    painting = {};
    painting.device = static_cast<DeviceContext>(ScreenDeviceContext(window));
    return painting.device;
}
std::uint32_t StopPainting(void* window, void* paint) {
    return static_cast<std::uint32_t>(
        ReleaseScreenDeviceContext(window, static_cast<const WindowPainting*>(paint)->device));
}

std::int32_t SystemMeasure(std::int32_t index) {
    const PixelSize size = GameScreen();
    return index == kScreenWidthMetric ? size.width : index == kScreenHeightMetric ? size.height : 0;
}

int AskUser(void*, const char* text, const char* caption, std::uint32_t type) {
    constexpr std::uint32_t kKinds = 0xf;
    constexpr std::uint32_t kBoxYesNo = 4;
    constexpr int kOk = 1, kCancel = 2, kYes = 6, kNo = 7;
    const std::uint32_t kind = type & kKinds;
    bool yes = false;
    S3RE_LOG("message box: %s: %s", caption != nullptr ? caption : "", text);
    OnWindowThread([&] {
        yes = platform::Message(Utf8Of(caption != nullptr ? caption : "Error"), Utf8Of(text), kind != kBoxOk);
    });
    if (kind == kBoxYesNo) {
        return yes ? kYes : kNo;
    }
    return yes || kind == kBoxOk ? kOk : kCancel;
}

}  // namespace s3re
