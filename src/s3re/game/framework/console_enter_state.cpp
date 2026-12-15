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
//     Initialize (0x5ba230); DISetCooperativeLevel(HWND, DISCL_EXCLUSIVE |
//     DISCL_FOREGROUND = 6) (0x5ba010); DISetProperty(DIPROP_BUFFERSIZE,
//     {0x14, 0x10, 0, DIPH_DEVICE, 0x80}) (0x5ba0a0); try { DIAcquire
//     (0x5b9f90) } catch (CDirectInputException* e) { e deleted };
//     window->SetMouse(+0x5c) (0x4276a0, folded as
//     CListView::CColumn::SetTooltipTextId);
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

#include "game/debug_log.h"
#include "game/framework/console_thread_layout.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"
#include "game/call.h"
#include "game/replacements.h"
#include "game/framework/directx_draw.h"
#include "game/framework/main_window_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/net/net_session_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/ui_control_fields.h"
#include "watcom/ptr_vector.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void* /*edx*/,
                                             std::uint32_t n);  // ../watcom/string_vector.cpp
void __fastcall StringVector_BaseCopy(VectorBase* self, void* /*edx*/,
                                      const VectorBase* from);  // ../watcom/string_vector.cpp
VectorBase* __fastcall StringVector_CopyConstruct(VectorBase* self, void* /*edx*/,
                                                  const VectorBase* from);        // ../watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_409d50(VectorBase* self, void*);  // ../watcom/string_vector.cpp
}  // namespace s3re::watcom

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game::ui {
std::uintptr_t __fastcall CLobbyManager_Construct(std::uintptr_t self, void*,
                                                  std::uint32_t client);  // ui/lobby_manager_constructor.cpp
}  // namespace s3re::game::ui

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);  // ../msvc6/crt_strings.cpp
}  // namespace s3re::msvc6

namespace s3re::host {
void __cdecl HostExit(int code);  // ../host/host_mode.cpp
}  // namespace s3re::host

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall GameConfig_DetectDirectX(GameConfig* self, void*);                  // framework/game_config_directx.cpp
std::uint32_t __fastcall GameConfig_HasDirectDraw(const GameConfig* self, void*);   // framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_HasDirectInput(const GameConfig* self, void*);  // framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_HasDirectPlay(const GameConfig* self, void*);   // framework/game_config_fields.cpp
void __fastcall CConsoleThread_CheckWinsock(void* self, void*);             // framework/console_winsock_check.cpp
std::uint32_t __fastcall GameConfig_Byte39(const GameConfig* self, void*);  // framework/game_config_fields.cpp
MessageQueue* __fastcall CEventQueue_Construct(MessageQueue* self, void*,
                                               std::uint32_t capacity);  // logic/message_queue_lifetime.cpp
CSiedlerMainWindowFields* __fastcall CSiedlerMainWindow_Construct(
    CSiedlerMainWindowFields* self, void*, std::uint32_t consoleThread,
    std::uint32_t consoleQueue);                                // framework/main_window_members.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);  // framework/folded_getters.cpp
std::uint32_t __fastcall Win32_CCDAudio_Init(void* selfPtr, void*, void* instance,
                                             void* notifyWindow);            // framework/win32_cdaudio_init.cpp
std::uint32_t __fastcall GameConfig_Dword94(const GameConfig* self, void*);  // framework/game_config_fields.cpp
std::uint32_t __fastcall GetMemberDword90(const void* self, void*);          // framework/game_config_fields.cpp
std::uint32_t __fastcall GetMemberDword8C(const void* self, void*);          // framework/game_config_fields.cpp
std::int32_t __fastcall DirectX_CDirectInputDevice_DIAcquire(void* self, void* /*edx*/);  // framework/directx_input.cpp
std::uint32_t __fastcall DirectX_CDIMouse_Construct(void* self, void* /*edx*/);           // framework/directx_input.cpp
std::uint32_t __fastcall DirectX_CDIMouse_Initialize(void* self, void* /*edx*/);          // framework/directx_input.cpp
std::int32_t __fastcall DirectX_CDirectInputDevice_DISetCooperativeLevel(
    void* self, void* /*edx*/, std::uint32_t window, std::uint32_t flags);  // framework/directx_input.cpp
std::int32_t __fastcall DirectX_CDirectInputDevice_DISetProperty(void* self, void* /*edx*/, std::uint32_t property,
                                                                 std::uint32_t header);  // framework/directx_input.cpp
std::uint32_t __fastcall CColumn_SetTooltipTextId(ListColumn* self, void*,
                                                  std::uint32_t textId);         // ui/ui_dialog_setters.cpp
std::int32_t __fastcall App_DecrementIndex(const void*, void*, std::int32_t n);  // framework/console_thread_small.cpp
void NoOp();                                                                     // ai/ai_constant_slots.cpp
std::uint32_t __fastcall GameConfig_Object3C(const GameConfig* self, void*);     // framework/game_config_fields.cpp
std::uint32_t __fastcall CNetSession_Construct(net::NetSession* self, void*);      // net/net_session_lifetime.cpp
bool __fastcall DirectX_CGameNetSession_Startup(framework::CGameNetSession* self, void*);  // framework/directx_netsession_game.cpp
std::uint8_t __fastcall DirectX_CGameNetSession_IsLobbyConnected(framework::CGameNetSession* self,
                                                                 void*);  // framework/directx_netsession.cpp
void __fastcall GameSettings_SetValue80(GameSettings* self, void*, std::uint32_t value);  // ui/game_settings_access.cpp
void __fastcall CConsoleThread_EnterMenus(ConsoleThreadFields* self, void*,
                                          std::uint32_t flag);               // framework/console_thread_small.cpp
