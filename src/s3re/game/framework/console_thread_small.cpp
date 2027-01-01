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
#include "game/framework/game_new.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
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
#include <string>
#include <vector>

namespace s3re::game {
struct CSiedlerMainWindow;
}  // namespace s3re::game

namespace s3re::game {

std::unique_ptr<framework::CSemaphore> g_graphicsDataLock;
std::unique_ptr<framework::CEvent> g_mouseTypeChanged;

namespace {
constexpr std::int32_t kInvalidGameStateLine = 0x251;
constexpr std::uint32_t kStateZero = 0;
constexpr std::uint32_t kStateOne = 1;
}  // namespace

// The draw thread of the current state.
s3re::game::framework::CGameDrawThread* CConsoleThread::vf07() const {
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
framework::CGameDrawThread* CConsoleThread::GetDrawThread() { return vf07(); }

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
    if (game_state != kStateOne || value != step_key_b8) {
        return 1;
    }
    ++steps_b4;
    if (steps_b4 != kStepsUntilReady) {
        return 1;
    }
    ready_b0 = 1;
    return main_window->SetActiveMode(1, 1);
}

// Switches between the menus (0) and a game (1); 2 closes the window.
std::uint32_t CConsoleThread::SetGameState(std::uint32_t state, std::uint32_t flag) {
    if (state == kStateClosing) {
        return main_window->QueueMessage(kWmClose, 0, 0);
    }
    if (game_state == kStateOne) {
        value_bc = (flag & 0xff) != 0 ? kValueFromStateOneWithFlag : kValueFromStateOne;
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
    ready_b0 = 0;
    main_window->SetActiveMode(game_state, 0);
    framework::CGameAppDraw::Shutdown();
    g_graphicsDataLock.reset();
    object4c.reset();
    object50.reset();
    draw_slot.Exchange(nullptr);
    framework::CWin32Waitable* const drawRequest = &event78;
    framework::CWin32Waitable* const draw = &event64;
    drawRequest->Close();
    draw->Close();
    if ((g_gameSettings->IsMultiplayer() & 0xff) != 0) {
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

constexpr std::uint32_t kMenuSharedBytes = sizeof(MenuSharedData);    // 0x2dc
constexpr std::uint32_t kMenuDrawBytes = sizeof(menus::CDrawThread);  // 0x170
constexpr std::uint32_t kMenuNetBytes = sizeof(menus::CNetThread);    // 0xfc

void ThrowOutOfMemory(const GameText& name, std::int32_t line) {
    using ThrowFn = void (*)(const char* name, const char* file, std::int32_t line);
    Win32_ThrowOutOfMemory(name.c_str(), texts::kConsoleFile.c_str(), line);
}

}  // namespace

// Builds the menus: their shared data, the draw thread and the net thread.
void CConsoleThread::EnterMenus() {
    menu_shared = std::make_unique<MenuSharedData>(lobby.get(), lobby_manager.get());
    menu_draw_thread = new menus::CDrawThread(console_queue.get(), direct_draw.get(), menu_shared.get(), value_bc);
    menu_net = new menus::CNetThread(net_session.get(), menu_shared.get());
    menu_net->Start();
    DirectX_CGameApp_AddThread(this, menu_net);
    framework::CGameAppDraw::Initialize();
    main_window->SetActiveMode(game_state, 1);
}

namespace {

constexpr std::uint32_t kQueueBytes = sizeof(MessageQueue);  // 0x34
constexpr std::uint32_t kQueueSize = 0x1000;
constexpr std::uint32_t kSemaphoreBytes = sizeof(framework::CSemaphore);  // 0x14
constexpr std::uint32_t kNetThreadBytes = sizeof(net::NetThread);         // 0x1278
constexpr std::uint32_t kBounceMessageBytes = 0x4000;                     // the message buffer, from its last member on
constexpr std::uint32_t kBounceThreadBytes = offsetof(net::BounceThread, messages) + kBounceMessageBytes;  // 0x4074
constexpr std::uint32_t kDrawThreadBytes = sizeof(gfx::CDrawThread);                                       // 0x74
constexpr std::uint32_t kLogicThreadBytes = sizeof(CLogicThread);                                          // 0x678
constexpr std::int32_t kDrawThreadLine = 0x214;

void StartAndAdd(CConsoleThread* self, framework::CGameThread* thread) {
    thread->Start();
    DirectX_CGameApp_AddThread(self, thread);
}

}  // namespace

// Builds the threads of a game: the network queues, the events, the graphics lock, the network (or single-player echo)
// thread, the draw thread and the logic thread.
void CConsoleThread::EnterGame() {
    steps_b4 = 1;
    ++step_key_b8;
    object4c = std::make_unique<MessageQueue>(kQueueSize);
    object50 = std::make_unique<MessageQueue>(kQueueSize);
    event78.Create(nullptr, 0, 1, nullptr);
    event64.Create(nullptr, 0, 0, nullptr);
    const std::uint32_t localPlayer = g_gameSettings.get().LocalPlayerId() & 0xff;
    g_graphicsDataLock = std::make_unique<framework::CSemaphore>();
    Win32_CSemaphore_Create(g_graphicsDataLock.get(), nullptr, 0, 1, nullptr);
    const bool multiplayer = (g_gameSettings.get().IsMultiplayer() & 0xff) != 0;
    net::NetThreadBase* netThread = nullptr;
    if (multiplayer) {
        netThread = new net::NetThread;
    } else {
        netThread = new net::BounceThread;
    }
    net_thread = netThread;
    CNetThreadBase_SetConnections(netThread, net_session.get(), object4c.get(), object50.get(), step_key_b8);
    StartAndAdd(this, net_thread);
    draw_thread = new gfx::CDrawThread;
    if (draw_thread == nullptr) {
        ThrowOutOfMemory(texts::kLpDrawThread, kDrawThreadLine);
    }
    const bool lobby = this->lobby != nullptr && (this->lobby->IsLoggedIn() & 0xff) != 0;
    draw_thread->Setup(&draw_slot, &event64, &event78, direct_draw.get(), g_drawSetupByte.get(), step_key_b8,
                       static_cast<std::uint32_t>(lobby ? 1 : 0));
    framework::CGameAppDraw::Initialize();
    logic_90 = new CLogicThread;
    const std::uint32_t localPlayerSlot = static_cast<std::uint8_t>(localPlayer);
    logic_90->Setup(console_queue.get(), object4c.get(), object50.get(), localPlayerSlot, &draw_slot, &event64,
                    &event78, step_key_b8, this->lobby.get(), lobby_manager.get());
    StartAndAdd(this, logic_90);
    DebugLog(texts::kConsoleInitDone);
}

S3RE_METHOD(0x00405630, CConsoleThread::EnterGame);

// The console thread's exit: stops the application, saves the configuration and frees the mouse event.
void CConsoleThread::OnExit() {
    exiting_b1 = 1;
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
S3RE_METHOD(0x00405b10, CConsoleThread::vf07);

}  // namespace s3re::game
