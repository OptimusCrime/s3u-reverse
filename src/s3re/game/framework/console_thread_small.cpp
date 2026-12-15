// Small members of the console thread (CConsoleThread, the application
// object on WinMain's stack; vtable 0x6553fc; Dirk\Console.cpp) and two
// small helpers compiled into that file.
//
// CConsoleThread::vf06 (0x00405b00): (bool* out) ret 4 -> the dword +0x54,
//   *out = 0 (vtable slot 6).
// CConsoleThread::vf07 (0x00405b10): () -> the dword +0x94 when the state
//   +0x44 is 0, +0x8c when it is 1, else the Console.cpp assert "Invalid
//   GameState" (line 0x251; Win32::ThrowAssertmentFailed 0x6119b0 throws)
//   (vtable slot 7).
// App_DecrementIndex (0x00409e50): (n) ret 4 -> n - 1, ECX unused. Callers:
//   CConsoleThread::vf04 and CGameSetupDialog's constructor. Was
//   App_sub_409e50.
// WCValOrderedVector_String::Equals (0x00409bd0): (const std::string* a,
//   const std::string* b) ret 8 -> 1 when both have the same length and
//   characters (a's text pointer used as it is, b's null text read as the
//   static empty string 0x6553a0), else 0 (slot 2 of the vtables 0x655440
//   and 0x656d08: the vector's equality callback). Was App_sub_409bd0.
// ostream_ApplyManipulator (0x004063f0): (manipulator) ret 4 -> this: calls
//   manipulator(this) (cdecl), the inlined ostream::operator<<(ostream&
//   (*)(ostream&)) of MSVCIRT. Callers: App_sub_405e50. Was App_sub_4063f0.
// ostream_Flush (0x00406410; b2-part2, a start Ghidra missed): the flush
//   manipulator the config reader passes to ApplyManipulator: cdecl
//   (ostream&), a tail jump to MSVCIRT's ostream::flush (0x61c6db,
//   thiscall). EAX: flush's (the stream).
//
// The state handling (the console thread's subobject at +0x104 receives
// the thread messages):
// CConsoleThread::OnThreadMessage (0x00405c20; ECX = the thread + 0x104):
//   (message, wParam, lParam) ret 0xc: 0x800 -> CountStartupStep(wParam);
//   0x801 -> SetGameState(wParam, lParam != 0); other messages go to
//   Win32::CWindowedApp::OnThreadMessage 0x60f940 on the thread + 0x4c.
//   EAX: the handler's. Was App_sub_405c20.
// CConsoleThread::CountStartupStep (0x00405d90): (value) ret 4: in state 1
//   with value == +0xb8, +0xb4 counts up; when it reaches 4, +0xb0 = 1 and
//   the window +0x54 gets Lobby_sub_45ae60(1, 1). EAX: 1, or that call's.
//   Was App_sub_405d90.
// CConsoleThread::SetGameState (0x00405de0): (state, flag) ret 8: state 2
//   posts message 16 (WM_CLOSE) to the window +0x54
//   (Win32::CWindowBase::PostMessage 0x60f9b0); otherwise, coming from
//   state 1, +0xbc = 14 with the flag, else 15; then the window gets
//   Lobby_sub_45ae60(state, 0), the thread's virtual slot 5 runs, +0x44 =
//   state and slot 4 runs. EAX: the last call's. Was App_sub_405de0.
// CConsoleThread::LeaveGame (0x00405990): () +0xb0 = 0, the window gets
//   Lobby_sub_45ae60(+0x44, 0), DirectX::CGameAppDraw::Shutdown 0x5b5cb0,
//   g_graphicsDataLock (0x7a800c) and the objects +0x4c and +0x50 deleted
//   through the vtable of their +4 subobject (slot 0, flags 1) and cleared,
//   the object +0x60 destroyed (DrawData::~DrawData 0x405a50), freed (operator delete)
//   and cleared, slot 1 of the vtables at +4 of the events +0x78 and +0x64 (probably Close), then
//   Net_sub_470170 on +0x9c in a multiplayer game
//   (GameSettings::IsMultiplayer), else GameSettings::Reset. Called by
//   CConsoleThread::LeaveState. Was App_sub_405990.
// CConsoleThread::LeaveMenus (0x00405600): () DirectX::CGameAppDraw::
//   Shutdown, then the menus' shared data +0xa4 destroyed
//   (CMenuSharedData::~CMenuSharedData 0x467070), freed and cleared.
//   Called by CConsoleThread::LeaveState. Was App_sub_405600.
// CConsoleThread::EnterMenus (0x00405450): (flag) ret 4: with +0xb2 (a
//   network session) and the flag: CNetSession::ReadConnectionSettings on +0x9c; the menus'
//   shared data (operator new 0x2dc, CMenuSharedData's constructor
//   0x466dd0 with +0xa8, +0xac) into +0xa4, the menu draw thread (0x170,
//   0x492f50 with +0x48, +0x58, +0xa4, the flag dword, +0xbc, 1) into
//   +0x94, and with +0xb2 the menu net thread (0xfc, 0x45eee0 with +0x9c,
//   +0xa4, the flag dword) into +0x98, started (0x5b6130) and added to the
//   application (0x5b56e0); a null result is Win32::ThrowOutOfMemory with
//   the variable's name (Console.cpp lines 0x1c8, 0x1cc, 0x1d2); then
//   0x5b5a40 on the thread and the window's Lobby_sub_45ae60(+0x44, 1).
//   EH map 0x62f3c1 (3 states, one per block): a block whose constructor
//   throws is freed (operator delete, the funclets 0x62f3a0..0x62f3b6)
//   while the exception unwinds; ours: framework::UndoOnUnwind around each
//   constructor call (c5). Called by CConsoleThread::LeaveState. Was
//   App_sub_405450.
// CConsoleThread::EnterGame (0x00405630): () builds a game's threads:
//   +0xb4 = 1, ++(+0xb8); the two network queues (operator new 0x34,
//   CEventQueue(0x1000) 0x430780) into +0x4c and +0x50 (null:
//   ThrowOutOfMemory, lines 0x1f5 / 0x1f6, after both); the events +0x78
//   (CEvent::Create(0, 0, 1, 0)) and +0x64 (0, 0, 0, 0); the local player
//   id (GameSettings::LocalPlayerId); g_graphicsDataLock (0x14,
//   CSemaphore 0x60c770, line 0x200) created (CSemaphore::Create(0, 0, 1,
//   0)); a CNetThread (0x1278, 0x46a0d0) in a multiplayer game, else a
//   CNetBounceThread (0x4074, 0x46f4e0), into +0xa0 (line 0x20e), connected
//   (0x46a070 with +0x9c, +0x4c, +0x50, +0xb8), started and added to the
//   application (0x5b6130, 0x5b56e0); the draw thread (0x74, 0x42c2d0)
//   into +0x8c (line 0x214), set up (CDrawThread::Setup 0x42c350 with
//   +0x60, the events +0x64 and +0x78, +0x58, the byte g_7a8008, +0xb8, and
//   1 when +0xa8 is set and Lobby_sub_5dd3a0 on it returns true);
//   CGameAppDraw::Initialize 0x5b5a40; the logic thread (0x678, 0x53c5e0)
//   into +0x90 (line 0x21a), set up (CLogicThread::Setup 0x53c970 with
//   +0x48, the two queues, the local player id in the low byte of a dword
//   whose upper bytes are the second queue's block address (the original's
//   stack slot), +0x60, the events, +0xb8, +0xa8, +0xac), started and
//   added; then DebugLog "CConsoleThread: Initialisierung abgeschlossen".
//   No EH frames (see EnterMenus). Called by CConsoleThread::LeaveState. Was
//   App_sub_405630.
//
// The thread's exit and destruction (ECX = the thread's Win32::CThread part
// at +0xd8 or the part at +0xdc, as the vtables pass them):
// CConsoleThread::OnExit (0x00404b10; ECX = thread + 0xd8): the byte +0xb1
//   = 1, DirectX::CGameApp::OnExit 0x5b5530 on the thread + 0x40,
//   App_sub_40f4a0 on g_config (probably the registry write), the event
//   g_mouseTypeChanged (0x7a7c90) deleted through its +4 subobject and
//   cleared, then App_sub_407c30 on the thread.
// CConsoleThread::ForwardUnhandledException (0x0040a7f0; ECX = thread +
//   0xe8): (a, b) ret 8 -> Win32::CApplication::HandleUnhandledException
//   0x60f010 on the thread + 0xd8. Was App_sub_40a7f0.
// CConsoleThread::DestroyMembers (0x0040a860; ECX = thread + 0xdc): the
//   three Win32::CWin32Waitable members at +0xc4, +0x7c and +0x68 destroyed
//   (0x60bfe0; the events' parts), then ~CGameAppDraw 0x5b59d0 on the
//   thread + 0x4c. Was App_sub_40a860.
// CConsoleThread's scalar deleting destructor (0x0040a820; ECX = thread +
//   0xdc): (flags) ret 4 -> the thread: DestroyMembers, the jump thunk
//   0x5befd0 on the thread + 0x104 (the message target's destructor),
//   Win32::CThread::~CThread 0x60dff0 on the thread + 0xdc, operator delete
//   with bit 0 of flags. Was App_sub_40a820.