void __fastcall CConsoleThread_EnterGame(ConsoleThreadFields* self, void*);  // framework/console_thread_small.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);                            // framework/win32_errors.cpp
std::uint32_t __stdcall DirectX_ThrowIfDDFailed(std::int32_t hr, const char* where);  // graphics/directx_surface.cpp

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kDetectDirectX = 0x00411540;      // GameConfig::DetectDirectX
constexpr std::uintptr_t kHasDirectDraw = 0x004120d0;      // GameConfig::HasDirectDraw
constexpr std::uintptr_t kHasDirectInput = 0x004120f0;     // GameConfig::HasDirectInput
constexpr std::uintptr_t kHasDirectPlay = 0x004120e0;      // GameConfig::HasDirectPlay
constexpr std::uintptr_t kCheckWinsock = 0x004116c0;       // CConsoleThread::CheckWinsock (on g_config)
constexpr std::uintptr_t kWinsockWorks = 0x00412100;       // GameConfig::Byte39
constexpr std::uintptr_t kEventQueue = 0x00430780;         // CEventQueue::CEventQueue
constexpr std::uintptr_t kMainWindow = 0x0045aca0;         // CSiedlerMainWindow::CSiedlerMainWindow
constexpr std::uintptr_t kWindowHandle = 0x00618250;       // Folded_GetMember4 (the window's HWND)
constexpr std::uintptr_t kCDAudioInit = 0x00615520;        // Win32::CCDAudio::Init
constexpr std::uintptr_t kDirectDraw = 0x005bead0;         // DirectX::CDirectDraw::CDirectDraw
constexpr std::uintptr_t kThrowIfDDFailed = 0x00405d10;    // DirectX::ThrowIfDDFailed (stdcall)
constexpr std::uintptr_t kDisplayBits = 0x00412370;        // GameConfig::Dword94
constexpr std::uintptr_t kDisplayHeight = 0x00412360;      // GetMemberDword90
constexpr std::uintptr_t kDisplayWidth = 0x00412350;       // GetMemberDword8C
constexpr std::uintptr_t kMouse = 0x005ba0d0;              // DirectX::CDIMouse::CDIMouse
constexpr std::uintptr_t kMouseInitialize = 0x005ba230;    // DirectX::CDIMouse::Initialize
constexpr std::uintptr_t kSetCooperativeLevel = 0x005ba010;  // CDirectInputDevice::DISetCooperativeLevel
constexpr std::uintptr_t kSetProperty = 0x005ba0a0;        // CDirectInputDevice::DISetProperty
constexpr std::uintptr_t kDIAcquire = 0x005b9f90;          // CDirectInputDevice::DIAcquire
constexpr std::uintptr_t kWindowSetMouse = 0x004276a0;     // CListView::CColumn::SetTooltipTextId (folded setter)
constexpr std::uintptr_t kServerList = 0x00412110;         // GameConfig::Object3C
constexpr std::uintptr_t kVectorResize = 0x0040a580;       // WCValVector_String::resize
constexpr std::uintptr_t kVectorBaseCopy = 0x0040a380;     // WCBareVectorBase_String::base_copy
constexpr std::uintptr_t kVectorCopy = 0x00409c40;         // WCValOrderedVector_String copy constructor
constexpr std::uintptr_t kVectorDestroy = 0x00409d50;      // ~WCValOrderedVector<String>
S3RE_CODE_CONSTANT std::uintptr_t kLobbyClient = S3RE_CODE(0x005dc870, LobbyClient_CLobbyClient_Construct);        // LobbyClient::CLobbyClient::CLobbyClient
constexpr std::uintptr_t kLobbyManager = 0x004506c0;       // Menus::priv::CLobbyManager::CLobbyManager
constexpr std::uintptr_t kNetSession = 0x0046f9c0;         // CNetSession::CNetSession
constexpr std::uintptr_t kNetStartup = 0x005bb630;         // DirectX::CGameNetSession::Startup
constexpr std::uintptr_t kIsLobbyConnected = 0x005bb800;   // DirectX::CGameNetSession::IsLobbyConnected
constexpr std::uintptr_t kSetValue80 = 0x00435a70;         // GameSettings::SetValue80
constexpr std::uintptr_t kEnterMenus = 0x00405450;         // CConsoleThread::EnterMenus
constexpr std::uintptr_t kEnterGame = 0x00405630;          // CConsoleThread::EnterGame
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // Win32::ThrowAssertmentFailed (fastcall)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;   // Win32::ThrowOutOfMemory (fastcall)
constexpr std::uintptr_t kEmptyErrorHook = 0x0059f200;     // NoOp (the Watcom library's error hook)
constexpr std::uintptr_t kDecrementIndex = 0x00409e50;     // App_DecrementIndex (n - 1)
constexpr std::uintptr_t kTidy = 0x00402170;               // std::string::_Tidy
constexpr std::uintptr_t kAssignText = 0x00409a90;         // std::string::operator_assign_cstr
constexpr std::uintptr_t kGrow = 0x00401f80;               // std::string::_Grow
constexpr std::uintptr_t kEos = 0x00401f60;                // std::string::_Eos
constexpr std::uintptr_t kMemmove = 0x0061e860;
constexpr std::uintptr_t kExit = 0x0061f097;               // exit (CRT)

