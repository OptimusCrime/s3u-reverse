// The console thread leaves its state, and the screen's resolution (the original's Dirk\Console.cpp).

#include "game/graphics/directx_surface.h"
#include "game/framework/main_window_layout.h"
#include "game/framework/directx_input_layout.h"
#include "game/framework/framework_layout.h"
#include "game/framework/console_thread_layout.h"
#include "game/graphics/draw_data_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/net_session_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/texts.h"
#include "game/logic/logic_thread_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "game/replacements.h"
#include "game/framework/directx_draw.h"
#include "game/framework/exceptions.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>
#include <memory>

namespace s3re::game {

namespace {

constexpr std::uint32_t kStateMenus = 0;
constexpr std::uint32_t kStateGame = 1;
constexpr std::int32_t kInvalidGameStateLine = 0x19f;
constexpr std::uint32_t kDdsclNormal = 8;
constexpr std::uint32_t kBitsPerPixel = 16;

// The display modes of SetDisplayMode (mode 0, 1, 2).
struct DisplayMode {
    std::uint32_t width;
    std::uint32_t height;
};
constexpr DisplayMode kDisplayModes[] = {{640, 480}, {800, 600}, {1024, 768}};

void ThrowIfDDFailed(std::int32_t hr, const GameText& where) {
    using Fn = std::uint32_t (*)(std::int32_t hr, const char* where);
    DirectX_ThrowIfDDFailed(hr, where.c_str());
}

void RestoreDisplayMode(framework::CDirectDraw* directDraw) {
    try {
        directDraw->DDRestoreDisplayMode();
    } catch (framework::CDirectDrawException* caught) {
        const std::unique_ptr<framework::CDirectDrawException> owned(caught);
    }
}

template <typename T, std::size_t count, typename Destructor>
void DestroyArray(T (&elements)[count], Destructor destructor) {
    for (std::size_t i = count; i-- > 0;) {
        destructor(&elements[i]);
    }
}

}  // namespace

// Leaves the current state (the menus or a game) before it changes to another; when the program is exiting, also
// destroys what EnterState made.
void CConsoleThread::LeaveState() {
    CConsoleThread* const thread = this;
    switch (game_state) {
    case kStateMenus: thread->LeaveMenus(); break;
    case kStateGame: thread->LeaveGame(); break;
    default: {
        Win32_ThrowAssertmentFailed(texts::kInvalidGameState, texts::kConsoleFile, kInvalidGameStateLine);
        break;
    }
    }
    if (exiting_b1 == 0) {
        return;
    }
    if (mouse != nullptr) {
        mouse->DIUnacquire();
    }
    mouse.reset();
    if (direct_draw != nullptr) {
        thread->ReleaseDirectDraw();
    }
    lobby_manager.reset();
    lobby.reset();
    main_window.reset();
    console_queue.reset();
    net_session.reset();
}

std::uint32_t CConsoleThread::Shutdown() {
    LeaveState();
    return 0;
}

// Gives the screen back to the system (the desktop's display mode and normal cooperation) and destroys the DirectDraw
// object.
void CConsoleThread::ReleaseDirectDraw() {
    WindowHandle window = nullptr;
    if (main_window != nullptr) {
        window = main_window->GetHandle();
    }
    RestoreDisplayMode(direct_draw.get());
    const std::int32_t hr = direct_draw->directDraw->SetCooperativeLevel(window, kDdsclNormal);
    if (hr < 0) {
        ThrowIfDDFailed(hr, texts::kDDSetCooperativeLevel);
    }
    direct_draw.reset();
}

// Switches the screen to the resolution of a screen layout (0: 640x480, 1: 800x600, 2: 1024x768, 16-bit colour).
std::uint32_t CConsoleThread::SetDisplayMode(std::uint32_t mode) {
    if (mode >= sizeof(kDisplayModes) / sizeof(kDisplayModes[0])) {
        return (mode - 2) & 0xffffff00u | 1;
    }
    const std::int32_t hr = direct_draw->directDraw->SetDisplayMode(kDisplayModes[mode].width,
                                                                    kDisplayModes[mode].height, kBitsPerPixel, 0, 0);
    using Fn = std::uint32_t (*)(std::int32_t hr, const char* where);
    const std::uint32_t result = DirectX_ThrowIfDDFailed(hr, texts::kDDSetDisplayMode.c_str());
    return (result & 0xffffff00u) | 1;
}

S3RE_METHOD(0x00405380, CConsoleThread::LeaveState);
S3RE_METHOD(0x00405b40, CConsoleThread::ReleaseDirectDraw);
S3RE_METHOD(0x00405c80, CConsoleThread::SetDisplayMode);

}  // namespace s3re::game