#include "game/debug_log.h"
#include "game/framework/console_thread_layout.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"
#include "game/framework/game_config_registry.h"
#include "game/replacements.h"
#include "game/graphics/draw_data_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/menus_layout.h"
#include "msvc6/host_crt_iostream.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game::ui {
std::uint32_t __fastcall CSiedlerMainWindow_SetActiveMode(std::uintptr_t self, void*, std::uint32_t mode,
                                                          std::uint32_t active);  // ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __cdecl JmpThunk_5befd0();  // ../msvc6/thunks_adjustor.cpp
}  // namespace s3re::msvc6

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6::old_ios {
Ostream* __fastcall Host_Ostream_Flush(Ostream* self, void*);  // ../msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CWindowBase_PostMessage(void* self, void* /*edx*/, std::uint32_t message,
                                                       std::uint32_t wParam,
                                                       std::uint32_t lParam);  // framework/win32_synchronize.cpp
std::uint32_t __fastcall Win32_CWindowedApp_OnThreadMessage(void* self, void* /*edx*/, std::uint32_t message,
                                                            std::uint32_t wParam,
                                                            std::uint32_t lParam);  // framework/win32_app_start.cpp
std::uint32_t __fastcall DirectX_CGameAppDraw_Shutdown(void* self, void* /*edx*/);  // framework/directx_game_app.cpp
void __fastcall DrawData_Destroy(DrawDataView* self, void*);                     // framework/console_thread_members.cpp
std::uint32_t __fastcall GameSettings_IsMultiplayer(GameSettings* self, void*);  // ui/game_settings_load.cpp
std::uint32_t __fastcall CNetSession_CloseSession(net::NetSession* self, void*);   // net/net_session_lifetime.cpp
void __fastcall GameSettings_Reset(GameSettings* self, void*);                   // ui/game_settings_lifetime.cpp
std::uint32_t __fastcall CMenuSharedData_Destroy(MenuSharedData* self, void*);   // net/menu_shared_destroy.cpp
void __fastcall CNetThreadBase_SetConnections(net::NetThreadBase* self, void*, std::uint32_t session,
                                              std::uint32_t toNetQueue, std::uint32_t fromNetQueue,
                                              std::uint32_t gameCounter);  // net/net_thread_base.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);                                // framework/win32_errors.cpp
std::uint32_t __fastcall CNetSession_ReadConnectionSettings(net::NetSession* self, void*);  // net/net_session_small.cpp
MenuSharedData* __fastcall CMenuSharedData_Construct(MenuSharedData* self, void*, std::uint32_t lobbyClient,
                                                     std::uint32_t lobbyManager);  // net/menu_shared_construct.cpp
std::uint32_t __fastcall MenusDrawThread_Construct(menus::CDrawThread* self, void*, std::uint32_t eventQueue,
                                                   std::uint32_t a2, std::uint32_t a3, std::uint32_t startInSetup,
                                                   std::uint32_t menuState,
                                                   std::uint32_t mostDerived);  // ui/menu_draw_thread_lifetime.cpp
std::uint32_t __fastcall MenuCNetThread_Construct(std::uintptr_t self, void*, std::uint32_t session,
                                                  std::uint32_t shared, std::uint32_t flag);  // net/menu_net_thread.cpp
std::uint32_t __fastcall DirectX_CGameThread_Start(void* self, void* /*edx*/);  // framework/directx_draw_thread.cpp
std::uint32_t __fastcall DirectX_CGameApp_AddThread(void* self, void* /*edx*/,
                                                    std::uint32_t thread);            // framework/directx_game_app.cpp
std::uint32_t __fastcall DirectX_CGameAppDraw_Initialize(void* self, void* /*edx*/);  // framework/directx_game_app.cpp
MessageQueue* __fastcall CEventQueue_Construct(MessageQueue* self, void*,
                                               std::uint32_t capacity);  // logic/message_queue_lifetime.cpp
std::uint32_t __fastcall Win32_CEvent_Create(void* self, void* /*edx*/, std::uint32_t security,
                                             std::uint32_t manualReset, std::uint32_t initialState,
                                             std::uint32_t name);                // framework/win32_synchronize.cpp
std::uint32_t __fastcall GameSettings_LocalPlayerId(GameSettings* self, void*);  // ui/game_settings_access.cpp
void* __fastcall Win32_CSemaphore_Construct(void* self, void* /*edx*/);          // framework/win32_app_members.cpp
std::uint32_t __fastcall Win32_CSemaphore_Create(void* self, void* /*edx*/, std::uint32_t security,
                                                 std::uint32_t initial, std::uint32_t maximum,
                                                 std::uint32_t name);            // framework/win32_synchronize.cpp
std::uint32_t __fastcall CNetThread_Construct(std::uintptr_t self, void*);       // net/net_thread_construct.cpp
std::uint32_t __fastcall CNetBounceThread_Construct(std::uint32_t self, void*);  // net/net_bounce_thread.cpp
void* __fastcall CDrawThread_Construct(void* self, void* /*edx*/);               // graphics/draw_thread_steps.cpp
std::uint32_t __fastcall LobbyClient_CLobbyClient_IsLoggedIn(lobby::LobbyClient* self, void* /*edx*/);  // net/lobby_client.cpp
std::uint32_t __fastcall CDrawThread_Setup(void* self, void* /*edx*/, void* slot, void* producer, void* frameDone,
                                           std::uint32_t drawerArg, std::uint32_t noDrawer, std::uint32_t startWParam,
                                           std::uint32_t lobby);                     // graphics/draw_thread_steps.cpp
CLogicThread* __fastcall CLogicThread_Construct(CLogicThread* self, void* /*edx*/);  // logic/logic_thread_ctor.cpp
std::uint32_t __fastcall CLogicThread_Setup(CLogicThread* self, void*, std::uint32_t a1, std::uint32_t a2,
                                            std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                            std::uint32_t a7, std::uint32_t a8, std::uint32_t a9,
                                            std::uint32_t a10);               // logic/logic_thread_members.cpp
std::uint32_t __fastcall DirectX_CGameApp_OnExit(void* self, void* /*edx*/);  // framework/directx_game_app.cpp
void __fastcall CConsoleThread_RunPatches(void* self, void*);                 // framework/console_patch_runner.cpp
void __fastcall Win32_CApplication_HandleUnhandledException(void* /*self*/, void* /*edx*/, std::uint32_t kind,
                                                            void* exception);  // framework/win32_unhandled.cpp
std::uint32_t __fastcall Win32_CWin32Waitable_Destroy(void* self, void*);      // framework/win32_thread_destructors.cpp
std::uint32_t __fastcall DirectX_CGameAppDraw_Destructor(void* self,
                                                         void* /*edx*/);  // framework/win32_app_destructors.cpp
std::uint32_t __fastcall Win32_CThread_Destroy(void* self, void*);        // framework/win32_thread_destructors.cpp

namespace {
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // Win32::ThrowAssertmentFailed (ours)
constexpr std::int32_t kInvalidGameStateLine = 0x251;
constexpr std::uint32_t kStateZero = 0;
constexpr std::uint32_t kStateOne = 1;
}  // namespace

// Purpose: A console-thread virtual returning a value of the thread and a
// "false" flag (meaning unknown).
std::uint32_t __fastcall CConsoleThread_vf06(const ConsoleThreadFields* self, void*, std::uint8_t* out) {
    *out = 0;
    return self->main_window;
}

// Purpose: A console-thread virtual returning one of two values by the
// thread's state (meaning unknown).
std::uint32_t __fastcall CConsoleThread_vf07(const ConsoleThreadFields* self, void*) {
    switch (self->game_state) {
    case kStateZero:
        return self->value94;
    case kStateOne:
        return self->value8c;
    default: {
        using ThrowFn = void(__fastcall*)(const char* expression, const char* file, std::int32_t line);
        S3RE_CALL_AS(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed, ThrowFn)(
            texts::kInvalidGameState, texts::kConsoleFile, kInvalidGameStateLine);
        return 0;  // (not reached: the assert throws)
    }
    }
}

// Purpose: Turns a one-based number into an index (n - 1).
std::int32_t __fastcall App_DecrementIndex(const void*, void*, std::int32_t n) {
    return n - 1;
}

// Purpose: The string vector's equality test (same length, same characters).
std::uint32_t __stdcall WCValOrderedVector_String_Equals(const msvc6::String* a, const msvc6::String* b) {
    const char* textB = b->ptr != nullptr ? b->ptr : g_stringNullBuffer.get();
    const std::uint32_t shorter = a->len < b->len ? a->len : b->len;
    if (std::memcmp(a->ptr, textB, shorter) != 0) {
        return 0;
    }
    return a->len == b->len ? 1 : 0;
}

// Purpose: Applies an output-stream manipulator (std::endl and the like) to
// a stream.
void* __fastcall ostream_ApplyManipulator(void* self, void*, void(__cdecl* manipulator)(void* stream)) {
    manipulator(self);
    return self;
}