constexpr std::uint32_t kConsoleQueueBytes = 0x34;
constexpr std::uint32_t kConsoleQueueSize = 0x2000;
constexpr std::uint32_t kMainWindowBytes = 0xc8;
constexpr std::uint32_t kDirectDrawBytes = 0xc;
constexpr std::uint32_t kMouseBytes = 0x24;
constexpr std::uint32_t kLobbyBytes = 0xb4;
constexpr std::uint32_t kLobbyManagerBytes = 0xf30;
constexpr std::uint32_t kNetSessionBytes = 0x9ac;
constexpr std::uint32_t kLineConsoleQueue = 0x132;  // Console.cpp lines
constexpr std::uint32_t kLineMainWindow = 0x138;
constexpr std::uint32_t kLineDirectDraw = 0x143;
constexpr std::uint32_t kLineMouse = 0x153;
constexpr std::uint32_t kLineLobby = 0x16f;
constexpr std::uint32_t kLineLobbyManager = 0x175;
constexpr std::uint32_t kLineNetSession = 0x17c;
constexpr std::uint32_t kLineInvalidState = 0x190;
constexpr std::uint32_t kSlotCreate = 1;                // the window's / CDirectDraw's vtable slot 1
constexpr std::uint32_t kComSetCooperativeLevel = 20;  // IDirectDraw (offset 0x50)
constexpr std::uint32_t kComSetDisplayMode = 21;       // IDirectDraw (offset 0x54)
constexpr std::uint32_t kDDSCLFullscreenExclusive = 0x13;  // DDSCL_FULLSCREEN | DDSCL_ALLOWREBOOT | DDSCL_EXCLUSIVE
constexpr std::uint32_t kDISCLExclusiveForeground = 6;     // DISCL_EXCLUSIVE | DISCL_FOREGROUND
constexpr std::uint32_t kDIPropBufferSize = 1;             // DIPROP_BUFFERSIZE
constexpr std::uint32_t kMouseBufferEvents = 0x80;
constexpr std::uint32_t kServerListCapacity = 10;
constexpr std::uint32_t kServerListGrow = 5;
constexpr std::uint32_t kStateMenus = 0;
constexpr std::uint32_t kStateGame = 1;
constexpr std::uint32_t kBoxError = 0x10;  // MB_ICONHAND
constexpr std::uint8_t kSharedFrozen = 0xff;

constexpr char kCDirectInputExceptionPointerName[] = ".PAVCDirectInputException@DirectX@@";

// DIPROPDWORD.
struct DIPropDword {
    std::uint32_t size;
    std::uint32_t headerSize;
    std::uint32_t object;
    std::uint32_t how;
    std::uint32_t data;
};
static_assert(sizeof(DIPropDword) == 0x14);

// DirectX::CDirectDraw (0xc bytes): its +4 is the IDirectDraw.
struct DirectDrawObject {
    std::uint32_t vtable;
    std::uint32_t direct_draw;
    std::uint32_t unk08;
};
static_assert(sizeof(DirectDrawObject) == 0xc);

// A WCValOrderedVector<String> passed by value (0x1c bytes).
struct VectorByValue {
    std::uint32_t words[7];
};
static_assert(sizeof(VectorByValue) == sizeof(VectorBase));

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
void* Ptr(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }

template <typename Target, typename... Args>
std::uint32_t CallThis(Target address, std::uint32_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uint32_t, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

template <typename... Args>
std::uint32_t CallVirtual(std::uint32_t object, std::uint32_t slot, Args... args) {
    const auto* vtable = static_cast<const std::uint32_t*>(Ptr(*static_cast<const std::uint32_t*>(Ptr(object))));
    return CallThis(vtable[slot], object, args...);
}

// A COM method (stdcall, the interface first).
template <typename... Args>
std::int32_t CallCom(std::uint32_t object, std::uint32_t slot, Args... args) {
    const auto* vtable = static_cast<const std::uint32_t*>(Ptr(*static_cast<const std::uint32_t*>(Ptr(object))));
    using Fn = std::int32_t(__stdcall*)(std::uint32_t, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(static_cast<std::uintptr_t>(vtable[slot]))(object,
                                                                          static_cast<std::uint32_t>(args)...);
}

std::uint32_t ConfigAddress() { return Word(&g_config.get()); }
bool AlOf(std::uint32_t eax) { return (eax & 0xff) != 0; }

void ThrowOutOfMemory(const GameText& name, std::uint32_t line) {
    using Fn = void(__fastcall*)(const char*, const char*, std::uint32_t);
    S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, Fn)(name.c_str(), texts::kConsoleFile.c_str(), line);
}

// new(size) and a constructor; a constructor that throws frees the block
// (the original's unwind action); null when operator new fails.
template <typename Construct>
std::uint32_t NewObject(std::uint32_t size, Construct construct) {
    void* const block = msvc6::GameOperatorNew(size);
    if (block == nullptr) {
        return 0;
    }
    std::uint32_t result = 0;
    __try {
        result = construct(Word(block));
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(block);
        }
    }
    return result;
}

// 0x404b8f..0x404bed and 0x405330..0x405358: the DirectX check.
[[noreturn]] void FailWithoutDirectX() {
    GameDebugLog(texts::kNoDirectX3);
    g_importMessageBoxA.get()(nullptr, texts::kNeedsDirectX3, texts::kTheSettlers3, kBoxError);
    S3RE_CALL(kExit, host::HostExit)(-1);
    __assume(0);
}

void CheckDevices(ConsoleThreadFields* self) {
    CallThis(S3RE_CALL(kDetectDirectX, GameConfig_DetectDirectX), ConfigAddress());
    if (!AlOf(CallThis(S3RE_CALL(kHasDirectDraw, GameConfig_HasDirectDraw), ConfigAddress())) ||
        !AlOf(CallThis(S3RE_CALL(kHasDirectInput, GameConfig_HasDirectInput), ConfigAddress()))) {
        FailWithoutDirectX();
    }
    self->network_b2 =
        static_cast<std::uint8_t>(CallThis(S3RE_CALL(kHasDirectPlay, GameConfig_HasDirectPlay), ConfigAddress()));
    if (self->network_b2 == 0) {
        GameDebugLog(texts::kNoDirectPlay6);
    }
    CallThis(S3RE_CALL(kCheckWinsock, CConsoleThread_CheckWinsock), ConfigAddress());
    self->winsock_b3 =
        static_cast<std::uint8_t>(CallThis(S3RE_CALL(kWinsockWorks, GameConfig_Byte39), ConfigAddress()));
}

