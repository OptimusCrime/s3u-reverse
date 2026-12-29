// CConsoleThread::EnterState (0x00404b60, Dirk\Console.cpp; vtable slot 4,
// the counterpart of LeaveState slot 5; was CConsoleThread::vf04):
// thiscall, no arguments, EAX = EnterMenus' or EnterGame's. SetGameState
// 0x405de0 calls it after the state change (OnStart too). Makes the objects
// the console thread keeps for its whole life when they are missing, then
// enters the current state:
//
//   g_config.DetectDirectX() (0x411540); without DirectDraw (0x4120d0) or
//   DirectInput (0x4120f0): DebugLog "DirectX 3.0 nicht installiert",
//   MessageBoxA(0, "The Settlers III needs at least DirectX 3.0 to run.",
//   "The Settlers III", MB_ICONHAND), exit(-1);
//   +0xb2 = HasDirectPlay (0x4120e0), 0: DebugLog "DirectPlay 6.0 nicht
//   installiert"; g_config.CheckWinsock() (0x4116c0); +0xb3 = Byte39
//   (0x412100, WinSock works);
//   +0x48 missing: new(0x34) CEventQueue(0x2000) (0x430780) ("lpConsoleQueue", line 0x132);
//   +0x54 missing: new(0xc8) CSiedlerMainWindow(this, +0x48) (0x45aca0)
//     ("lpMainWindow", 0x138); the window's slot 1 (probably Create) with a
//     std::string "S3" (built through two temporaries, 0x4021c0 / 0x401d60,
//     then erased and freed inline); g_cdAudio.Init(+8, the window's HWND
//     (Folded_GetMember4 0x618250)) (0x615520);
//   +0x58 missing: new(0xc) CDirectDraw(0) (0x5bead0) ("lpDirectDraw",
//     0x143); its slot 1 (0); IDirectDraw::SetCooperativeLevel(HWND,
//     DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN | DDSCL_ALLOWREBOOT = 0x13) (COM
//     slot 20) and SetDisplayMode(Dword8C, Dword90, Dword94, 0, 0) (slot
//     21; 0x412350/0x412360/0x412370 on g_config), each failure thrown as
//     a new CDirectDrawException(hr, name, 1) (inlined like
//     DirectX::ThrowIfDDFailed 0x405d10, which we call);
//   +0x5c missing: new(0x24) CDIMouse (0x5ba0d0) ("lpMouse", 0x153);
//     Initialize (0x5ba230); DISetCooperativeLevel(HWND, DISCL_NONEXCLUSIVE |
//     DISCL_FOREGROUND = 6) (0x5ba010); DISetProperty(DIPROP_BUFFERSIZE,
//     {0x14, 0x10, 0, DIPH_DEVICE, 0x80}) (0x5ba0a0); try { DIAcquire
//     (0x5b9f90) } catch (CDirectInputException* e) { e deleted };
//     window->SetMouse(+0x5c) (0x4276a0, folded as
//     CSiedlerMainWindow::SetMouse, folded with CColumn::SetTooltipTextId);
//   with +0xb2 (DirectPlay):
//     with +0xb3: a local WCValOrderedVector<String>(10, 5) (vtables
//       0x655454, 0x655440) = g_config's server list (Object3C 0x412110;
//       the assignment inlined: resize(0) 0x40a580, base_copy 0x40a380,
//       grow and length); +0xa8 missing: new(0xb4) CLobbyClient(a copy of
//       the list by value (0x409c40), &g_applicationGuid) (0x5dc870)
//       ("lpLobby", 0x16f); +0xac missing: new(0xf30) CLobbyManager(+0xa8)
//       (0x4506c0) ("lpLobbyManager", 0x175); the list destroyed inline;
//     +0x9c missing: new(0x9ac) CNetSession (0x46f9c0) ("lpNetSession",
//       0x17c); Startup (0x5bb630); lobby = IsLobbyConnected (0x5bb800);
//       g_gameSettings->SetValue80(+0x9c) (0x435a70);
//   state +0x44: 0 EnterMenus(lobby) (0x405450), 1 EnterGame (0x405630),
//   else ThrowAssertmentFailed("Invalid GameState", Console.cpp, 0x190).
//
// "missing" = the field is 0; a null from operator new skips the
// constructor and leaves 0, which Win32::ThrowOutOfMemory(name, Console.cpp,
// line) (0x610960) reports. A constructor that throws frees its block
// (the original's unwind actions; ours __finally).
//
// Known differences (uninitialized frame bytes): EnterMenus' argument is a
// dword whose low byte is the lobby flag and whose upper bytes the original
// never writes (ours: 0; EnterMenus passes the dword on to the menu draw
// and net threads, which keep it as a flag); the allocator bytes of the
// title string and its temporaries (freed before the function returns;
// ours 0).