namespace {

constexpr std::uintptr_t kWindowSetState = 0x0045ae60;      // Lobby_sub_45ae60 (on the main window)
constexpr std::uintptr_t kPostMessage = 0x0060f9b0;         // Win32::CWindowBase::PostMessage (verified)
constexpr std::uintptr_t kAppOnThreadMessage = 0x0060f940;  // Win32::CWindowedApp::OnThreadMessage
constexpr std::uintptr_t kAppShutdown = 0x005b5cb0;         // DirectX::CGameAppDraw::Shutdown
constexpr std::uintptr_t kDestroy405a50 = 0x00405a50;       // DrawData::~DrawData (ours, through its hook)
constexpr std::uintptr_t kMenuSharedDestroy = 0x00467070;   // CMenuSharedData::~CMenuSharedData
constexpr std::uintptr_t kNetLeave = 0x00470170;            // Net_sub_470170 (network code)
constexpr std::uintptr_t kIsMultiplayer = 0x004318d0;       // GameSettings::IsMultiplayer (ours)
constexpr std::uintptr_t kSettingsReset = 0x00433810;       // GameSettings::Reset (ours)
constexpr std::uint32_t kThreadToMessageTarget = 0x104;     // OnThreadMessage's ECX: the thread + 0x104
constexpr std::uint32_t kThreadToWindowedApp = 0x4c;        // the CWindowedApp part: the thread + 0x4c
constexpr std::uint32_t kMessageStartupStep = 0x800;
constexpr std::uint32_t kMessageSetGameState = 0x801;
constexpr std::uint32_t kStepsUntilReady = 4;
constexpr std::uint32_t kStateClosing = 2;
constexpr std::uint32_t kWmClose = 16;
constexpr std::uint32_t kValueFromStateOneWithFlag = 14;
constexpr std::uint32_t kValueFromStateOne = 15;
constexpr std::uint32_t kSlotLeaveState = 5;  // the thread's virtual slots SetGameState calls
constexpr std::uint32_t kSlotEnterState = 4;

using MemberFn0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using MemberFn1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using MemberFn2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using MemberFn3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c);

std::uintptr_t AddressOf(const void* p) {
    return reinterpret_cast<std::uintptr_t>(p);
}

std::uint32_t VirtualCall0(std::uintptr_t object, std::uint32_t slot) {
    const auto* vtable = *reinterpret_cast<const std::uintptr_t* const*>(object);
    return reinterpret_cast<MemberFn0>(vtable[slot])(object, nullptr);
}

// Deletes an object through the vtable of its subobject at +4 (slot 0, the
// scalar deleting destructor, flags 1).
void DeleteThroughSubobject4(std::uintptr_t object) {
    const std::uintptr_t subobject = object + 4;
    const auto* vtable = *reinterpret_cast<const std::uintptr_t* const*>(subobject);
    reinterpret_cast<MemberFn1>(vtable[0])(subobject, nullptr, 1);
}

}  // namespace

// Purpose: Counts the startup steps the other threads report; after four
// the main window is told the game is ready (probably).
std::uint32_t __fastcall CConsoleThread_CountStartupStep(ConsoleThreadFields* self, void*, std::uint32_t value) {
    if (self->game_state != kStateOne || value != self->step_key_b8) {
        return 1;
    }
    ++self->steps_b4;
    if (self->steps_b4 != kStepsUntilReady) {
        return 1;
    }
    self->ready_b0 = 1;
    return S3RE_CALL_AS(kWindowSetState, ui::CSiedlerMainWindow_SetActiveMode, MemberFn2)(self->main_window, nullptr, 1,
                                                                                          1);
}

// Purpose: Switches the console thread between its states (0 and 1 are
// probably the menus and the game; 2 closes the window).
std::uint32_t __fastcall CConsoleThread_SetGameState(ConsoleThreadFields* self, void*, std::uint32_t state,
                                                     std::uint32_t flag) {
    if (state == kStateClosing) {
        return S3RE_CALL_AS(kPostMessage, Win32_CWindowBase_PostMessage, MemberFn3)(self->main_window, nullptr,
                                                                                    kWmClose, 0, 0);
    }
    if (self->game_state == kStateOne) {
        self->value_bc = (flag & 0xff) != 0 ? kValueFromStateOneWithFlag : kValueFromStateOne;
    }
    S3RE_CALL_AS(kWindowSetState, ui::CSiedlerMainWindow_SetActiveMode, MemberFn2)(self->main_window, nullptr, state,
                                                                                   0);
    VirtualCall0(AddressOf(self), kSlotLeaveState);
    self->game_state = state;
    return VirtualCall0(AddressOf(self), kSlotEnterState);
}

// Purpose: The console thread's handler of its thread messages (startup
// steps and state changes; the rest goes to the application base class).
std::uint32_t __fastcall CConsoleThread_OnThreadMessage(std::uintptr_t target, void*, std::uint32_t message,
                                                        std::uint32_t wParam, std::uint32_t lParam) {
    using CountStepFn = std::uint32_t(__fastcall*)(ConsoleThreadFields* self, void* edx, std::uint32_t value);
    using SetStateFn = std::uint32_t(__fastcall*)(ConsoleThreadFields* self, void* edx, std::uint32_t state,
                                                  std::uint32_t flag);
    [[maybe_unused]] constexpr std::uintptr_t kCountStartupStep = 0x00405d90;  // ours, through its hook
    [[maybe_unused]] constexpr std::uintptr_t kSetGameState = 0x00405de0;      // ours, through its hook
    auto* thread = reinterpret_cast<ConsoleThreadFields*>(target - kThreadToMessageTarget);
    if (message == kMessageStartupStep) {
        return S3RE_CALL_AS(kCountStartupStep, CConsoleThread_CountStartupStep, CountStepFn)(thread, nullptr, wParam);
    }
    if (message == kMessageSetGameState) {
        // 0x405c49: `setne dl` on the loaded lParam, then the whole EDX is
        // pushed (the callee reads only the low byte).
        const std::uint32_t flag = (lParam & 0xffffff00u) | (lParam != 0 ? 1u : 0u);
        return S3RE_CALL_AS(kSetGameState, CConsoleThread_SetGameState, SetStateFn)(thread, nullptr, wParam, flag);
    }
    return S3RE_CALL_AS(kAppOnThreadMessage, Win32_CWindowedApp_OnThreadMessage, MemberFn3)(
        AddressOf(thread) + kThreadToWindowedApp, nullptr, message, wParam, lParam);
}

// Purpose: Tears down what a running game needed when the console thread
// leaves the game (threads, graphics lock, game objects; resets the game
// setup of a single-player game).
void __fastcall CConsoleThread_LeaveGame(ConsoleThreadFields* self, void*) {
    self->ready_b0 = 0;
    S3RE_CALL_AS(kWindowSetState, ui::CSiedlerMainWindow_SetActiveMode, MemberFn2)(self->main_window, nullptr,
                                                                                   self->game_state, 0);
    S3RE_CALL_AS(kAppShutdown, DirectX_CGameAppDraw_Shutdown, MemberFn0)(AddressOf(self), nullptr);
    void*& graphicsLock = g_graphicsDataLock.get();
    if (graphicsLock != nullptr) {
        DeleteThroughSubobject4(reinterpret_cast<std::uintptr_t>(graphicsLock));
    }
    graphicsLock = nullptr;
    if (self->object4c != 0) {
        DeleteThroughSubobject4(self->object4c);
    }
    self->object4c = 0;
    if (self->object50 != 0) {
        DeleteThroughSubobject4(self->object50);
    }
    self->object50 = 0;
    if (self->object60 != 0) {
        S3RE_CALL_AS(kDestroy405a50, DrawData_Destroy, MemberFn0)(self->object60, nullptr);
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(self->object60)));
    }
    self->object60 = 0;
    VirtualCall0(AddressOf(&self->event78.vtable), 1);
    VirtualCall0(AddressOf(&self->event64.vtable), 1);
    const std::uintptr_t settings = g_gameSettings.address();
    if ((S3RE_CALL_AS(kIsMultiplayer, GameSettings_IsMultiplayer, MemberFn0)(settings, nullptr) & 0xff) != 0) {
        S3RE_CALL_AS(kNetLeave, CNetSession_CloseSession, MemberFn0)(self->net_session, nullptr);
    } else {
        S3RE_CALL_AS(kSettingsReset, GameSettings_Reset, MemberFn0)(settings, nullptr);
    }
}

// Purpose: Tears down the menus when the console thread leaves them.
void __fastcall CConsoleThread_LeaveMenus(ConsoleThreadFields* self, void*) {
    S3RE_CALL_AS(kAppShutdown, DirectX_CGameAppDraw_Shutdown, MemberFn0)(AddressOf(self), nullptr);
    if (self->menu_shared != 0) {
        S3RE_CALL_AS(kMenuSharedDestroy, CMenuSharedData_Destroy, MemberFn0)(self->menu_shared, nullptr);
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(self->menu_shared)));
    }
    self->menu_shared = 0;
}

namespace {

constexpr std::uintptr_t kNetMenusEntered = 0x004700e0;     // CNetSession::ReadConnectionSettings (network code)
constexpr std::uintptr_t kMenuSharedConstruct = 0x00466dd0;  // CMenuSharedData::CMenuSharedData
constexpr std::uintptr_t kMenuDrawConstruct = 0x00492f50;    // the menu draw thread's constructor
constexpr std::uintptr_t kMenuNetConstruct = 0x0045eee0;     // the menu net thread's constructor
constexpr std::uintptr_t kThreadStart = 0x005b6130;          // starts a game thread
constexpr std::uintptr_t kAppAddThread = 0x005b56e0;         // adds a thread to the application
constexpr std::uintptr_t kAppMenusStarted = 0x005b5a40;      // DirectX::CGameAppDraw member
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;     // Win32::ThrowOutOfMemory (never returns)
constexpr std::uint32_t kMenuSharedBytes = 0x2dc;
constexpr std::uint32_t kMenuDrawBytes = 0x170;
constexpr std::uint32_t kMenuNetBytes = 0xfc;
constexpr std::int32_t kMenuSharedLine = 0x1c8;
constexpr std::int32_t kMenuDrawLine = 0x1cc;
constexpr std::int32_t kMenuNetLine = 0x1d2;

using MemberFn6 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c, std::uint32_t d, std::uint32_t e, std::uint32_t f);

void ThrowOutOfMemory(const GameText& name, std::int32_t line) {
    using ThrowFn = void(__fastcall*)(const char* name, const char* file, std::int32_t line);
    S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, ThrowFn)(name.c_str(), texts::kConsoleFile.c_str(), line);
}