// 0x404bf3..0x404c43.
void CreateConsoleQueue(ConsoleThreadFields* self) {
    if (self->console_queue != 0) {
        return;
    }
    self->console_queue = NewObject(kConsoleQueueBytes, [](std::uint32_t block) {
        return CallThis(S3RE_CALL(kEventQueue, CEventQueue_Construct), block, kConsoleQueueSize);
    });
    if (self->console_queue == 0) {
        ThrowOutOfMemory(texts::kLpConsoleQueue, kLineConsoleQueue);
    }
}

// 0x404c9c..0x404db8: the window's slot 1 with the title "S3".
void CreateWindowWithTitle(ConsoleThreadFields* self) {
    const std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
    String title;
    framework::MakeEmpty(&title, allocator);
    __try {
        framework::AssignThroughAssigns(&title, texts::kMainWindowTitle, allocator);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::detail::TidyFreeReturningEax(&title);  // the unwind action: _Tidy_free 0x401d20
        }
    }
    __try {
        CallVirtual(self->main_window, kSlotCreate, Word(&title));
    } __finally {
        if (AbnormalTermination()) {
            msvc6::String_Destroy(&title, nullptr);  // the unwind action: ~string 0x401b60
        }
    }
    framework::EraseAndFree(&title);
}

// 0x404c48..0x404dd4.
void CreateMainWindow(ConsoleThreadFields* self) {
    if (self->main_window != 0) {
        return;
    }
    self->main_window = NewObject(kMainWindowBytes, [self](std::uint32_t block) {
        return CallThis(S3RE_CALL(kMainWindow, CSiedlerMainWindow_Construct), block, Word(self), self->console_queue);
    });
    if (self->main_window == 0) {
        ThrowOutOfMemory(texts::kLpMainWindow, kLineMainWindow);
    }
    CreateWindowWithTitle(self);
    const std::uint32_t cdArgument = self->value08;
    const std::uint32_t window = CallThis(S3RE_CALL(kWindowHandle, Folded_GetMember4), self->main_window);
    CallThis(S3RE_CALL(kCDAudioInit, Win32_CCDAudio_Init), Word(&g_cdAudio.get()), cdArgument, window);
}

void ThrowIfDDFailed(std::int32_t hr, const GameText& where) {
    using Fn = std::uint32_t(__stdcall*)(std::int32_t, const char*);
    S3RE_CALL_AS(kThrowIfDDFailed, DirectX_ThrowIfDDFailed, Fn)(hr, where.c_str());
}

// 0x404dd7..0x404f04.
void CreateDirectDraw(ConsoleThreadFields* self) {
    if (self->direct_draw != 0) {
        return;
    }
    self->direct_draw = NewObject(kDirectDrawBytes, [](std::uint32_t block) {
        return CallThis(S3RE_CALL(kDirectDraw, DirectX_CDirectDraw_Construct), block, 0);
    });
    if (self->direct_draw == 0) {
        ThrowOutOfMemory(texts::kLpDirectDraw, kLineDirectDraw);
    }
    CallVirtual(self->direct_draw, kSlotCreate, 0);
    const std::uint32_t window = CallThis(S3RE_CALL(kWindowHandle, Folded_GetMember4), self->main_window);
    const auto directDraw = [self] { return static_cast<const DirectDrawObject*>(Ptr(self->direct_draw))->direct_draw; };
    ThrowIfDDFailed(CallCom(directDraw(), kComSetCooperativeLevel, window, kDDSCLFullscreenExclusive),
                    texts::kDDSetCooperativeLevel);
    const std::uint32_t bits =
        CallThis(S3RE_CALL(kDisplayBits, GameConfig_Dword94), ConfigAddress());  // called in this order
    const std::uint32_t height = CallThis(S3RE_CALL(kDisplayHeight, GetMemberDword90), ConfigAddress());
    const std::uint32_t width = CallThis(S3RE_CALL(kDisplayWidth, GetMemberDword8C), ConfigAddress());
    ThrowIfDDFailed(CallCom(directDraw(), kComSetDisplayMode, width, height, bits, 0, 0), texts::kDDSetDisplayMode);
}