#include "game/framework/directx_input_layout.h"
#include "game/framework/win32_cdaudio_layout.h"
#include "game/framework/framework_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/debug_log.h"
#include "game/framework/console_thread_layout.h"
#include "game/framework/exception_strings.h"
#include "game/framework/game_new.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "system/windowing.h"
#include "watcom/vector_base.h"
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
#include "watcom/ptr_vector.h"
#include "msvc6/throw.h"
#include "watcom/error_hook.h"
#include "game/net/lobby_client_layout.h"
#include "msvc6/try_finally.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here.
// Our replacements called here.
namespace s3re::watcom {
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void* /*edx*/,
                                             std::uint32_t n);  // ../watcom/string_vector.cpp
void __fastcall StringVector_BaseCopy(VectorBase* self, void* /*edx*/,
                                      const s3re::watcom::VectorBase* from);  // ../watcom/string_vector.cpp
VectorBase* __fastcall StringVector_CopyConstruct(VectorBase* self, void* /*edx*/,
                                                  const VectorBase* from);        // ../watcom/string_vector.cpp
}  // namespace s3re::watcom

// Our replacements called here.
namespace s3re::game::ui {
}  // namespace s3re::game::ui

// Our replacements called here.
namespace s3re::msvc6 {
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);  // ../msvc6/crt_strings.cpp
}  // namespace s3re::msvc6

namespace s3re::host {
void __cdecl HostExit(int code);  // ../host/game_start.cpp
}  // namespace s3re::host