std::uintptr_t NewBlock(std::uint32_t bytes) {
    return reinterpret_cast<std::uintptr_t>(msvc6::GameOperatorNew(bytes));
}

// `new T(...)` of EnterMenus: a block of `bytes`, constructed by
// `construct(block)` unless the allocation failed (0 then); while an
// exception from the constructor unwinds, the block is freed again (EH
// states 0 / 1 / 2 of 0x405450, map 0x62f3c1).
template <typename Construct>
std::uintptr_t NewConstructed(std::uint32_t bytes, Construct construct) {
    const std::uintptr_t block = NewBlock(bytes);
    if (block == 0) {
        return 0;
    }
    std::uintptr_t result = 0;
    framework::UndoOnUnwind([&] { result = construct(block); },
                            [&] { msvc6::GameOperatorDelete(reinterpret_cast<void*>(block)); });
    return result;
}

}  // namespace

// Purpose: Builds the menus when the console thread enters them: the menus'
// shared data, the menu draw thread and, in a network session, the menu
// net thread.
void __fastcall CConsoleThread_EnterMenus(ConsoleThreadFields* self, void*, std::uint32_t flag) {
    if (self->network_b2 != 0 && (flag & 0xff) != 0) {
        S3RE_CALL_AS(kNetMenusEntered, CNetSession_ReadConnectionSettings, MemberFn0)(self->net_session, nullptr);
    }
    self->menu_shared = NewConstructed(kMenuSharedBytes, [&](std::uintptr_t block) {
        return S3RE_CALL_AS(kMenuSharedConstruct, CMenuSharedData_Construct, MemberFn2)(block, nullptr, self->lobby,
                                                                                        self->lobby_manager);
    });
    if (self->menu_shared == 0) {
        ThrowOutOfMemory(texts::kLpMenuSharedData, kMenuSharedLine);
    }
    self->value94 = NewConstructed(kMenuDrawBytes, [&](std::uintptr_t block) {
        return S3RE_CALL_AS(kMenuDrawConstruct, MenusDrawThread_Construct, MemberFn6)(
            block, nullptr, self->console_queue, self->direct_draw, self->menu_shared, flag, self->value_bc, 1);
    });
    if (self->value94 == 0) {
        ThrowOutOfMemory(texts::kLpMenuDrawThread, kMenuDrawLine);
    }
    if (self->network_b2 != 0) {
        self->menu_net = NewConstructed(kMenuNetBytes, [&](std::uintptr_t block) {
            return S3RE_CALL_AS(kMenuNetConstruct, MenuCNetThread_Construct, MemberFn3)(
                block, nullptr, self->net_session, self->menu_shared, flag);
        });
        if (self->menu_net == 0) {
            ThrowOutOfMemory(texts::kLpMenuNetThread, kMenuNetLine);
        }
        S3RE_CALL_AS(kThreadStart, DirectX_CGameThread_Start, MemberFn0)(self->menu_net, nullptr);
        S3RE_CALL_AS(kAppAddThread, DirectX_CGameApp_AddThread, MemberFn1)(AddressOf(self), nullptr, self->menu_net);
    }
    S3RE_CALL_AS(kAppMenusStarted, DirectX_CGameAppDraw_Initialize, MemberFn0)(AddressOf(self), nullptr);
    S3RE_CALL_AS(kWindowSetState, ui::CSiedlerMainWindow_SetActiveMode, MemberFn2)(self->main_window, nullptr,
                                                                                   self->game_state, 1);
}

namespace {

constexpr std::uintptr_t kEventQueueConstruct = 0x00430780;  // CEventQueue::CEventQueue(size)
constexpr std::uintptr_t kEventCreate = 0x0060c530;          // Win32::CEvent::Create (verified)
constexpr std::uintptr_t kLocalPlayerId = 0x00434cb0;        // GameSettings::LocalPlayerId (ours)
constexpr std::uintptr_t kSemaphoreConstruct = 0x0060c770;   // Win32::CSemaphore::CSemaphore (verified)
constexpr std::uintptr_t kSemaphoreCreate = 0x0060c7a0;      // Win32::CSemaphore::Create (verified)
constexpr std::uintptr_t kNetThreadConstruct = 0x0046a0d0;   // CNetThread::CNetThread
constexpr std::uintptr_t kBounceThreadConstruct = 0x0046f4e0;  // CNetBounceThread::CNetBounceThread
constexpr std::uintptr_t kNetSetConnections = 0x0046a070;    // CNetThreadBase::SetConnections
constexpr std::uintptr_t kDrawThreadConstruct = 0x0042c2d0;  // CDrawThread::CDrawThread (verified)
constexpr std::uintptr_t kLobbyQuery = 0x005dd3a0;           // Lobby_sub_5dd3a0 (on +0xa8)
constexpr std::uintptr_t kDrawThreadSetup = 0x0042c350;      // CDrawThread::Setup (verified)
constexpr std::uintptr_t kLogicThreadConstruct = 0x0053c5e0;  // CLogicThread::CLogicThread
constexpr std::uintptr_t kLogicThreadSetup = 0x0053c970;     // CLogicThread::Setup (verified)
constexpr std::uint32_t kQueueBytes = 0x34;
constexpr std::uint32_t kQueueSize = 0x1000;
constexpr std::uint32_t kSemaphoreBytes = 0x14;
constexpr std::uint32_t kNetThreadBytes = 0x1278;
constexpr std::uint32_t kBounceThreadBytes = 0x4074;
constexpr std::uint32_t kDrawThreadBytes = 0x74;
constexpr std::uint32_t kLogicThreadBytes = 0x678;
constexpr std::int32_t kToQueueLine = 0x1f5;
constexpr std::int32_t kFromQueueLine = 0x1f6;
constexpr std::int32_t kGraphicsLockLine = 0x200;
constexpr std::int32_t kNetThreadLine = 0x20e;
constexpr std::int32_t kDrawThreadLine = 0x214;
constexpr std::int32_t kLogicThreadLine = 0x21a;

using MemberFn4 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c, std::uint32_t d);
using MemberFn7 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c, std::uint32_t d, std::uint32_t e, std::uint32_t f,
                                             std::uint32_t g);
using MemberFn10 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                              std::uint32_t c, std::uint32_t d, std::uint32_t e, std::uint32_t f,
                                              std::uint32_t g, std::uint32_t h, std::uint32_t i, std::uint32_t j);

// A block from operator new, constructed by `construct` unless null.
template <typename Construct>
std::uint32_t NewObject(std::uint32_t bytes, Construct construct) {
    const std::uintptr_t block = NewBlock(bytes);
    return block != 0 ? construct(block) : 0;
}

void StartAndAdd(ConsoleThreadFields* self, std::uint32_t thread) {
    S3RE_CALL_AS(kThreadStart, DirectX_CGameThread_Start, MemberFn0)(thread, nullptr);
    S3RE_CALL_AS(kAppAddThread, DirectX_CGameApp_AddThread, MemberFn1)(AddressOf(self), nullptr, thread);
}

}  // namespace