int CatchInputException(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(record, type_descriptor::kCDirectInputExceptionPointer,
                                                             kCDirectInputExceptionPointerName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

void TryAcquire(ConsoleThreadFields* self) {
    void* caught = nullptr;
    __try {
        CallThis(S3RE_CALL(kDIAcquire, DirectX_CDirectInputDevice_DIAcquire), self->mouse);
    } __except (CatchInputException(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
    }
}

// 0x404f09..0x404fc4.
void CreateMouse(ConsoleThreadFields* self) {
    if (self->mouse != 0) {
        return;
    }
    DIPropDword bufferSize{sizeof(DIPropDword), 0x10, 0, 0, kMouseBufferEvents};  // header 0x10, DIPH_DEVICE
    self->mouse = NewObject(kMouseBytes, [](std::uint32_t block) {
        return CallThis(S3RE_CALL(kMouse, DirectX_CDIMouse_Construct), block);
    });
    if (self->mouse == 0) {
        ThrowOutOfMemory(texts::kLpMouse, kLineMouse);
    }
    CallThis(S3RE_CALL(kMouseInitialize, DirectX_CDIMouse_Initialize), self->mouse);
    const std::uint32_t window = CallThis(S3RE_CALL(kWindowHandle, Folded_GetMember4), self->main_window);
    CallThis(S3RE_CALL(kSetCooperativeLevel, DirectX_CDirectInputDevice_DISetCooperativeLevel), self->mouse, window,
             kDISCLExclusiveForeground);
    CallThis(S3RE_CALL(kSetProperty, DirectX_CDirectInputDevice_DISetProperty), self->mouse, kDIPropBufferSize,
             Word(&bufferSize));
    TryAcquire(self);
    CallThis(S3RE_CALL(kWindowSetMouse, CColumn_SetTooltipTextId), self->main_window, self->mouse);
}

// 0x404fe5..0x405021: WCValOrderedVector<String>(10, 5).
void ConstructServerList(VectorBase* list) {
    watcom::ConstructVector(list, kServerListCapacity, kServerListGrow, sizeof(String), vtables::kWCBareVectorBase_String,
                            vtables::kWCValOrderedVector_String);
}

// 0x405034..0x40508b: list = *source (the inlined operator=).
void AssignServerList(VectorBase* list, const VectorBase* source) {
    if (list == source) {
        return;
    }
    if (CallThis(S3RE_CALL(kVectorResize, watcom::StringVector_Resize), Word(list), 0) != 0 && list->length > 0) {
        list->length = 0;
    }
    CallThis(S3RE_CALL(kVectorBaseCopy, watcom::StringVector_BaseCopy), Word(list), Word(source));
    list->grow = source->grow;
    list->length = list->data != 0 ? source->length : 0;
}

// 0x405176..0x405221: one element destroyed as ~string inlined (the
// buffer split when shared, erase, release).
void DestroyListString(String* s) {
    const std::uint32_t npos = msvc6::detail::Npos();
    // The count byte (just before the buffer) is fetched twice through
    // 0x409e50, as the original does.
    const auto countByte = [s] {
        return *static_cast<const std::uint8_t*>(
            Ptr(CallThis(S3RE_CALL(kDecrementIndex, App_DecrementIndex), Word(s), Word(s->ptr))));
    };
    if (s->ptr != nullptr && countByte() != 0 && countByte() != kSharedFrozen) {
        char* const old = s->ptr;  // a shared buffer: the string gets its own copy
        CallThis(S3RE_CALL(kTidy, msvc6::String_Tidy), Word(s), 1);
        CallThis(S3RE_CALL(kAssignText, msvc6::String_AssignText), Word(s), Word(old));
    }
    const std::uint32_t erased = s->len < npos ? s->len : npos;
    if (erased > 0) {
        S3RE_CALL(kMemmove, msvc6::Crt_memmove)(s->ptr, s->ptr + erased, s->len - erased);
        const std::uint32_t length = s->len - erased;
        if (AlOf(CallThis(S3RE_CALL(kGrow, msvc6::String_Grow), Word(s), length, 0))) {
            CallThis(S3RE_CALL(kEos, msvc6::String_Eos), Word(s), length);
        }
    }
    CallThis(S3RE_CALL(kTidy, msvc6::String_Tidy), Word(s), 1);
}

// 0x405144..0x40523f: ~WCValOrderedVector<String> inlined.
void DestroyServerList(VectorBase* list) {
    list->vtable = vtables::kWCBareVectorBase_String;
    if (list->data != 0) {
        CallThis(S3RE_CALL(kEmptyErrorHook, NoOp), Word(list));
        for (std::int32_t i = 0; i < list->filled; ++i) {
            DestroyListString(static_cast<String*>(Ptr(list->data)) + i);
        }
        msvc6::GameOperatorDelete(Ptr(list->data));
    }
    list->vtable = vtables::kWCExcept;
}

std::uint32_t ConstructLobby(std::uint32_t block, const VectorBase* list) {
    VectorByValue copy;
    CallThis(S3RE_CALL(kVectorCopy, watcom::StringVector_CopyConstruct), Word(&copy), Word(list));
    // The callee owns (and destroys) its by-value argument.
    using Fn = std::uint32_t(__fastcall*)(std::uint32_t, void*, VectorByValue, const void*);
    return reinterpret_cast<Fn>(kLobbyClient)(block, nullptr, copy, &g_applicationGuid.get());
}

// 0x404fe5..0x405246: the lobby objects, with a copy of the server list.
void CreateLobby(ConsoleThreadFields* self) {
    VectorBase list;
    ConstructServerList(&list);
    __try {
        AssignServerList(&list, static_cast<const VectorBase*>(
                                    Ptr(CallThis(S3RE_CALL(kServerList, GameConfig_Object3C), ConfigAddress()))));
        if (self->lobby == 0) {
            self->lobby = NewObject(kLobbyBytes, [&list](std::uint32_t block) { return ConstructLobby(block, &list); });
            if (self->lobby == 0) {
                ThrowOutOfMemory(texts::kLpLobby, kLineLobby);
            }
        }
        if (self->lobby_manager == 0) {
            self->lobby_manager = NewObject(kLobbyManagerBytes, [self](std::uint32_t block) {
                return CallThis(S3RE_CALL(kLobbyManager, ui::CLobbyManager_Construct), block, self->lobby);
            });
            if (self->lobby_manager == 0) {
                ThrowOutOfMemory(texts::kLpLobbyManager, kLineLobbyManager);
            }
        }
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kVectorDestroy, watcom::StringVectorDestructor_409d50),
                     Word(&list));  // the unwind action
        }
    }
    DestroyServerList(&list);
}

// 0x405250..0x4052c8: the network session; AL = connected through a lobby.
std::uint8_t CreateNetSession(ConsoleThreadFields* self) {
    self->net_session = NewObject(kNetSessionBytes, [](std::uint32_t block) {
        return CallThis(S3RE_CALL(kNetSession, CNetSession_Construct), block);
    });
    if (self->net_session == 0) {
        ThrowOutOfMemory(texts::kLpNetSession, kLineNetSession);
    }
    CallThis(S3RE_CALL(kNetStartup, DirectX_CGameNetSession_Startup), self->net_session);
    const auto connected = static_cast<std::uint8_t>(
        CallThis(S3RE_CALL(kIsLobbyConnected, DirectX_CGameNetSession_IsLobbyConnected), self->net_session));
    CallThis(S3RE_CALL(kSetValue80, GameSettings_SetValue80), Word(&g_gameSettings.get()), self->net_session);
    return connected;
}

}  // namespace