namespace s3re::game {

// Our replacements called here.
MessageQueue* __fastcall CEventQueue_Construct(MessageQueue* self, void*,
                                               std::uint32_t capacity);  // logic/message_queue_lifetime.cpp
CSiedlerMainWindow* __fastcall CSiedlerMainWindow_Construct(
    CSiedlerMainWindow* self, void*, s3re::game::CConsoleThread* consoleThread,
    s3re::game::MessageQueue* consoleQueue);                                // framework/main_window_members.cpp
std::uint32_t __fastcall Win32_CCDAudio_Init(framework::CCDAudio* self, void*, void* instance,
                                             void* notifyWindow);            // framework/win32_cdaudio_init.cpp
const char* __fastcall String_Refcnt(const msvc6::String* self, void*, const char* text);  // framework/console_thread_small.cpp
void NoOp();                                                                     // ai/ai_constant_slots.cpp
void __fastcall CSiedlerMainWindow_SetMouse(CSiedlerMainWindow* self, void*,
                                            framework::CDIMouse* mouse);  // framework/main_window_members.cpp
void __fastcall CConsoleThread_EnterMenus(CConsoleThread* self, void*,
                                          std::uint32_t flag);               // framework/console_thread_small.cpp
void __fastcall CConsoleThread_EnterGame(CConsoleThread* self, void*);  // framework/console_thread_small.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);                            // framework/win32_errors.cpp
std::uint32_t __stdcall DirectX_ThrowIfDDFailed(std::int32_t hr, const char* where);  // graphics/directx_surface.cpp

namespace {

using msvc6::String;
using watcom::VectorBase;

S3RE_CODE_CONSTANT std::uintptr_t kLobbyClient = S3RE_CODE(0x005dc870, LobbyClient_CLobbyClient_Construct);        // LobbyClient::CLobbyClient::CLobbyClient

constexpr std::uint32_t kConsoleQueueBytes = sizeof(MessageQueue);  // 0x34
static_assert(sizeof(void*) != 4 || kConsoleQueueBytes == 0x34);
constexpr std::uint32_t kConsoleQueueSize = 0x2000;
constexpr std::uint32_t kMainWindowBytes = sizeof(CSiedlerMainWindow);  // 0xc8
static_assert(sizeof(void*) != 4 || kMainWindowBytes == 0xc8);
constexpr std::uint32_t kDirectDrawBytes = sizeof(framework::CDirectDraw);  // 0xc
static_assert(sizeof(void*) != 4 || kDirectDrawBytes == 0xc);
constexpr std::uint32_t kMouseBytes = sizeof(framework::CDIMouse);  // 0x24
static_assert(sizeof(void*) != 4 || kMouseBytes == 0x24);
constexpr std::uint32_t kLobbyBytes = sizeof(lobby::LobbyClient);  // 0xb4
static_assert(sizeof(void*) != 4 || kLobbyBytes == 0xb4);
constexpr std::uint32_t kLobbyManagerBytes = sizeof(CLobbyManager);  // 0xf30
static_assert(sizeof(void*) != 4 || kLobbyManagerBytes == 0xf30);
constexpr std::uint32_t kNetSessionBytes = sizeof(net::NetSession);  // 0x9ac
static_assert(sizeof(void*) != 4 || kNetSessionBytes == 0x9ac);
constexpr std::uint32_t kLineConsoleQueue = 0x132;  // Console.cpp lines
constexpr std::uint32_t kLineMainWindow = 0x138;
constexpr std::uint32_t kLineDirectDraw = 0x143;
constexpr std::uint32_t kLineMouse = 0x153;
constexpr std::uint32_t kLineLobby = 0x16f;
constexpr std::uint32_t kLineLobbyManager = 0x175;
constexpr std::uint32_t kLineNetSession = 0x17c;
constexpr std::uint32_t kLineInvalidState = 0x190;
constexpr std::uint32_t kComSetCooperativeLevel = 20;  // IDirectDraw (offset 0x50)
constexpr std::uint32_t kComSetDisplayMode = 21;       // IDirectDraw (offset 0x54)
constexpr std::uint32_t kDDSCLFullscreenExclusive = 0x13;  // DDSCL_FULLSCREEN | DDSCL_ALLOWREBOOT | DDSCL_EXCLUSIVE
constexpr std::uint32_t kMouseBufferEvents = 128;  // DIPROP_BUFFERSIZE
constexpr std::uint32_t kStateMenus = 0;
constexpr std::uint32_t kStateGame = 1;
constexpr std::uint32_t kBoxError = 0x10;  // MB_ICONHAND

constexpr char kCDirectInputExceptionPointerName[] = ".PAVCDirectInputException@DirectX@@";

GameConfig* ConfigAddress() { return &g_config.get(); }
bool AlOf(std::uint32_t eax) { return (eax & 0xff) != 0; }

void ThrowOutOfMemory(const GameText& name, std::uint32_t line) {
    using Fn = void(__fastcall*)(const char*, const char*, std::uint32_t);
    Win32_ThrowOutOfMemory(name.c_str(), texts::kConsoleFile.c_str(), line);
}

// new(size) T and a constructor; a constructor that throws frees the block
// (the original's unwind action); null when operator new fails.
template <typename T, typename Construct>
T* NewObject(std::uint32_t size, Construct construct) {
    T* const block = framework::AllocateObject<T>(size);
    if (block == nullptr) {
        return nullptr;
    }
    T* result = nullptr;
    S3RE_TRY {
        result = construct(block);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::GameOperatorDelete(block);
        }
    } S3RE_END;
    return result;
}

// 0x404b8f..0x404bed and 0x405330..0x405358: the DirectX check.
[[noreturn]] void FailWithoutDirectX() {
    GameDebugLog(texts::kNoDirectX3);
    AskUser(nullptr, texts::kNeedsDirectX3, texts::kTheSettlers3, kBoxError);
    host::HostExit(-1);
    S3RE_UNREACHABLE();
}

void CheckDevices(CConsoleThread* self) {
    ConfigAddress()->DetectDirectX();
    if (!AlOf(ConfigAddress()->HasDirectDraw()) || !AlOf(ConfigAddress()->HasDirectInput())) {
        FailWithoutDirectX();
    }
    self->network_b2 =
        static_cast<std::uint8_t>(ConfigAddress()->HasDirectPlay());
    if (self->network_b2 == 0) {
        GameDebugLog(texts::kNoDirectPlay6);
    }
    ConfigAddress()->CheckWinsock();
    self->winsock_b3 =
        static_cast<std::uint8_t>(ConfigAddress()->Byte39());
}

// 0x404bf3..0x404c43.
void CreateConsoleQueue(CConsoleThread* self) {
    if (self->console_queue != 0) {
        return;
    }
    self->console_queue = NewObject<MessageQueue>(kConsoleQueueBytes, [](MessageQueue* block) {
        return CEventQueue_Construct(block, nullptr, kConsoleQueueSize);
    });
    if (self->console_queue == 0) {
        ThrowOutOfMemory(texts::kLpConsoleQueue, kLineConsoleQueue);
    }
}

// 0x404c9c..0x404db8: the window's slot 1 with the title "S3".
void CreateWindowWithTitle(CConsoleThread* self) {
    const std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
    String title;
    framework::MakeEmpty(&title, allocator);
    S3RE_TRY {
        framework::AssignThroughAssigns(&title, texts::kMainWindowTitle, allocator);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::detail::TidyFreeReturningEax(&title);  // the unwind action: _Tidy_free 0x401d20
        }
    } S3RE_END;
    S3RE_TRY {
        self->main_window->Create(&title);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::String_Destroy(&title, nullptr);  // the unwind action: ~string 0x401b60
        }
    } S3RE_END;
    framework::EraseAndFree(&title);
}

