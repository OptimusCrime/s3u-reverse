// The console thread's messages, its change between menus and game, and a game's threads (the original's
// Dirk\Console.cpp).

#include "game/framework/directx_game_app.h"
#include "game/framework/win32_errors.h"
#include "game/framework/win32_synchronize.h"
#include "game/net/net_thread_base.h"
#include "game/framework/main_window_layout.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/debug_log.h"
#include "game/framework/console_thread_layout.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "system/handles.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/game_config_registry.h"
#include "game/framework/thread_layout.h"
#include "game/replacements.h"
#include "game/graphics/draw_data_layout.h"
#include "game/graphics/draw_thread_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/menus_layout.h"
#include "game/net/net_bounce_thread_layout.h"
#include "msvc6/virtual_class.h"
#include "game/framework/directx_input_layout.h"
#include "game/ui/lobby_manager_layout.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace s3re::game {

std::unique_ptr<framework::CSemaphore> g_graphicsDataLock;
std::unique_ptr<framework::CEvent> g_mouseTypeChanged;

namespace {
constexpr std::int32_t kInvalidGameStateLine = 0x251;
constexpr std::uint32_t kStateZero = 0;
constexpr std::uint32_t kStateOne = 1;
}  // namespace

// The draw thread of the current state.
s3re::game::framework::CGameDrawThread* CConsoleThread::CurrentDrawThread() const {
    switch (game_state) {
    case kStateZero: return menu_draw_thread;
    case kStateOne: return draw_thread;
    default: {
        using ThrowFn = void (*)(const char* expression, const char* file, std::int32_t line);
        Win32_ThrowAssertmentFailed(texts::kInvalidGameState, texts::kConsoleFile, kInvalidGameStateLine);
        return nullptr;  // (not reached: the assert throws)
    }
    }
}

// The application's main window (made by EnterState).
framework::CWindow* CConsoleThread::CreateMainWindow() { return main_window.get(); }
framework::CGameDrawThread* CConsoleThread::GetDrawThread() { return CurrentDrawThread(); }

namespace {

constexpr std::uint32_t kMessageStartupStep = 0x800;
constexpr std::uint32_t kMessageSetGameState = 0x801;
constexpr std::uint32_t kStepsUntilReady = 4;
constexpr std::uint32_t kStateClosing = 2;
constexpr std::uint32_t kWmClose = 16;
constexpr std::uint32_t kValueFromStateOneWithFlag = 14;
constexpr std::uint32_t kValueFromStateOne = 15;

}  // namespace

// Counts the startup steps the other threads report for game number `value`; after four the main window shows the game.
std::uint32_t CConsoleThread::CountStartupStep(std::uint32_t value) {
    if (game_state != kStateOne || value != game_number) {
        return 1;
    }
    ++startup_steps;
    if (startup_steps != kStepsUntilReady) {
        return 1;
    }
    game_running = 1;
    return main_window->SetActiveMode(1, 1);
}

// Switches between the menus (0) and a game (1); 2 closes the window.
std::uint32_t CConsoleThread::SetGameState(std::uint32_t state, std::uint32_t flag) {
    if (state == kStateClosing) {
        return main_window->QueueMessage(kWmClose, 0, 0);
    }
    if (game_state == kStateOne) {
        menu_start_state = (flag & 0xff) != 0 ? kValueFromStateOneWithFlag : kValueFromStateOne;
    }
    main_window->SetActiveMode(state, 0);
    Shutdown();
    game_state = state;
    return Initialize();
}

// The messages of the other threads: startup steps and state changes; the rest goes to the application base class.
std::uint32_t CConsoleThread::OnThreadMessage(std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) {
    if (message == kMessageStartupStep) {
        return CountStartupStep(static_cast<std::uint32_t>(wParam));  // x64-ok: a number, no address
    }
    if (message == kMessageSetGameState) {
        // x64-ok: a number, no address
        const std::uint32_t flag = (static_cast<std::uint32_t>(lParam) & 0xffffff00u) | (lParam != 0 ? 1u : 0u);
        return SetGameState(static_cast<std::uint32_t>(wParam), flag);  // x64-ok: a number, no address
    }
    return framework::CWindowedApp::OnThreadMessage(message, wParam, lParam);
}

// Tears down what a running game needed (threads, graphics lock, game objects) and resets the game setup of a
// single-player game.
void CConsoleThread::LeaveGame() {
    game_running = 0;
    main_window->SetActiveMode(game_state, 0);
    framework::CGameAppDraw::Shutdown();
    g_graphicsDataLock.reset();
    to_net_queue.reset();
    from_net_queue.reset();
    draw_slot.Exchange(nullptr);
    framework::CWin32Waitable* const drawRequest = &draw_request_event;
    framework::CWin32Waitable* const draw = &draw_data_event;
    drawRequest->Close();
    draw->Close();
    if (g_gameSettings->IsMultiplayer()) {
        net_session->CloseSession();
    } else {
        g_gameSettings->Reset();
    }
}

// Tears down the menus.
void CConsoleThread::LeaveMenus() {
    framework::CGameAppDraw::Shutdown();
    menu_shared.reset();
}