// Purpose: Enters the console thread's current state (menus or game):
// first makes, once, the objects the thread keeps for the whole run (event
// queue, main window, DirectDraw in full screen, the DirectInput mouse,
// the lobby client and manager, the network session), ending the game when
// DirectX 3 is missing.
std::uint32_t __fastcall CConsoleThread_EnterState(ConsoleThreadFields* self, void*) {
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
        return CallThis(S3RE_CALL(kEnterMenus, CConsoleThread_EnterMenus), Word(self), lobbyConnected);
    case kStateGame: return CallThis(S3RE_CALL(kEnterGame, CConsoleThread_EnterGame), Word(self));
    default: {
        using Fn = std::uint32_t(__fastcall*)(const char*, const char*, std::uint32_t);
        return S3RE_CALL_AS(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed, Fn)(
            texts::kInvalidGameState, texts::kConsoleFile, kLineInvalidState);
    }
    }
}

using EnterStateFn = std::uint32_t(__fastcall*)(ConsoleThreadFields* self, void* edx);
S3RE_HOOK(0x00404b60, CConsoleThread_EnterState, EnterStateFn, Original_CConsoleThread_EnterState,
          CConsoleThread_EnterState);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: every callee of the console code is a recording fake (ScopedJump)
// that answers from the case's seed and the call's index: the getters
// steer the paths, the constructors give their objects the scene kit's
// recording vtable (CDirectDraw also a fake IDirectDraw at its +4, whose
// SetCooperativeLevel / SetDisplayMode sometimes fail), DIAcquire and the
// constructors may throw, the throwers throw scene objects, exit raises an
// SEH exception. ThrowIfDDFailed, the Watcom vector members and the string
// members stay real (scene heap; g_config's server list is a scene vector
// of strings). Allocations may fail. Compared: the call log, DebugLog, the
// COM and virtual calls, the heap, the scene, EAX and how it ended.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThisOffset = 0x100;
constexpr std::size_t kObjectsOffset = 0x400;   // existing objects (0x40 bytes each)
constexpr std::size_t kComOffset = 0x800;       // the fake IDirectDraw
constexpr std::size_t kListOffset = 0x900;      // g_config's server list
constexpr std::size_t kListDataOffset = 0xa00;  // its strings
constexpr std::size_t kListTextOffset = 0xc00;  // their buffers (0x40 each)
constexpr std::size_t kExceptionOffset = 0x1800;
constexpr std::uint32_t kExitException = 0xE0E71700u;
constexpr std::uintptr_t kDirectDrawExceptionCtor = 0x005be180;  // CDirectDrawException(hr, where, 1)

struct StateCase {
    std::uint32_t seed = 0;
    std::uint32_t throwAt = 0;
    bool foreign = false;
};
StateCase g_stateCase;
std::uint32_t g_stateCalls = 0;

std::uint32_t StateHash(std::uint32_t k) {
    std::uint32_t h = g_stateCase.seed ^ (k * 0x9E3779B9u);
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}

[[noreturn]] void ThrowSceneObject(std::uintptr_t info, std::uint32_t code) {
    using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
    scene::Put32(kExceptionOffset, scene::ThisVtableAddress());
    scene::Put32(kExceptionOffset + 0x18, code);
    void* thrown = scene::ScenePtr(kExceptionOffset);
    S3RE_CALL_AS(0x0061f027, msvc6::Crt_CxxThrowException, ThrowFn)(&thrown, reinterpret_cast<const void*>(info));
    __assume(0);
}

std::uint32_t StateStep(std::initializer_list<std::uint32_t> words, bool mayThrow = false) {
    const std::uint32_t index = ++g_stateCalls;
    scene::Log({0xca110000u | index});
    scene::Log(words);
    if (mayThrow && index == g_stateCase.throwAt) {
        ThrowSceneObject(g_stateCase.foreign ? throw_info::kCHResultPointer : throw_info::kDirectInputException,
                         StateHash(index));
    }
    return StateHash(index);
}

std::uint32_t N(std::uint32_t value) { return scene::Norm(value); }