// 0x404c48..0x404dd4.
void CreateMainWindow(CConsoleThread* self) {
    if (self->main_window != 0) {
        return;
    }
    self->main_window =
        NewObject<CSiedlerMainWindow>(kMainWindowBytes, [self](CSiedlerMainWindow* block) {
            return CSiedlerMainWindow_Construct(block, nullptr, self, self->console_queue);
        });
    if (self->main_window == 0) {
        ThrowOutOfMemory(texts::kLpMainWindow, kLineMainWindow);
    }
    CreateWindowWithTitle(self);
    void* const cdArgument = self->instance;
    const WindowHandle window = self->main_window->GetHandle();
    Win32_CCDAudio_Init(&g_cdAudio.get(), nullptr, cdArgument, window);

}

void ThrowIfDDFailed(std::int32_t hr, const GameText& where) {
    using Fn = std::uint32_t(__stdcall*)(std::int32_t, const char*);
    DirectX_ThrowIfDDFailed(hr, where.c_str());
}

// 0x404dd7..0x404f04.
void CreateDirectDraw(CConsoleThread* self) {
    if (self->direct_draw != 0) {
        return;
    }
    self->direct_draw = NewObject<framework::CDirectDraw>(
        kDirectDrawBytes, [](framework::CDirectDraw* block) { return block->Construct(nullptr); });
    if (self->direct_draw == 0) {
        ThrowOutOfMemory(texts::kLpDirectDraw, kLineDirectDraw);
    }
    self->direct_draw->Connect(nullptr);
    const WindowHandle window = self->main_window->GetHandle();
    const auto directDraw = [self] {
        return self->direct_draw->directDraw;
    };
    ThrowIfDDFailed(directDraw()->SetCooperativeLevel(window, kDDSCLFullscreenExclusive),
                    texts::kDDSetCooperativeLevel);
    const std::uint32_t bits =
        ConfigAddress()->ColorBits();  // called in this order
    const std::uint32_t height = g_config.get().GetDisplayHeight();
    const std::uint32_t width = g_config.get().GetDisplayWidth();
    ThrowIfDDFailed(directDraw()->SetDisplayMode(width, height, bits, 0, 0), texts::kDDSetDisplayMode);
}

int CatchInputException(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(record, type_descriptor::kCDirectInputExceptionPointer,
                                                             kCDirectInputExceptionPointerName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

void TryAcquire(CConsoleThread* self) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        self->mouse->DIAcquire();
    } S3RE_CATCH(CatchInputException(S3RE_THROWN, &caught)) {
        msvc6::DeleteCaughtException(caught);
    } S3RE_CATCH_END
}

// 0x404f09..0x404fc4.
void CreateMouse(CConsoleThread* self) {
    if (self->mouse != 0) {
        return;
    }
    framework::DirectInputNumber bufferSize{{sizeof(framework::DirectInputNumber), sizeof(framework::DirectInputPropertyHeader), 0, framework::kPropertyOfWholeDevice}, kMouseBufferEvents};
    self->mouse =
        NewObject<framework::CDIMouse>(kMouseBytes, [](framework::CDIMouse* block) { return block->Construct(); });
    if (self->mouse == 0) {
        ThrowOutOfMemory(texts::kLpMouse, kLineMouse);
    }
    self->mouse->Initialize();
    const WindowHandle window = self->main_window->GetHandle();
    self->mouse->DISetCooperativeLevel(window, framework::kShareDevice | framework::kOnlyInForeground);
    self->mouse->DISetProperty(framework::BufferSizeProperty(), &bufferSize.header);
    TryAcquire(self);
    CSiedlerMainWindow_SetMouse(self->main_window, nullptr, self->mouse);
}