// Purpose: Builds the threads of a game when the console thread enters it:
// the network queues, the events, the graphics lock, the network (or
// single-player echo) thread, the draw thread and the logic thread.
void __fastcall CConsoleThread_EnterGame(ConsoleThreadFields* self, void*) {
    self->steps_b4 = 1;
    ++self->step_key_b8;
    std::uintptr_t fromQueueBlock = 0;
    auto makeQueue = [](std::uintptr_t block) {
        return S3RE_CALL_AS(kEventQueueConstruct, CEventQueue_Construct, MemberFn1)(block, nullptr, kQueueSize);
    };
    self->object4c = NewObject(kQueueBytes, makeQueue);
    fromQueueBlock = NewBlock(kQueueBytes);
    self->object50 = fromQueueBlock != 0 ? makeQueue(fromQueueBlock) : 0;
    if (self->object4c == 0) {
        ThrowOutOfMemory(texts::kLpNetToQueue, kToQueueLine);
    }
    if (self->object50 == 0) {
        ThrowOutOfMemory(texts::kLpNetFromQueue, kFromQueueLine);
    }
    const std::uintptr_t drawRequestEvent = AddressOf(&self->event78);
    const std::uintptr_t drawEvent = AddressOf(&self->event64);
    S3RE_CALL_AS(kEventCreate, Win32_CEvent_Create, MemberFn4)(drawRequestEvent, nullptr, 0, 0, 1, 0);
    S3RE_CALL_AS(kEventCreate, Win32_CEvent_Create, MemberFn4)(drawEvent, nullptr, 0, 0, 0, 0);
    const std::uint32_t localPlayer =
        S3RE_CALL_AS(kLocalPlayerId, GameSettings_LocalPlayerId, MemberFn0)(g_gameSettings.address(), nullptr) & 0xff;
    void*& graphicsLock = g_graphicsDataLock.get();
    graphicsLock = reinterpret_cast<void*>(static_cast<std::uintptr_t>(NewObject(kSemaphoreBytes, [](std::uintptr_t b) {
        return S3RE_CALL_AS(kSemaphoreConstruct, Win32_CSemaphore_Construct, MemberFn0)(b, nullptr);
    })));
    if (graphicsLock == nullptr) {
        ThrowOutOfMemory(texts::kGraphicsDataLockName, kGraphicsLockLine);
    }
    S3RE_CALL_AS(kSemaphoreCreate, Win32_CSemaphore_Create, MemberFn4)(reinterpret_cast<std::uintptr_t>(graphicsLock),
                                                                       nullptr, 0, 0, 1, 0);
    const bool multiplayer =
        (S3RE_CALL_AS(kIsMultiplayer, GameSettings_IsMultiplayer, MemberFn0)(g_gameSettings.address(), nullptr) &
         0xff) != 0;
    if (multiplayer) {
        self->net_a0 = NewObject(kNetThreadBytes, [](std::uintptr_t b) {
            return S3RE_CALL_AS(kNetThreadConstruct, CNetThread_Construct, MemberFn0)(b, nullptr);
        });
    } else {
        self->net_a0 = NewObject(kBounceThreadBytes, [](std::uintptr_t b) {
            return S3RE_CALL_AS(kBounceThreadConstruct, CNetBounceThread_Construct, MemberFn0)(b, nullptr);
        });
    }
    if (self->net_a0 == 0) {
        ThrowOutOfMemory(texts::kLpNetThread, kNetThreadLine);
    }
    S3RE_CALL_AS(kNetSetConnections, CNetThreadBase_SetConnections, MemberFn4)(
        self->net_a0, nullptr, self->net_session, self->object4c, self->object50, self->step_key_b8);
    StartAndAdd(self, self->net_a0);
    self->value8c = NewObject(kDrawThreadBytes, [](std::uintptr_t b) {
        return S3RE_CALL_AS(kDrawThreadConstruct, CDrawThread_Construct, MemberFn0)(b, nullptr);
    });
    if (self->value8c == 0) {
        ThrowOutOfMemory(texts::kLpDrawThread, kDrawThreadLine);
    }
    const bool lobby =
        self->lobby != 0 &&
        (S3RE_CALL_AS(kLobbyQuery, LobbyClient_CLobbyClient_IsLoggedIn, MemberFn0)(self->lobby, nullptr) & 0xff) != 0;
    const std::uintptr_t drawSlot = AddressOf(&self->object60);
    S3RE_CALL_AS(kDrawThreadSetup, CDrawThread_Setup, MemberFn7)(
        self->value8c, nullptr, static_cast<std::uint32_t>(drawSlot), static_cast<std::uint32_t>(drawEvent),
        static_cast<std::uint32_t>(drawRequestEvent), self->direct_draw, g_drawSetupByte.get(), self->step_key_b8,
        lobby ? 1 : 0);
    S3RE_CALL_AS(kAppMenusStarted, DirectX_CGameAppDraw_Initialize, MemberFn0)(AddressOf(self), nullptr);
    self->logic_90 = NewObject(kLogicThreadBytes, [](std::uintptr_t b) {
        return S3RE_CALL_AS(kLogicThreadConstruct, CLogicThread_Construct, MemberFn0)(b, nullptr);
    });
    if (self->logic_90 == 0) {
        ThrowOutOfMemory(texts::kLpLogicThread, kLogicThreadLine);
    }
    // 0x40592d: the original passes the stack slot that held the second
    // queue's block address with the local player id written over its low
    // byte (CLogicThread::Setup keeps the byte).
    const std::uint32_t localPlayerSlot = (static_cast<std::uint32_t>(fromQueueBlock) & 0xffffff00u) | localPlayer;
    S3RE_CALL_AS(kLogicThreadSetup, CLogicThread_Setup, MemberFn10)(
        self->logic_90, nullptr, self->console_queue, self->object4c, self->object50, localPlayerSlot,
        static_cast<std::uint32_t>(drawSlot), static_cast<std::uint32_t>(drawEvent),
        static_cast<std::uint32_t>(drawRequestEvent), self->step_key_b8, self->lobby, self->lobby_manager);
    StartAndAdd(self, self->logic_90);
    GameDebugLog(texts::kConsoleInitDone);
}

using EnterGameFn = void(__fastcall*)(ConsoleThreadFields* self, void* edx);
S3RE_HOOK(0x00405630, CConsoleThread_EnterGame, EnterGameFn, Original_CConsoleThread_EnterGame,
          CConsoleThread_EnterGame);

namespace {

constexpr std::uintptr_t kGameAppOnExit = 0x005b5530;         // DirectX::CGameApp::OnExit
constexpr std::uintptr_t kConfigOnExit = 0x0040f4a0;          // App_sub_40f4a0 (on g_config)
constexpr std::uintptr_t kConsoleOnExitTail = 0x00407c30;     // App_sub_407c30 (on the thread)
constexpr std::uintptr_t kHandleUnhandled = 0x0060f010;       // Win32::CApplication::HandleUnhandledException
constexpr std::uintptr_t kWaitableDestroy = 0x0060bfe0;       // Win32::CWin32Waitable::~CWin32Waitable (verified)
constexpr std::uintptr_t kGameAppDrawDestroy = 0x005b59d0;    // DirectX::CGameAppDraw::~CGameAppDraw
constexpr std::uintptr_t kMessageTargetDestroy = 0x005befd0;  // JmpThunk_5befd0
constexpr std::uintptr_t kThreadDestroy = 0x0060dff0;         // Win32::CThread::~CThread (verified)
constexpr std::uint32_t kOnExitPart = 0xd8;    // OnExit's ECX: the thread + 0xd8
constexpr std::uint32_t kForwardPart = 0xe8;   // ForwardUnhandledException's ECX: the thread + 0xe8
constexpr std::uint32_t kMembersPart = 0xdc;   // DestroyMembers' ECX: the thread + 0xdc
constexpr std::uint32_t kGameAppPart = 0x40;   // the DirectX::CGameApp part
constexpr std::uint32_t kGameAppDrawPart = 0x4c;
constexpr std::uint32_t kWaitableC4 = 0xc4;
constexpr std::uint32_t kMessageTargetPart = 0x104;

ConsoleThreadFields* ThreadFrom(std::uintptr_t part, std::uint32_t offset) {
    return reinterpret_cast<ConsoleThreadFields*>(part - offset);
}

}  // namespace

// Purpose: The console thread's exit: stops the application, saves the
// configuration (probably) and frees the mouse event.
void __fastcall CConsoleThread_OnExit(std::uintptr_t part, void*) {
    ConsoleThreadFields* self = ThreadFrom(part, kOnExitPart);
    self->exiting_b1 = 1;
    S3RE_CALL_AS(kGameAppOnExit, DirectX_CGameApp_OnExit, MemberFn0)(AddressOf(self) + kGameAppPart, nullptr);
    S3RE_CALL_AS(kConfigOnExit, config_registry::GameConfig_WriteSettings, MemberFn0)(g_config.address(), nullptr);
    void*& mouseEvent = g_mouseTypeChanged.get();
    if (mouseEvent != nullptr) {
        DeleteThroughSubobject4(reinterpret_cast<std::uintptr_t>(mouseEvent));
    }
    mouseEvent = nullptr;
    S3RE_CALL_AS(kConsoleOnExitTail, CConsoleThread_RunPatches, MemberFn0)(AddressOf(self), nullptr);
}

// Purpose: Passes an exception nobody caught on to the application's
// handler.
std::uint32_t __fastcall CConsoleThread_ForwardUnhandledException(std::uintptr_t part, void*, std::uint32_t a,
                                                                  std::uint32_t b) {
    ConsoleThreadFields* self = ThreadFrom(part, kForwardPart);
    return S3RE_CALL_AS(kHandleUnhandled, Win32_CApplication_HandleUnhandledException, MemberFn2)(
        AddressOf(self) + kOnExitPart, nullptr, a, b);
}

// Purpose: Destroys the console thread's members (the events and the
// application base).
void __fastcall CConsoleThread_DestroyMembers(std::uintptr_t part, void*) {
    ConsoleThreadFields* self = ThreadFrom(part, kMembersPart);
    S3RE_CALL_AS(kWaitableDestroy, Win32_CWin32Waitable_Destroy, MemberFn0)(AddressOf(self) + kWaitableC4, nullptr);
    S3RE_CALL_AS(kWaitableDestroy, Win32_CWin32Waitable_Destroy, MemberFn0)(AddressOf(&self->event78.vtable), nullptr);
    S3RE_CALL_AS(kWaitableDestroy, Win32_CWin32Waitable_Destroy, MemberFn0)(AddressOf(&self->event64.vtable), nullptr);
    S3RE_CALL_AS(kGameAppDrawDestroy, DirectX_CGameAppDraw_Destructor, MemberFn0)(AddressOf(self) + kGameAppDrawPart,
                                                                                  nullptr);
}