// A getter: AL from the hash (mostly `likely`).
template <std::uint32_t Id, std::uint32_t Rare>
std::uint32_t __fastcall FakeFlag(std::uint32_t self, void*) {
    const std::uint32_t h = StateStep({Id, N(self)});
    return h % Rare == 0 ? (h & 0xffffff00u) : (h | 1);
}
template <std::uint32_t Id>
std::uint32_t __fastcall FakeValue(std::uint32_t self, void*) {
    return StateStep({Id, N(self)});
}
template <std::uint32_t Id>
std::uint32_t __fastcall FakeCall0(std::uint32_t self, void*) {
    return StateStep({Id, N(self)}, true);
}
template <std::uint32_t Id>
std::uint32_t __fastcall FakeCall1(std::uint32_t self, void*, std::uint32_t a) {
    return StateStep({Id, N(self), N(a)}, true);
}
template <std::uint32_t Id>
std::uint32_t __fastcall FakeCall2(std::uint32_t self, void*, std::uint32_t a, std::uint32_t b) {
    return StateStep({Id, N(self), N(a), N(b)}, true);
}
// A constructor: the object gets the recording vtable; it may throw.
template <std::uint32_t Id>
std::uint32_t __fastcall FakeConstruct0(std::uint32_t self, void*) {
    StateStep({Id, N(self)}, true);
    *static_cast<std::uint32_t*>(Ptr(self)) = scene::ThisVtableAddress();
    return self;
}
template <std::uint32_t Id>
std::uint32_t __fastcall FakeConstruct1(std::uint32_t self, void*, std::uint32_t a) {
    StateStep({Id, N(self), N(a)}, true);
    *static_cast<std::uint32_t*>(Ptr(self)) = scene::ThisVtableAddress();
    return self;
}
template <std::uint32_t Id>
std::uint32_t __fastcall FakeConstruct2(std::uint32_t self, void*, std::uint32_t a, std::uint32_t b) {
    StateStep({Id, N(self), N(a), N(b)}, true);
    *static_cast<std::uint32_t*>(Ptr(self)) = scene::ThisVtableAddress();
    return self;
}
std::uint32_t __fastcall FakeDirectDraw(std::uint32_t self, void*, std::uint32_t a) {
    StateStep({20, N(self), a}, true);
    auto* object = static_cast<std::uint32_t*>(Ptr(self));
    object[0] = scene::ThisVtableAddress();
    object[1] = scene::SceneAt(kComOffset);
    return self;
}
std::uint32_t __fastcall FakeDirectDrawException(std::uint32_t self, void*, std::uint32_t hr, std::uint32_t where,
                                                 std::uint32_t flag) {
    StateStep({21, N(self), hr, where, flag});
    *static_cast<std::uint32_t*>(Ptr(self)) = scene::ThisVtableAddress();
    return self;
}
std::uint32_t __fastcall FakeSetProperty(std::uint32_t self, void*, std::uint32_t property, const DIPropDword* value) {
    return StateStep({22, N(self), property, value->size, value->headerSize, value->object, value->how, value->data});
}
std::uint32_t __fastcall FakeLobbyClient(std::uint32_t self, void*, VectorByValue list, std::uint32_t guid) {
    StateStep({23, N(self), list.words[0], list.words[1], N(list.words[2]), list.words[3], list.words[4],
               list.words[5], list.words[6], N(guid)},
              true);
    *static_cast<std::uint32_t*>(Ptr(self)) = scene::ThisVtableAddress();
    return self;
}
std::uint32_t __fastcall FakeEnterMenus(std::uint32_t self, void*, std::uint32_t flag) {
    return StateStep({24, N(self), flag & 0xff});  // the upper bytes: uninitialized in the original
}
std::uint32_t __fastcall FakeServerList(std::uint32_t self, void*) {
    StateStep({25, N(self)});
    return scene::SceneAt(kListOffset);
}
void __fastcall FakeThrowOutOfMemory(const char* name, const char* file, std::uint32_t line) {
    StateStep({26, Word(name), Word(file), line});
    ThrowSceneObject(throw_info::kCOutOfMemory, line);
}
std::uint32_t __fastcall FakeThrowAssertmentFailed(const char* text, const char* file, std::uint32_t line) {
    StateStep({27, Word(text), Word(file), line});
    ThrowSceneObject(throw_info::kCAssertmentFailed, line);
}
void __cdecl FakeStateExit(int code) {
    StateStep({28, static_cast<std::uint32_t>(code)});
    RaiseException(kExitException, EXCEPTION_NONCONTINUABLE, 0, nullptr);
}
int __stdcall FakeStateMessageBox(void* window, const char* text, const char* caption, std::uint32_t type) {
    StateStep({29, Word(window), Word(text), Word(caption), type});
    return 1;
}

void SetBoxImport(MessageBoxAImport value) {
    DWORD old = 0;
    VirtualProtect(&g_importMessageBoxA, sizeof(value), PAGE_READWRITE, &old);
    g_importMessageBoxA.get() = value;
    VirtualProtect(&g_importMessageBoxA, sizeof(value), old, &old);
}

// The fields of `this`: each object 0 or an existing scene object.
void SetUpThread(test::Rng& fill) {
    const std::size_t fields[] = {0x48, 0x54, 0x58, 0x5c, 0x9c, 0xa8, 0xac};
    for (std::size_t i = 0; i < std::size(fields); ++i) {
        const std::size_t object = kObjectsOffset + 0x40 * i;
        scene::Put32(object, scene::ThisVtableAddress());
        scene::Put32(object + 4, scene::SceneAt(kComOffset));
        scene::Put32(kThisOffset + fields[i], fill.Chance(1, 2) ? 0 : scene::SceneAt(object));
    }
    static const std::uint32_t kStates[] = {0, 0, 1, 1, 2};
    scene::Put32(kThisOffset + 0x44, kStates[fill.Below(5)]);
    scene::Put32(kComOffset, test::scene::Address(scene::ComVtable()));
}

// g_config's server list: a WCValOrderedVector<String> of 0..4 strings.
void SetUpServerList(test::Rng& fill) {
    const std::uint32_t count = fill.Below(5);
    VectorBase list{};
    list.vtable = vtables::kWCValOrderedVector_String;
    list.data = fill.Chance(1, 6) ? 0 : scene::SceneAt(kListDataOffset);
    list.capacity = list.data != 0 ? count + fill.Below(3) : 0;
    list.filled = list.data != 0 ? static_cast<std::int32_t>(count) : 0;
    list.length = list.filled;
    list.grow = fill.Below(8);
    std::memcpy(scene::ScenePtr(kListOffset), &list, sizeof(list));
    for (std::uint32_t i = 0; i < count; ++i) {
        scene::PutString(fill, kListDataOffset + 16 * i, kListTextOffset + 0x40 * i,
                         fill.Chance(1, 5) ? 0xFFFFFFFFu : fill.Below(30), fill.Chance(1, 4) ? 2 : 0);
    }
}

