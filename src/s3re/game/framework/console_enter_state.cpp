// The console thread enters its state, the menus or a game, and makes the objects it keeps for the whole run (the
// original's Dirk\Console.cpp).

#include "game/framework/main_window_members.h"
#include "game/graphics/directx_surface.h"
#include "host/game_start.h"
#include "containers/vector.h"
#include "game/framework/directx_input_layout.h"
#include "game/framework/win32_cdaudio_layout.h"
#include "game/framework/framework_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/debug_log.h"
#include "game/framework/console_thread_layout.h"
#include "game/strings.h"
#include "game/framework/game_new.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/windowing.h"
#include "game/call.h"
#include "game/replacements.h"
#include "game/framework/directx_draw.h"
#include "game/framework/exceptions.h"
#include "game/framework/main_window_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/net/net_session_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/net/lobby_client_layout.h"
#include "system/compiler.h"

#include <cstddef>
#include <memory>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::host {}  // namespace s3re::host

namespace s3re::game {

namespace {

constexpr std::uint32_t kConsoleQueueSize = 0x2000;
constexpr std::uint32_t kLineInvalidState = 0x190;
constexpr std::uint32_t kDDSCLFullscreenExclusive = 0x13;  // DDSCL_FULLSCREEN | DDSCL_ALLOWREBOOT | DDSCL_EXCLUSIVE
constexpr std::uint32_t kMouseBufferEvents = 128;          // DIPROP_BUFFERSIZE
constexpr std::uint32_t kStateMenus = 0;
constexpr std::uint32_t kStateGame = 1;
constexpr std::uint32_t kBoxError = 0x10;  // MB_ICONHAND

GameConfig* ConfigAddress() { return &g_config.get(); }
bool AlOf(std::uint32_t eax) { return (eax & 0xff) != 0; }

[[noreturn]] void FailWithoutDirectX() {
    DebugLog(texts::kNoDirectX3);
    AskUser(nullptr, texts::kNeedsDirectX3, texts::kTheSettlers3, kBoxError);
    host::HostExit(-1);
    S3RE_UNREACHABLE();
}

void CheckDevices(CConsoleThread* self) {
    ConfigAddress()->DetectDirectX();
    if (!AlOf(ConfigAddress()->HasDirectDraw()) || !AlOf(ConfigAddress()->HasDirectInput())) {
        FailWithoutDirectX();
    }
    ConfigAddress()->CheckWinsock();
    self->winsock_b3 = static_cast<std::uint8_t>(ConfigAddress()->Byte39());
}

void CreateConsoleQueue(CConsoleThread* self) {
    if (self->console_queue != nullptr) {
        return;
    }
    self->console_queue = std::make_unique<MessageQueue>(kConsoleQueueSize);
}

void CreateWindowWithTitle(CConsoleThread* self) {
    const std::string title = texts::kMainWindowTitle.c_str();
    self->main_window->Create(&title);
}

void CreateMainWindowBody(CConsoleThread* self) {
    if (self->main_window != nullptr) {
        return;
    }
    self->main_window = std::make_unique<CSiedlerMainWindow>(self, self->console_queue.get());
    CreateWindowWithTitle(self);
    void* const cdArgument = self->instance;
    const WindowHandle window = self->main_window->GetHandle();
    g_cdAudio.Init(cdArgument, window);
}

void ThrowIfDDFailed(std::int32_t hr, const GameText& where) {
    using Fn = std::uint32_t (*)(std::int32_t, const char*);
    DirectX_ThrowIfDDFailed(hr, where.c_str());
}

void CreateDirectDraw(CConsoleThread* self) {
    if (self->direct_draw != nullptr) {
        return;
    }
    self->direct_draw = std::make_unique<framework::CDirectDraw>(nullptr);
    self->direct_draw->Connect(nullptr);
    const WindowHandle window = self->main_window->GetHandle();
    const auto directDraw = [self] { return self->direct_draw->directDraw; };
    ThrowIfDDFailed(directDraw()->SetCooperativeLevel(window, kDDSCLFullscreenExclusive),
                    texts::kDDSetCooperativeLevel);
    const std::uint32_t bits = ConfigAddress()->ColorBits();
    const std::uint32_t height = g_config.get().GetDisplayHeight();
    const std::uint32_t width = g_config.get().GetDisplayWidth();
    ThrowIfDDFailed(directDraw()->SetDisplayMode(width, height, bits, 0, 0), texts::kDDSetDisplayMode);
}

void TryAcquire(CConsoleThread* self) {
    try {
        self->mouse->DIAcquire();
    } catch (framework::CDirectInputException* caught) {
        const std::unique_ptr<framework::CDirectInputException> owned(caught);
    }
}

void CreateMouse(CConsoleThread* self) {
    if (self->mouse != nullptr) {
        return;
    }
    framework::DirectInputNumber bufferSize{
        {sizeof(framework::DirectInputNumber), sizeof(framework::DirectInputPropertyHeader), 0,
         framework::kPropertyOfWholeDevice},
        kMouseBufferEvents};
    self->mouse = std::make_unique<framework::CDIMouse>();
    self->mouse->Initialize();
    const WindowHandle window = self->main_window->GetHandle();
    self->mouse->DISetCooperativeLevel(window, framework::kShareDevice | framework::kOnlyInForeground);
    self->mouse->DISetProperty(framework::BufferSizeProperty(), &bufferSize.header);
    TryAcquire(self);
    CSiedlerMainWindow_SetMouse(self->main_window.get(), self->mouse.get());
}

}  // namespace

namespace {

// The lobby and its manager, which know the index servers of the settings.
void CreateLobby(CConsoleThread* self) {
    containers::Vector<std::string> servers(g_config->IndexServers());
    if (self->lobby == nullptr) {
        self->lobby = std::make_unique<lobby::LobbyClient>(servers, &g_applicationGuid.get());
    }
    if (self->lobby_manager == nullptr) {
        self->lobby_manager = std::make_unique<CLobbyManager>(self->lobby.get());
    }
}

void CreateNetSession(CConsoleThread* self) {
    self->net_session = std::make_unique<net::NetSession>();
    self->net_session->Startup();
    g_gameSettings.get().SetValue80(self->net_session.get());
}

}  // namespace

// Enters the current state (menus or game). The first time it makes the objects the thread keeps for the whole run: the
// queue of events, the main window, DirectDraw in full screen, the mouse, the lobby and the network session. Ends the
// game when DirectX is missing.
void CConsoleThread::EnterState() {
    CheckDevices(this);
    CreateConsoleQueue(this);
    CreateMainWindowBody(this);
    CreateDirectDraw(this);
    CreateMouse(this);
    if (winsock_b3 != 0) {
        CreateLobby(this);
    }
    if (net_session == nullptr) {
        CreateNetSession(this);
    }
    switch (game_state) {
    case kStateMenus: EnterMenus(); return;
    case kStateGame: EnterGame(); return;
    default: {
        using Fn = std::uint32_t (*)(const char*, const char*, std::uint32_t);
        Win32_ThrowAssertmentFailed(texts::kInvalidGameState, texts::kConsoleFile, kLineInvalidState);
        return;
    }
    }
}

S3RE_METHOD(0x00404b60, CConsoleThread::EnterState);

std::uint32_t CConsoleThread::Initialize() {
    EnterState();
    return 0;
}

}  // namespace s3re::game