// Purpose: Destroys the console thread and frees it when asked.
ConsoleThreadFields* __fastcall CConsoleThread_ScalarDeletingDestructor(std::uintptr_t part, void*,
                                                                        std::uint32_t flags) {
    using DestroyMembersFn = void(__fastcall*)(std::uintptr_t part, void* edx);
    [[maybe_unused]] constexpr std::uintptr_t kDestroyMembers = 0x0040a860;  // ours, through its hook
    ConsoleThreadFields* self = ThreadFrom(part, kMembersPart);
    S3RE_CALL_AS(kDestroyMembers, CConsoleThread_DestroyMembers, DestroyMembersFn)(part, nullptr);
    S3RE_CALL_AS(kMessageTargetDestroy, msvc6::JmpThunk_5befd0, MemberFn0)(AddressOf(self) + kMessageTargetPart,
                                                                           nullptr);
    S3RE_CALL_AS(kThreadDestroy, Win32_CThread_Destroy, MemberFn0)(part, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

using PartFn = void(__fastcall*)(std::uintptr_t part, void* edx);
using ForwardFn = std::uint32_t(__fastcall*)(std::uintptr_t part, void* edx, std::uint32_t a, std::uint32_t b);
using DeletingFn = ConsoleThreadFields*(__fastcall*)(std::uintptr_t part, void* edx, std::uint32_t flags);
S3RE_HOOK(0x00404b10, CConsoleThread_OnExit, PartFn, Original_CConsoleThread_OnExit, CConsoleThread_OnExit);
S3RE_HOOK(0x0040a7f0, CConsoleThread_ForwardUnhandledException, ForwardFn,
          Original_CConsoleThread_ForwardUnhandledException, CConsoleThread_ForwardUnhandledException);
S3RE_HOOK(0x0040a860, CConsoleThread_DestroyMembers, PartFn, Original_CConsoleThread_DestroyMembers,
          CConsoleThread_DestroyMembers);
S3RE_HOOK(0x0040a820, CConsoleThread_ScalarDeletingDestructor, DeletingFn,
          Original_CConsoleThread_ScalarDeletingDestructor, CConsoleThread_ScalarDeletingDestructor);

using EnterMenusFn = void(__fastcall*)(ConsoleThreadFields* self, void* edx, std::uint32_t flag);
S3RE_HOOK(0x00405450, CConsoleThread_EnterMenus, EnterMenusFn, Original_CConsoleThread_EnterMenus,
          CConsoleThread_EnterMenus);

using CountStepHookFn = std::uint32_t(__fastcall*)(ConsoleThreadFields* self, void* edx, std::uint32_t value);
using SetStateHookFn = std::uint32_t(__fastcall*)(ConsoleThreadFields* self, void* edx, std::uint32_t state,
                                                  std::uint32_t flag);
using OnMessageFn = std::uint32_t(__fastcall*)(std::uintptr_t target, void* edx, std::uint32_t message,
                                               std::uint32_t wParam, std::uint32_t lParam);
using LeaveFn = void(__fastcall*)(ConsoleThreadFields* self, void* edx);
S3RE_HOOK(0x00405d90, CConsoleThread_CountStartupStep, CountStepHookFn, Original_CConsoleThread_CountStartupStep,
          CConsoleThread_CountStartupStep);
S3RE_HOOK(0x00405de0, CConsoleThread_SetGameState, SetStateHookFn, Original_CConsoleThread_SetGameState,
          CConsoleThread_SetGameState);
S3RE_HOOK(0x00405c20, CConsoleThread_OnThreadMessage, OnMessageFn, Original_CConsoleThread_OnThreadMessage,
          CConsoleThread_OnThreadMessage);
S3RE_HOOK(0x00405990, CConsoleThread_LeaveGame, LeaveFn, Original_CConsoleThread_LeaveGame,
          CConsoleThread_LeaveGame);
S3RE_HOOK(0x00405600, CConsoleThread_LeaveMenus, LeaveFn, Original_CConsoleThread_LeaveMenus,
          CConsoleThread_LeaveMenus);

using Vf06Fn = std::uint32_t(__fastcall*)(const ConsoleThreadFields* self, void* edx, std::uint8_t* out);
using Vf07Fn = std::uint32_t(__fastcall*)(const ConsoleThreadFields* self, void* edx);
using DecrementFn = std::int32_t(__fastcall*)(const void* self, void* edx, std::int32_t n);
using EqualsFn = std::uint32_t(__stdcall*)(const msvc6::String* a, const msvc6::String* b);
using ManipulatorFn = void(__cdecl*)(void* stream);
using ApplyFn = void*(__fastcall*)(void* self, void* edx, ManipulatorFn manipulator);
S3RE_HOOK(0x00405b00, CConsoleThread_vf06, Vf06Fn, Original_CConsoleThread_vf06, CConsoleThread_vf06);
S3RE_HOOK(0x00405b10, CConsoleThread_vf07, Vf07Fn, Original_CConsoleThread_vf07, CConsoleThread_vf07);
S3RE_HOOK(0x00409e50, App_DecrementIndex, DecrementFn, Original_App_DecrementIndex, App_DecrementIndex);
S3RE_HOOK(0x00409bd0, WCValOrderedVector_String_Equals, EqualsFn, Original_WCValOrderedVector_String_Equals,
          WCValOrderedVector_String_Equals);
S3RE_HOOK(0x004063f0, ostream_ApplyManipulator, ApplyFn, Original_ostream_ApplyManipulator,
          ostream_ApplyManipulator);

namespace {
constexpr std::uintptr_t kOstreamFlush = 0x0061c6db;  // MSVCIRT ostream::flush (platform)
using FlushFn = void*(__fastcall*)(void* self, void* edx);
}  // namespace

// Purpose: The flush manipulator (`stream << flush`): writes out what the
// stream has buffered.
void* __cdecl ostream_Flush(void* stream) {
    return S3RE_CALL_AS(kOstreamFlush, msvc6::old_ios::Host_Ostream_Flush, FlushFn)(stream, nullptr);
}

using StreamFn = void*(__cdecl*)(void* stream);
S3RE_HOOK(0x00406410, ostream_Flush, StreamFn, Original_ostream_Flush, ostream_Flush);

namespace {

void* g_manipulated = nullptr;
std::uint32_t g_manipulations = 0;

void __cdecl RecordManipulator(void* stream) {
    g_manipulated = stream;
    ++g_manipulations;
}

// ostream::flush replaced by a recorder for the flush manipulator's test.
std::vector<void*> g_flushed;
void* __fastcall RecordFlush(void* self, void*) {
    g_flushed.push_back(self);
    return static_cast<std::uint8_t*>(self) + 4;
}

// Runs the flush manipulator on random stream addresses; true when the
// original and `candidate` return the same and flush the same streams.
bool SameFlush(test::Context& ctx, StreamFn candidate, int cases) {
    test::ScopedJump jump(kOstreamFlush, reinterpret_cast<const void*>(&RecordFlush));
    for (int i = 0; i < cases; ++i) {
        void* const stream = reinterpret_cast<void*>(static_cast<std::uintptr_t>(ctx.rng().Next32()));
        g_flushed.clear();
        void* const a = Original_ostream_Flush(stream);
        const std::vector<void*> flushedA = g_flushed;
        g_flushed.clear();
        void* const b = candidate(stream);
        if (a != b || flushedA != g_flushed) {
            return false;
        }
    }
    return true;
}

// Wrong: returns the stream without flushing it.
void* __cdecl WrongFlush(void* stream) { return stream; }

std::string RandomText(test::Rng& rng) {
    std::string text(rng.Below(6), 'a');
    for (char& c : text) {
        c = static_cast<char>('a' + rng.Below(3));
    }
    return text;
}

// Wrong: compares only the lengths.
std::uint32_t __stdcall WrongEquals(const msvc6::String* a, const msvc6::String* b) {
    return a->len == b->len ? 1 : 0;
}

int CountEqualsDifferences(test::Context& ctx, EqualsFn candidate, int cases) {
    int differences = 0;
    for (int i = 0; i < cases; ++i) {
        const std::string ta = RandomText(ctx.rng());
        const std::string tb = ctx.rng().Chance(1, 3) ? ta : RandomText(ctx.rng());
        msvc6::String a;
        msvc6::String b;
        msvc6::String_FromChars(&a, nullptr, ta.c_str(), static_cast<std::uint32_t>(ta.size()));
        if (tb.empty() && ctx.rng().Chance(1, 2)) {
            msvc6::detail::Clear(&b);
        } else {
            msvc6::String_FromChars(&b, nullptr, tb.c_str(), static_cast<std::uint32_t>(tb.size()));
        }
        if ((Original_WCValOrderedVector_String_Equals(&a, &b) & 0xff) != (candidate(&a, &b) & 0xff)) {
            ++differences;
        }
        msvc6::String_Destroy(&a, nullptr);
        msvc6::String_Destroy(&b, nullptr);
    }
    return differences;
}

}  // namespace

S3RE_TEST(ConsoleThreadSmall_MatchOriginal) {
    for (int i = 0; i < 500; ++i) {
        ConsoleThreadFields fields;
        ctx.rng().Fill(&fields, sizeof(fields));
        fields.game_state = ctx.rng().Below(2);
        std::uint8_t outA = 0x5a;
        std::uint8_t outB = 0x5a;
        const std::int32_t n = static_cast<std::int32_t>(ctx.rng().Next32());
        if (!S3RE_EXPECT_EQ(Original_CConsoleThread_vf06(&fields, nullptr, &outA),
                            CConsoleThread_vf06(&fields, nullptr, &outB)) ||
            !S3RE_EXPECT_EQ(outA, outB) ||
            !S3RE_EXPECT_EQ(Original_CConsoleThread_vf07(&fields, nullptr), CConsoleThread_vf07(&fields, nullptr)) ||
            !S3RE_EXPECT_EQ(Original_App_DecrementIndex(nullptr, nullptr, n), App_DecrementIndex(nullptr, nullptr, n))) {
            return;
        }
    }
    S3RE_EXPECT_EQ(0, CountEqualsDifferences(ctx, &WCValOrderedVector_String_Equals, 3000));
    std::uint8_t stream[16] = {};
    g_manipulations = 0;
    S3RE_EXPECT(Original_ostream_ApplyManipulator(stream, nullptr, &RecordManipulator) == stream);
    S3RE_EXPECT(ostream_ApplyManipulator(stream, nullptr, &RecordManipulator) == stream);
    S3RE_EXPECT(g_manipulations == 2 && g_manipulated == stream);
    S3RE_EXPECT(SameFlush(ctx, &ostream_Flush, 200));
}

namespace {

// The state handling on a fake console thread: a buffer whose vtable,
// embedded objects (+0x68, +0x7c) and deletable objects (+0x4c, +0x50 and
// g_graphicsDataLock, through their +4 subobject) point at recording fake
// vtables; the callees (the window's 45ae60, PostMessage, the base class's
// OnThreadMessage, Shutdown, 405a50, ~CMenuSharedData, Net_sub_470170,
// IsMultiplayer, Reset) are recording stubs and operator delete records
// instead of freeing. Compared: the buffer (fake pointers made relative),
// EAX, the stub calls and the fake vtable calls in order.
constexpr std::size_t kFakeThreadBytes = 0x200;
constexpr std::size_t kFakeHeap = 0x180;  // the fake operator new's blocks (0x10 each)
std::vector<std::uint32_t>* g_stateLog = nullptr;
std::uintptr_t g_stateBase = 0;

std::uint32_t Rel(std::uintptr_t p) {
    return static_cast<std::uint32_t>(p - g_stateBase);
}

template <std::uint32_t Tag>
std::uint32_t __fastcall FakeSlot0(std::uintptr_t self, void*) {
    g_stateLog->insert(g_stateLog->end(), {Tag, Rel(self)});
    return Tag;
}
template <std::uint32_t Tag>
std::uint32_t __fastcall FakeSlot1(std::uintptr_t self, void*, std::uint32_t a) {
    g_stateLog->insert(g_stateLog->end(), {Tag, Rel(self), a});
    return Tag;
}
void __cdecl FakeOperatorDelete(std::uintptr_t block) {
    g_stateLog->insert(g_stateLog->end(), {0xde1u, Rel(block)});
}
std::uint32_t g_fakeNewCount = 0;
std::uint8_t g_fakeNewFails = 0;  // bit n: the n-th allocation fails
void* __cdecl FakeOperatorNew(std::uint32_t size) {
    const std::uint32_t n = g_fakeNewCount++;
    g_stateLog->insert(g_stateLog->end(), {0x9e1u, size});
    if (n < 8 && ((g_fakeNewFails >> n) & 1) != 0) {
        return nullptr;
    }
    return reinterpret_cast<void*>(g_stateBase + kFakeHeap + 0x10 * (n % 7));
}
constexpr std::uintptr_t kOperatorNewAddress = 0x0061efb9;

// Thread vtable: slots 4 and 5; subobject vtables: slot 0 (deleting
// destructor); embedded objects: slot 1.
const std::uintptr_t kThreadVtable[6] = {0, 0, 0, 0, reinterpret_cast<std::uintptr_t>(&FakeSlot0<0x54>),
                                         reinterpret_cast<std::uintptr_t>(&FakeSlot0<0x55>)};
const std::uintptr_t kSubobjectVtable[1] = {reinterpret_cast<std::uintptr_t>(&FakeSlot1<0xd0>)};
const std::uintptr_t kEmbeddedVtable[2] = {0, reinterpret_cast<std::uintptr_t>(&FakeSlot0<0xe1>)};

constexpr std::uintptr_t kOperatorDeleteAddress = 0x0061e4ef;

// A constructor stub's throw: a game C++ exception (an int).
void ThrowTestException() {
    static std::uint32_t value = 0x7e57;
    using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t info);
    S3RE_CALL_AS(0x0061f027, msvc6::Crt_CxxThrowException, ThrowFn)(&value, throw_info::kInt);
}

// EnterMenus with a game C++ exception caught (EAX 0x7e57 then, else 0);
// the frees of its unwinding are in the state log.
std::uint32_t CallEnterMenusGuarded(EnterMenusFn fn, ConsoleThreadFields* thread, std::uint32_t flag) {
    __try {
        fn(thread, nullptr, flag);
        return 0;
    } __except (GetExceptionCode() == 0xE06D7363u ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return 0x7e57;
    }
}

struct StateOutcome {
    std::uint32_t eax;
    std::vector<std::uint8_t> image;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
};

using StateCall = std::function<std::uint32_t(std::uint8_t* image, bool original)>;

StateOutcome RunState(const std::vector<std::uint8_t>& start, std::uint32_t multiplayer, const StateCall& call,
                      bool original) {
    StateOutcome out;
    out.image = start;
    std::uint8_t* image = out.image.data();
    g_stateBase = reinterpret_cast<std::uintptr_t>(image);
    g_stateLog = &out.log;
    auto put = [image](std::size_t at, std::uintptr_t value) {
        const auto v = static_cast<std::uint32_t>(value);
        std::memcpy(image + at, &v, 4);
    };
    put(0x00, reinterpret_cast<std::uintptr_t>(kThreadVtable));
    put(0x68, reinterpret_cast<std::uintptr_t>(kEmbeddedVtable));
    put(0x7c, reinterpret_cast<std::uintptr_t>(kEmbeddedVtable));
    // Deletable objects at +0x100 / +0x110 / +0x120 (their +4 is a subobject),
    // the +0x60 and +0xa4 objects at +0x130 / +0x140; some pointers null.
    const std::uint8_t mask = start[0x1ff];
    g_fakeNewCount = 0;
    g_fakeNewFails = start[0x1fe] & start[0x1fd];
    put(0x4c, (mask & 1) != 0 ? 0 : g_stateBase + 0x100);
    put(0x50, (mask & 2) != 0 ? 0 : g_stateBase + 0x110);
    put(0x60, (mask & 4) != 0 ? 0 : g_stateBase + 0x130);
    put(0xa4, (mask & 8) != 0 ? 0 : g_stateBase + 0x140);
    for (std::size_t at : {std::size_t{0x104}, std::size_t{0x114}, std::size_t{0x124}, std::size_t{0x154}}) {
        put(at, reinterpret_cast<std::uintptr_t>(kSubobjectVtable));
    }
    void*& lock = g_graphicsDataLock.get();
    void* const savedLock = lock;
    lock = (mask & 16) != 0 ? nullptr : reinterpret_cast<void*>(g_stateBase + 0x120);
    test::PatchJump(kOperatorDeleteAddress, reinterpret_cast<const void*>(&FakeOperatorDelete));
    test::PatchJump(kOperatorNewAddress, reinterpret_cast<const void*>(&FakeOperatorNew));
    void* savedMouse = nullptr;
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(image));
        stubs.Install<2, kWindowSetState>();
        stubs.Install<3, kPostMessage>();
        stubs.Install<3, kAppOnThreadMessage>();
        stubs.Install<0, kAppShutdown>();
        stubs.Install<0, kDestroy405a50>();
        stubs.Install<0, kMenuSharedDestroy>();
        stubs.Install<0, kNetLeave>();
        stubs.Install<0, kIsMultiplayer>([multiplayer](CGameData*, std::uint32_t, const std::uint32_t*) {
            return multiplayer;
        });
        stubs.Install<0, kSettingsReset>();
        // EnterMenus: the constructors return `this` unless bit 5 / 6 / 7
        // of the mask byte says they fail (then the out-of-memory stub), or
        // the same bit of the throw byte (sparse) says they throw a game
        // exception (the block freed while it unwinds, EH map 0x62f3c1; c5).
        const std::uint8_t throws = start[0x1fc] & start[0x1fb] & start[0x1fa];
        auto constructor = [mask, throws](std::uint32_t bit) {
            return [mask, throws, bit](CGameData* world, std::uint32_t self, const std::uint32_t*) -> std::uint32_t {
                if ((throws >> bit & 1) != 0) {
                    ThrowTestException();
                }
                return (mask >> bit & 1) != 0 ? 0u
                                              : static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world) + self);
            };
        };
        stubs.Install<0, kNetMenusEntered>();
        stubs.Install<2, kMenuSharedConstruct>(constructor(5));
        stubs.Install<6, kMenuDrawConstruct>(constructor(6));
        stubs.Install<3, kMenuNetConstruct>(constructor(7));
        stubs.Install<0, kThreadStart>();
        stubs.Install<1, kAppAddThread>();
        stubs.Install<0, kAppMenusStarted>();
        stubs.Install<1, kThrowOutOfMemory>();
        // EnterGame: its constructors return `this` unless bit 1 or 2 of the
        // second mask byte says they fail.
        const std::uint8_t mask2 = start[0x1fc];
        auto gameConstructor = [mask2](std::uint32_t bit) {
            return [mask2, bit](CGameData* world, std::uint32_t self, const std::uint32_t*) -> std::uint32_t {
                return (mask2 >> bit & 1) != 0 ? 0u
                                               : static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world) + self);
            };
        };
        stubs.Install<1, kEventQueueConstruct>(gameConstructor(0));
        stubs.Install<4, kEventCreate>();
        stubs.Install<0, kLocalPlayerId>([mask2](CGameData*, std::uint32_t, const std::uint32_t*) {
            return 0x12345600u + mask2;
        });
        stubs.Install<0, kSemaphoreConstruct>(gameConstructor(1));
        stubs.Install<4, kSemaphoreCreate>();
        stubs.Install<0, kNetThreadConstruct>(gameConstructor(2));
        stubs.Install<0, kBounceThreadConstruct>(gameConstructor(3));
        stubs.Install<4, kNetSetConnections>();
        stubs.Install<0, kDrawThreadConstruct>(gameConstructor(4));
        stubs.Install<0, kLobbyQuery>([mask2](CGameData*, std::uint32_t, const std::uint32_t*) {
            return static_cast<std::uint32_t>(mask2 >> 5 & 1);
        });
        stubs.Install<7, kDrawThreadSetup>();
        stubs.Install<0, kLogicThreadConstruct>(gameConstructor(6));
        stubs.Install<10, kLogicThreadSetup>();
        stubs.Install<0, kGameAppOnExit>();
        stubs.Install<0, kConfigOnExit>();
        stubs.Install<0, kConsoleOnExitTail>();
        stubs.Install<2, kHandleUnhandled>();
        stubs.Install<0, kWaitableDestroy>();
        stubs.Install<0, kGameAppDrawDestroy>();
        stubs.Install<0, kMessageTargetDestroy>();
        stubs.Install<0, kThreadDestroy>();
        void*& mouseEvent = g_mouseTypeChanged.get();
        savedMouse = mouseEvent;
        mouseEvent = (mask & 32) != 0 ? nullptr : reinterpret_cast<void*>(g_stateBase + 0x150);
        out.eax = call(image, original);
        out.calls = stubs.Take();
    }
    // The stubs record ECX relative to the buffer: absolute again unless
    // it points into the buffer (the two runs' buffers differ); arguments
    // that point into it relative to it.
    for (test::StubCall& c : out.calls) {
        const std::uintptr_t self = g_stateBase + c.self;
        if (self < g_stateBase || self >= g_stateBase + kFakeThreadBytes) {
            c.self = static_cast<std::uint32_t>(self);
        }
        if (c.callee == kLogicThreadSetup) {
            // The local player id over the low byte of the second queue's
            // block address (the fake operator new's second block): the
            // byte, and whether the rest is that block's.
            const std::uint32_t block = static_cast<std::uint32_t>(g_stateBase + kFakeHeap + 0x10);
            const std::uint32_t slot = c.args[3];
            c.args[3] = (slot & 0xff) | ((slot & 0xffffff00u) == (block & 0xffffff00u) ? 0x100u : 0x200u);
        }
        for (std::uint32_t& arg : c.args) {
            if (arg >= g_stateBase && arg < g_stateBase + kFakeThreadBytes) {
                arg = Rel(arg);
            }
        }
    }
    out.log.push_back(g_mouseTypeChanged.get() == nullptr ? 0 : Rel(reinterpret_cast<std::uintptr_t>(g_mouseTypeChanged.get())));
    g_mouseTypeChanged.get() = savedMouse;
    test::UnpatchJump(kOperatorNewAddress);
    test::UnpatchJump(kOperatorDeleteAddress);
    out.log.push_back(lock == nullptr ? 0 : Rel(reinterpret_cast<std::uintptr_t>(lock)));
    lock = savedLock;
    g_stateLog = nullptr;
    // Fake pointers relative to the buffer.
    for (std::size_t at = 0; at + 4 <= kFakeThreadBytes; at += 4) {
        std::uint32_t v = 0;
        std::memcpy(&v, image + at, 4);
        if (v >= g_stateBase && v < g_stateBase + kFakeThreadBytes) {
            v = Rel(v);
            std::memcpy(image + at, &v, 4);
        }
    }
    return out;
}