namespace {

void ThrowOutOfMemory(const GameText& name, std::int32_t line) {
    using ThrowFn = void (*)(const char* name, const char* file, std::int32_t line);
    Win32_ThrowOutOfMemory(name.c_str(), texts::kConsoleFile.c_str(), line);
}

}  // namespace

// Builds the menus: their shared data, the draw thread and the net thread.
void CConsoleThread::EnterMenus() {
    menu_shared = std::make_unique<MenuSharedData>(lobby.get(), lobby_manager.get());
    menu_draw_thread =
        new menus::CDrawThread(console_queue.get(), direct_draw.get(), menu_shared.get(), menu_start_state);
    menu_net_thread = new menus::CNetThread(net_session.get(), menu_shared.get());
    menu_net_thread->Start();
    AddThread(menu_net_thread);
    framework::CGameAppDraw::Initialize();
    main_window->SetActiveMode(game_state, 1);
}

namespace {

constexpr std::uint32_t kQueueSize = 0x1000;
constexpr std::int32_t kDrawThreadLine = 0x214;

void StartAndAdd(CConsoleThread* self, framework::CGameThread* thread) {
    thread->Start();
    self->AddThread(thread);
}

}  // namespace

// Builds the threads of a game: the network queues, the events, the graphics lock, the network (or single-player echo)
// thread, the draw thread and the logic thread.
void CConsoleThread::EnterGame() {
    startup_steps = 1;
    ++game_number;
    to_net_queue = std::make_unique<MessageQueue>(kQueueSize);
    from_net_queue = std::make_unique<MessageQueue>(kQueueSize);
    draw_request_event.Create(nullptr, 0, 1, nullptr);
    draw_data_event.Create(nullptr, 0, 0, nullptr);
    const std::uint32_t localPlayer = g_gameSettings.get().LocalPlayerId() & 0xff;
    g_graphicsDataLock = std::make_unique<framework::CSemaphore>();
    g_graphicsDataLock.get()->Create(nullptr, 0, 1, nullptr);
    const bool multiplayer = g_gameSettings.get().IsMultiplayer();
    net::NetThreadBase* netThread = nullptr;
    if (multiplayer) {
        netThread = new net::NetThread;
    } else {
        netThread = new net::BounceThread;
    }
    net_thread = netThread;
    netThread->SetConnections(net_session.get(), to_net_queue.get(), from_net_queue.get(), game_number);
    StartAndAdd(this, net_thread);
    draw_thread = new gfx::CDrawThread;
    if (draw_thread == nullptr) {
        ThrowOutOfMemory(texts::kLpDrawThread, kDrawThreadLine);
    }
    const bool lobby = this->lobby != nullptr && this->lobby->IsLoggedIn();
    draw_thread->Setup(&draw_slot, &draw_data_event, &draw_request_event, direct_draw.get(), g_drawSetupByte.get(),
                       game_number, static_cast<std::uint32_t>(lobby ? 1 : 0));
    framework::CGameAppDraw::Initialize();
    logic_thread = new CLogicThread;
    const std::uint32_t localPlayerSlot = static_cast<std::uint8_t>(localPlayer);
    logic_thread->Setup(console_queue.get(), to_net_queue.get(), from_net_queue.get(), localPlayerSlot, &draw_slot,
                        &draw_data_event, &draw_request_event, game_number, this->lobby.get(), lobby_manager.get());
    StartAndAdd(this, logic_thread);
    DebugLog(texts::kConsoleInitDone);
}

S3RE_METHOD(0x00405630, CConsoleThread::EnterGame);

// The console thread's exit: stops the application, saves the configuration and frees the mouse event.
void CConsoleThread::OnExit() {
    exiting = 1;
    framework::CGameApp::OnExit();
    g_config.get().WriteSettings();
    g_mouseTypeChanged.reset();
    RunPatches();
}

// Passes an exception nobody caught in a windowed application's thread on to the application's handler.
void framework::CWindowedApp::HandleUnhandledException(std::uint32_t kind, void* exception) {
    framework::CApplication::HandleUnhandledException(kind, exception);
}

CConsoleThread::~CConsoleThread() noexcept(false) = default;

S3RE_METHOD(0x00404b10, CConsoleThread::OnExit);
S3RE_METHOD(0x0040a7f0, framework::CWindowedApp::HandleUnhandledException);
S3RE_METHOD(0x00405450, CConsoleThread::EnterMenus);

S3RE_METHOD(0x00405d90, CConsoleThread::CountStartupStep);
S3RE_METHOD(0x00405de0, CConsoleThread::SetGameState);
S3RE_METHOD(0x00405c20, CConsoleThread::OnThreadMessage);
S3RE_METHOD(0x00405990, CConsoleThread::LeaveGame);
S3RE_METHOD(0x00405600, CConsoleThread::LeaveMenus);

S3RE_METHOD(0x00405b00, CConsoleThread::CreateMainWindow);
S3RE_METHOD(0x00405b10, CConsoleThread::CurrentDrawThread);

}  // namespace s3re::game