// 0x405034..0x40508b: list = *source (the inlined operator=).
void AssignServerList(VectorBase* list, const VectorBase* source) {
    if (list == source) {
        return;
    }
    if (watcom::StringVector_Resize(list, nullptr, 0) != 0 && list->length > 0) {
        list->length = 0;
    }
    watcom::StringVector_BaseCopy(list, nullptr, source);
    list->grow = source->grow;
    list->length = list->data != 0 ? source->length : 0;
}

}  // namespace

lobby::LobbyClient* __fastcall LobbyClient_CLobbyClient_Construct(lobby::LobbyClient* self, void* edx,
                                                                  lobby::LobbyClientArgs args);  // net/lobby_client_construct.cpp

namespace {

lobby::LobbyClient* ConstructLobby(lobby::LobbyClient* block, const VectorBase* list) {
    lobby::LobbyClientArgs args;  // (the callee destroys the list)
    watcom::StringVector_CopyConstruct(args.servers->Plain(), nullptr, list);
    args.application = &g_applicationGuid.get();
    return LobbyClient_CLobbyClient_Construct(block, nullptr, args);
}

// 0x404fe5..0x405246: the lobby objects, with a copy of the server list.
void CreateLobby(CConsoleThread* self) {
    watcom::WCValOrderedVector<String> servers;
    VectorBase* const list = servers.Plain();
    AssignServerList(list, ConfigAddress()->Object3C());
    if (self->lobby == nullptr) {
        self->lobby = NewObject<lobby::LobbyClient>(
            kLobbyBytes, [list](lobby::LobbyClient* block) { return ConstructLobby(block, list); });
        if (self->lobby == nullptr) {
            ThrowOutOfMemory(texts::kLpLobby, kLineLobby);
        }
    }
    if (self->lobby_manager == 0) {
        self->lobby_manager = NewObject<CLobbyManager>(
            kLobbyManagerBytes, [self](CLobbyManager* block) { return block->Construct(self->lobby); });
        if (self->lobby_manager == 0) {
            ThrowOutOfMemory(texts::kLpLobbyManager, kLineLobbyManager);
        }
    }
}

// 0x405250..0x4052c8: the network session; AL = connected through a lobby.
std::uint8_t CreateNetSession(CConsoleThread* self) {
    self->net_session =
        NewObject<net::NetSession>(kNetSessionBytes, [](net::NetSession* block) { return block->Construct(); });
    if (self->net_session == 0) {
        ThrowOutOfMemory(texts::kLpNetSession, kLineNetSession);
    }
    self->net_session->Startup();
    const auto connected = static_cast<std::uint8_t>(
        self->net_session->IsLobbyConnected());
    g_gameSettings.get().SetValue80(self->net_session);
    return connected;
}

}  // namespace

// Purpose: Enters the console thread's current state (menus or game):
// first makes, once, the objects the thread keeps for the whole run (event
// queue, main window, DirectDraw in full screen, the DirectInput mouse,
// the lobby client and manager, the network session), ending the game when
// DirectX 3 is missing.
void __fastcall CConsoleThread_EnterState(CConsoleThread* self, void*) {
    std::uint8_t lobbyConnected = 0;
    CheckDevices(self);
    CreateConsoleQueue(self);
    CreateMainWindow(self);
    CreateDirectDraw(self);
    CreateMouse(self);
    if (self->network_b2 != 0) {
        if (self->winsock_b3 != 0) {
            CreateLobby(self);
        }
        if (self->network_b2 != 0 && self->net_session == 0) {
            lobbyConnected = CreateNetSession(self);
        }
    }
    switch (self->game_state) {
    case kStateMenus:  // upper bytes of lobbyConnected: see the file comment
        self->EnterMenus(lobbyConnected);
        return;
    case kStateGame: self->EnterGame();
    return;
    default: {
        using Fn = std::uint32_t(__fastcall*)(const char*, const char*, std::uint32_t);
        Win32_ThrowAssertmentFailed(texts::kInvalidGameState, texts::kConsoleFile, kLineInvalidState);
        return;
    }
    }
}

using EnterStateFn = std::uint32_t(__fastcall*)(CConsoleThread* self, void* edx);
S3RE_HOOK(0x00404b60, CConsoleThread_EnterState, decltype(&CConsoleThread_EnterState), Original_CConsoleThread_EnterState,
          CConsoleThread_EnterState);

std::uint32_t CConsoleThread::Initialize() {
    EnterState();
    return 0;  // (nobody uses the original's EAX)
}

}  // namespace s3re::game