void StateCompare(test::Context& ctx, EnterStateFn ours, int cases) {
    test::ScopedJump j1(kDetectDirectX, reinterpret_cast<const void*>(&FakeCall0<1>));
    test::ScopedJump j2(kHasDirectDraw, reinterpret_cast<const void*>(&FakeFlag<2, 25>));
    test::ScopedJump j3(kHasDirectInput, reinterpret_cast<const void*>(&FakeFlag<3, 25>));
    test::ScopedJump j4(kHasDirectPlay, reinterpret_cast<const void*>(&FakeFlag<4, 3>));
    test::ScopedJump j5(kCheckWinsock, reinterpret_cast<const void*>(&FakeCall0<5>));
    test::ScopedJump j6(kWinsockWorks, reinterpret_cast<const void*>(&FakeFlag<6, 3>));
    test::ScopedJump j7(kEventQueue, reinterpret_cast<const void*>(&FakeConstruct1<7>));
    test::ScopedJump j8(kMainWindow, reinterpret_cast<const void*>(&FakeConstruct2<8>));
    test::ScopedJump j9(kWindowHandle, reinterpret_cast<const void*>(&FakeValue<9>));
    test::ScopedJump j10(kCDAudioInit, reinterpret_cast<const void*>(&FakeCall2<10>));
    test::ScopedJump j11(kDirectDraw, reinterpret_cast<const void*>(&FakeDirectDraw));
    test::ScopedJump j12(kDirectDrawExceptionCtor, reinterpret_cast<const void*>(&FakeDirectDrawException));
    test::ScopedJump j13(kDisplayWidth, reinterpret_cast<const void*>(&FakeValue<11>));
    test::ScopedJump j14(kDisplayHeight, reinterpret_cast<const void*>(&FakeValue<12>));
    test::ScopedJump j15(kDisplayBits, reinterpret_cast<const void*>(&FakeValue<13>));
    test::ScopedJump j16(kMouse, reinterpret_cast<const void*>(&FakeConstruct0<14>));
    test::ScopedJump j17(kMouseInitialize, reinterpret_cast<const void*>(&FakeCall0<15>));
    test::ScopedJump j18(kSetCooperativeLevel, reinterpret_cast<const void*>(&FakeCall2<16>));
    test::ScopedJump j19(kSetProperty, reinterpret_cast<const void*>(&FakeSetProperty));
    test::ScopedJump j20(kDIAcquire, reinterpret_cast<const void*>(&FakeCall0<17>));
    test::ScopedJump j21(kWindowSetMouse, reinterpret_cast<const void*>(&FakeCall1<18>));
    test::ScopedJump j22(kServerList, reinterpret_cast<const void*>(&FakeServerList));
    test::ScopedJump j23(kLobbyClient, reinterpret_cast<const void*>(&FakeLobbyClient));
    test::ScopedJump j24(kLobbyManager, reinterpret_cast<const void*>(&FakeConstruct1<30>));
    test::ScopedJump j25(kNetSession, reinterpret_cast<const void*>(&FakeConstruct0<31>));
    test::ScopedJump j26(kNetStartup, reinterpret_cast<const void*>(&FakeCall0<32>));
    test::ScopedJump j27(kIsLobbyConnected, reinterpret_cast<const void*>(&FakeValue<33>));
    test::ScopedJump j28(kSetValue80, reinterpret_cast<const void*>(&FakeCall1<34>));
    test::ScopedJump j29(kEnterMenus, reinterpret_cast<const void*>(&FakeEnterMenus));
    test::ScopedJump j30(kEnterGame, reinterpret_cast<const void*>(&FakeValue<35>));
    test::ScopedJump j31(kThrowOutOfMemory, reinterpret_cast<const void*>(&FakeThrowOutOfMemory));
    test::ScopedJump j32(kThrowAssertmentFailed, reinterpret_cast<const void*>(&FakeThrowAssertmentFailed));
    test::ScopedJump j33(kExit, reinterpret_cast<const void*>(&FakeStateExit));
    const MessageBoxAImport savedBox = g_importMessageBoxA.get();
    SetBoxImport(&FakeStateMessageBox);
    scene::ThisSlot(0, 1);  // deleting destructors (flags)
    scene::ThisSlot(4, 1);  // slot 1: the window's Create(title), CDirectDraw's (0)
    scene::ComSlot(4 * kComSetCooperativeLevel, 2);
    scene::ComSlot(4 * kComSetDisplayMode, 5);
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        SetUpThread(fill);
        SetUpServerList(fill);
        std::memcpy(initial, s, sizeof(initial));
        g_stateCase.seed = fill.Next32();
        g_stateCase.throwAt = fill.Chance(1, 3) ? 1 + fill.Below(40) : 0;
        g_stateCase.foreign = fill.Chance(1, 4);
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 8) ? static_cast<int>(fill.Below(8)) : -1;
        scene::Current().comResult = [](int, std::uint32_t*) { return scene::SometimesFails(scene::Current().rng); };
        scene::Current().thisResult = nullptr;
        auto* const self = reinterpret_cast<ConsoleThreadFields*>(scene::ScenePtr(kThisOffset));
        const scene::Result a = scene::Run(initial, options, [&] {
            g_stateCalls = 0;
            return Original_CConsoleThread_EnterState(self, nullptr);
        });
        const scene::Result b = scene::Run(initial, options, [&] {
            g_stateCalls = 0;
            return ours(self, nullptr);
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CConsoleThread_EnterState", i)) {
            break;
        }
    }
    scene::Current().comResult = nullptr;
    SetBoxImport(savedBox);
}

// Wrong: one more DebugLog line after a normal return.
std::uint32_t __fastcall WrongEnterState(ConsoleThreadFields* self, void* edx) {
    const std::uint32_t result = CConsoleThread_EnterState(self, edx);
    GameDebugLog(texts::kNoDirectPlay6);
    return result;
}

}  // namespace

S3RE_TEST(ConsoleEnterState_MatchOriginal) {
    StateCompare(ctx, &CConsoleThread_EnterState, 2000);
}

S3RE_TEST(ConsoleEnterState_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    StateCompare(probe, &WrongEnterState, 400);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