struct StateFunctions {
    CountStepHookFn countStep;
    SetStateHookFn setState;
    OnMessageFn onMessage;
    LeaveFn leaveGame;
    LeaveFn leaveMenus;
    EnterMenusFn enterMenus;
    EnterGameFn enterGame;
    PartFn onExit;
    ForwardFn forward;
    PartFn destroyMembers;
    DeletingFn deleting;
};

const StateFunctions& OriginalStateFunctions() {
    static const StateFunctions functions{Original_CConsoleThread_CountStartupStep,
                                          Original_CConsoleThread_SetGameState,
                                          Original_CConsoleThread_OnThreadMessage, Original_CConsoleThread_LeaveGame,
                                          Original_CConsoleThread_LeaveMenus, Original_CConsoleThread_EnterMenus,
                                          Original_CConsoleThread_EnterGame, Original_CConsoleThread_OnExit,
                                          Original_CConsoleThread_ForwardUnhandledException,
                                          Original_CConsoleThread_DestroyMembers,
                                          Original_CConsoleThread_ScalarDeletingDestructor};
    return functions;
}

void CompareState(test::Context& ctx, const StateFunctions& candidate, int cases) {
    for (int i = 0; i < cases; ++i) {
        std::vector<std::uint8_t> start(kFakeThreadBytes);
        ctx.rng().Fill(start.data(), start.size());
        auto put = [&start](std::size_t at, std::uint32_t v) { std::memcpy(start.data() + at, &v, 4); };
        put(0x44, ctx.rng().Below(3));
        put(0xb4, ctx.rng().Below(5));
        const std::uint32_t key = ctx.rng().Below(3);
        put(0xb8, key);
        const std::uint32_t which = ctx.rng().Below(11);
        const std::uint32_t a = ctx.rng().Chance(1, 2) ? key : ctx.rng().Below(4);
        const std::uint32_t b = ctx.rng().Chance(1, 3) ? 0 : ctx.rng().Next32();
        const std::uint32_t message = 0x7ff + ctx.rng().Below(4);
        const std::uint32_t multiplayer = ctx.rng().Below(2) * (ctx.rng().Chance(1, 2) ? 1 : 0x301);
        auto run = [&](const StateFunctions& f) {
            return RunState(start, multiplayer, [&](std::uint8_t* image, bool) -> std::uint32_t {
                auto* thread = reinterpret_cast<ConsoleThreadFields*>(image);
                switch (which) {
                case 0:
                    return f.countStep(thread, nullptr, a);
                case 1:
                    return f.setState(thread, nullptr, a, b);
                case 2:
                    return f.onMessage(reinterpret_cast<std::uintptr_t>(image) + kThreadToMessageTarget, nullptr,
                                       message, a, b);
                case 3:
                    f.leaveGame(thread, nullptr);
                    return 0;
                case 4:
                    f.leaveMenus(thread, nullptr);
                    return 0;
                case 5:
                    return CallEnterMenusGuarded(f.enterMenus, thread, b);
                case 6:
                    f.enterGame(thread, nullptr);
                    return 0;
                case 7:
                    f.onExit(reinterpret_cast<std::uintptr_t>(image) + kOnExitPart, nullptr);
                    return 0;
                case 8:
                    return f.forward(reinterpret_cast<std::uintptr_t>(image) + kForwardPart, nullptr, a, b);
                case 9:
                    f.destroyMembers(reinterpret_cast<std::uintptr_t>(image) + kMembersPart, nullptr);
                    return 0;
                default:
                    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                               f.deleting(reinterpret_cast<std::uintptr_t>(image) + kMembersPart, nullptr, b)) -
                           reinterpret_cast<std::uintptr_t>(image));
                }
            }, false);
        };
        const StateOutcome expected = run(OriginalStateFunctions());
        const StateOutcome actual = run(candidate);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same = S3RE_EXPECT_MEM_EQ(expected.image.data(), actual.image.data(), kFakeThreadBytes) && same;
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        if (!S3RE_EXPECT(expected.calls == actual.calls)) {
            same = false;
            std::size_t first = 0;
            while (first < expected.calls.size() && first < actual.calls.size() &&
                   expected.calls[first] == actual.calls[first]) {
                ++first;
            }
            for (std::size_t k = first; k < first + 2 && (k < expected.calls.size() || k < actual.calls.size()); ++k) {
                const auto show = [&](const char* who, const std::vector<test::StubCall>& calls) {
                    if (k < calls.size()) {
                        ctx.Fail(__FILE__, __LINE__, "  %s call %u: 0x%x ecx 0x%x args 0x%x 0x%x 0x%x 0x%x", who,
                                 static_cast<unsigned>(k), static_cast<unsigned>(calls[k].callee), calls[k].self,
                                 calls[k].args[0], calls[k].args[1], calls[k].args[2], calls[k].args[3]);
                    }
                };
                show("original", expected.calls);
                show("ours", actual.calls);
            }
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: function %u, a %u, b %u, message 0x%x", i, which, a, b, message);
            return;
        }
    }
}

// Wrong: counts one step too few before the window is told.
std::uint32_t __fastcall WrongCountStartupStep(ConsoleThreadFields* self, void* edx, std::uint32_t value) {
    if (self->game_state == kStateOne && value == self->step_key_b8 && self->steps_b4 == 2) {
        self->steps_b4 = 3;
    }
    return CConsoleThread_CountStartupStep(self, edx, value);
}

}  // namespace

S3RE_TEST(ConsoleThreadState_MatchOriginal) {
    CompareState(ctx,
                 {&CConsoleThread_CountStartupStep, &CConsoleThread_SetGameState, &CConsoleThread_OnThreadMessage,
                  &CConsoleThread_LeaveGame, &CConsoleThread_LeaveMenus, &CConsoleThread_EnterMenus,
                  &CConsoleThread_EnterGame, &CConsoleThread_OnExit, &CConsoleThread_ForwardUnhandledException,
                  &CConsoleThread_DestroyMembers, &CConsoleThread_ScalarDeletingDestructor},
                 2000);
}

S3RE_TEST(ConsoleThreadState_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareState(probe,
                 {&WrongCountStartupStep, &CConsoleThread_SetGameState, &CConsoleThread_OnThreadMessage,
                  &CConsoleThread_LeaveGame, &CConsoleThread_LeaveMenus, &CConsoleThread_EnterMenus,
                  &CConsoleThread_EnterGame, &CConsoleThread_OnExit, &CConsoleThread_ForwardUnhandledException,
                  &CConsoleThread_DestroyMembers, &CConsoleThread_ScalarDeletingDestructor},
                 500);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(ConsoleThreadSmall_ComparisonDetectsWrongImplementation) {
    S3RE_EXPECT(CountEqualsDifferences(ctx, &WrongEquals, 3000) > 0);
    S3RE_EXPECT(!SameFlush(ctx, &WrongFlush, 20));
}

}  // namespace s3re::game
