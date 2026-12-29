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
// String_Refcnt (0x00409e50): (text) ret 4 -> text - 1, ECX (the string) unused:
//   MSVC 6's basic_string<char>::_Refcnt. Callers:
//   CConsoleThread::vf04 and CGameSetupDialog's constructor. Was
//   App_sub_409e50, then App_DecrementIndex.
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
//   (message, wParam, lParam) ret 0xc: 0x800 -> CountStartupStep(static_cast<std::uint32_t>(wParam));
//   0x801 -> SetGameState(wParam, lParam != 0); other messages go to
//   Win32::CWindowedApp::OnThreadMessage 0x60f940 on the thread + 0x4c.
//   EAX: the handler's. Was App_sub_405c20.
// CConsoleThread::CountStartupStep (0x00405d90): (value) ret 4: in state 1
//   with value == +0xb8, +0xb4 counts up; when it reaches 4, +0xb0 = 1 and
//   the window +0x54 gets Lobby_sub_45ae60(1, 1). EAX: 1, or that call's.
//   Was App_sub_405d90.
// CConsoleThread::SetGameState (0x00405de0): (state, flag) ret 8: state 2
//   posts message 16 (WM_CLOSE) to the window +0x54
//   (Win32::CWindowBase::QueueMessage 0x60f9b0); otherwise, coming from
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
// Win32::CWindowedApp::HandleUnhandledException (0x0040a7f0; ECX = the
//   application's CThread part, +0x20 in a CWindowedApp: the derived
//   classes' vtordisp thunks subtract the difference, 0xb8 in the console
//   thread's): (kind, exception) ret 8 -> Win32::CApplication::
//   HandleUnhandledException 0x60f010 on ECX - 0x10, the place of the
//   CThread part in a CApplication. Was CConsoleThread::
//   ForwardUnhandledException.
// CConsoleThread::DestroyMembers (0x0040a860; ECX = thread + 0xdc): the
//   three Win32::CWin32Waitable members at +0xc4, +0x7c and +0x68 destroyed
//   (0x60bfe0; the events' parts), then ~CGameAppDraw 0x5b59d0 on the
//   thread + 0x4c. Was App_sub_40a860.
// CConsoleThread's scalar deleting destructor (0x0040a820; ECX = thread +
//   0xdc): (flags) ret 4 -> the thread: DestroyMembers, the jump thunk
//   0x5befd0 on the thread + 0x104 (the message target's destructor),
//   Win32::CThread::~CThread 0x60dff0 on the thread + 0xdc, operator delete
//   with bit 0 of flags. Was App_sub_40a820.

#include "game/framework/old_stream.h"
#include "game/framework/main_window_layout.h"
#include "msvc6/leftover_register.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/debug_log.h"
#include "game/framework/console_thread_layout.h"
#include "game/framework/exception_strings.h"
#include "game/framework/game_new.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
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
#include "msvc6/host_crt_iostream.h"
#include "game/net/net_bounce_thread_layout.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
struct CSiedlerMainWindow;
}  // namespace s3re::game

namespace s3re::game::ui {
}  // namespace s3re::game::ui

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6::old_ios {
Ostream* __fastcall Host_Ostream_Flush(Ostream* self, void*);  // ../msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CWindowedApp_OnThreadMessage(framework::QueueOverrideThis<framework::CWindowedApp>* self,
                                                            void* /*edx*/, std::uint32_t message, std::uintptr_t wParam,
                                                            std::uintptr_t lParam);  // framework/win32_app_start.cpp
std::uint32_t __fastcall DirectX_CGameAppDraw_Shutdown(s3re::game::framework::CGameAppDraw* self, void* /*edx*/);  // framework/directx_game_app.cpp
void __fastcall DrawData_Destroy(DrawDataView* self, void*);                     // framework/console_thread_members.cpp
void __fastcall CNetThreadBase_SetConnections(net::NetThreadBase* self, void*, net::NetSession* session,
                                              s3re::game::MessageQueue* toNetQueue, s3re::game::MessageQueue* fromNetQueue,
                                              std::uint32_t gameCounter);  // net/net_thread_base.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);                                // framework/win32_errors.cpp
MenuSharedData* __fastcall CMenuSharedData_Construct(MenuSharedData* self, void*, s3re::game::lobby::LobbyClient* lobbyClient,
                                                     s3re::game::CLobbyManager* lobbyManager);  // net/menu_shared_construct.cpp
s3re::game::menus::CDrawThread* __fastcall MenusDrawThread_Construct(menus::CDrawThread* self, void*, s3re::game::MessageQueue* eventQueue,
                                                   s3re::game::framework::CDirectDraw* a2, s3re::game::MenuSharedData* a3, std::uint32_t startInSetup,
                                                   std::uint32_t menuState,
                                                   std::uint32_t mostDerived);  // ui/menu_draw_thread_lifetime.cpp
std::uint32_t __fastcall DirectX_CGameApp_AddThread(s3re::game::framework::CGameApp* self, void* /*edx*/,
                                                    s3re::game::framework::CGameThread* thread);            // framework/directx_game_app.cpp
std::uint32_t __fastcall DirectX_CGameAppDraw_Initialize(s3re::game::framework::CGameAppDraw* self, void* /*edx*/);  // framework/directx_game_app.cpp
MessageQueue* __fastcall CEventQueue_Construct(MessageQueue* self, void*,
                                               std::uint32_t capacity);  // logic/message_queue_lifetime.cpp
s3re::game::framework::CSemaphore* __fastcall Win32_CSemaphore_Construct(s3re::game::framework::CSemaphore* self, void* /*edx*/);          // framework/win32_app_members.cpp
void* __fastcall Win32_CSemaphore_Create(framework::CWin32Waitable* self, void* /*edx*/, SecurityAttributes* security,
                                                 std::uint32_t initial, std::uint32_t maximum,
                                                 const char* name);            // framework/win32_synchronize.cpp
s3re::game::net::BounceThread* __fastcall CNetBounceThread_Construct(s3re::game::net::BounceThread* self, void*);  // net/net_bounce_thread.cpp
std::uint32_t __fastcall CDrawThread_Setup(gfx::CDrawThread* self, void* /*edx*/, void* slot, s3re::game::framework::CEvent* producer, s3re::game::framework::CEvent* frameDone,
                                           s3re::game::framework::CDirectDraw* drawerArg, std::uint32_t noDrawer, std::uint32_t startWParam,
                                           std::uint32_t lobby);                     // graphics/draw_thread_steps.cpp
CLogicThread* __fastcall CLogicThread_Construct(CLogicThread* self, void* /*edx*/);  // logic/logic_thread_ctor.cpp
void __fastcall DirectX_CGameApp_OnExit(framework::ThreadOverrideThis<framework::CGameApp>* self, void* /*edx*/);  // framework/directx_game_app.cpp
void __fastcall Win32_CApplication_HandleUnhandledException(framework::ThreadOverrideThis<framework::CApplication>* /*self*/, void* /*edx*/, std::uint32_t kind,
                                                            void* exception);  // framework/win32_unhandled.cpp
void __fastcall Win32_CThread_Destroy(s3re::game::framework::CWin32Handle* self, void*);        // framework/win32_thread_destructors.cpp
void __fastcall Win32_CObject_Destroy(framework::CObject* self, void* /*edx*/);                 // framework/win32_classes.cpp

namespace {
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // Win32::ThrowAssertmentFailed (ours)
constexpr std::int32_t kInvalidGameStateLine = 0x251;
constexpr std::uint32_t kStateZero = 0;
constexpr std::uint32_t kStateOne = 1;
}  // namespace

// Purpose: A console-thread virtual returning a value of the thread and a
// "false" flag (meaning unknown).
CSiedlerMainWindow* __fastcall CConsoleThread_vf06(const CConsoleThread* self, void*, std::uint8_t* out) {
    *out = 0;
    return self->main_window;
}

// Purpose: A console-thread virtual returning one of two values by the
// thread's state (meaning unknown).
s3re::game::framework::CGameDrawThread* __fastcall CConsoleThread_vf07(const CConsoleThread* self, void*) {
    switch (self->game_state) {
    case kStateZero:
        return self->menu_draw_thread;
    case kStateOne:
        return self->draw_thread;
    default: {
        using ThrowFn = void(__fastcall*)(const char* expression, const char* file, std::int32_t line);
        S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
            texts::kInvalidGameState, texts::kConsoleFile, kInvalidGameStateLine);
        return nullptr;  // (not reached: the assert throws)
    }
    }
}

framework::CWindow* CConsoleThread::CreateMainWindow(std::uint8_t* owns) { return vf06(owns); }
framework::CGameDrawThread* CConsoleThread::GetDrawThread() { return vf07(); }

// Purpose: Where a string's text keeps the count of its other users: the
// byte just before it.
const char* __fastcall String_Refcnt(const msvc6::String* /*self*/, void*, const char* text) {
    return text - 1;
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
msvc6::old_ios::Ostream* __fastcall ostream_ApplyManipulator(msvc6::old_ios::Ostream* self, void*,
                                                            StreamManipulator manipulator) {
    manipulator(self);
    return self;
}

namespace {

constexpr std::uintptr_t kWindowSetState = 0x0045ae60;      // Lobby_sub_45ae60 (on the main window)
constexpr std::uintptr_t kPostMessage = 0x0060f9b0;         // Win32::CWindowBase::QueueMessage (verified)
constexpr std::uintptr_t kAppOnThreadMessage = 0x0060f940;  // Win32::CWindowedApp::OnThreadMessage
constexpr std::uintptr_t kAppShutdown = 0x005b5cb0;         // DirectX::CGameAppDraw::Shutdown
constexpr std::uintptr_t kDestroy405a50 = 0x00405a50;       // DrawData::~DrawData (ours, through its hook)
constexpr std::uintptr_t kMenuSharedDestroy = 0x00467070;   // CMenuSharedData::~CMenuSharedData
constexpr std::uintptr_t kNetLeave = 0x00470170;            // Net_sub_470170 (network code)
constexpr std::uintptr_t kIsMultiplayer = 0x004318d0;       // GameSettings::IsMultiplayer (ours)
constexpr std::uintptr_t kSettingsReset = 0x00433810;       // GameSettings::Reset (ours)
constexpr std::uint32_t kMessageStartupStep = 0x800;
constexpr std::uint32_t kMessageSetGameState = 0x801;
constexpr std::uint32_t kStepsUntilReady = 4;
constexpr std::uint32_t kStateClosing = 2;
constexpr std::uint32_t kWmClose = 16;
constexpr std::uint32_t kValueFromStateOneWithFlag = 14;
constexpr std::uint32_t kValueFromStateOne = 15;

// Deletes a waitable object (through its handle part, as the compiler does).
void DeleteWaitable(framework::CWin32Waitable* object) {
    delete object;
}

}  // namespace

// Purpose: Counts the startup steps the other threads report; after four
// the main window is told the game is ready (probably).
std::uint32_t __fastcall CConsoleThread_CountStartupStep(CConsoleThread* self, void*, std::uint32_t value) {
    if (self->game_state != kStateOne || value != self->step_key_b8) {
        return 1;
    }
    ++self->steps_b4;
    if (self->steps_b4 != kStepsUntilReady) {
        return 1;
    }
    self->ready_b0 = 1;
    return self->main_window->SetActiveMode(1,
                                                                                          1);
}

// Purpose: Switches the console thread between its states (0 and 1 are
// probably the menus and the game; 2 closes the window).
std::uint32_t __fastcall CConsoleThread_SetGameState(CConsoleThread* self, void*, std::uint32_t state,
                                                     std::uint32_t flag) {
    if (state == kStateClosing) {
        return self->main_window->QueueMessage(kWmClose, 0, 0);
    }
    if (self->game_state == kStateOne) {
        self->value_bc = (flag & 0xff) != 0 ? kValueFromStateOneWithFlag : kValueFromStateOne;
    }
    self->main_window->SetActiveMode(state, 0);
    self->Shutdown();
    self->game_state = state;
    return self->Initialize();
}

// Purpose: The console thread's handler of its thread messages (startup
// steps and state changes; the rest goes to the application base class).
std::uint32_t __fastcall CConsoleThread_OnThreadMessage(framework::QueueOverrideThis<CConsoleThread>* target,
                                                        void*, std::uint32_t message, std::uintptr_t wParam,
                                                        std::uintptr_t lParam) {
    [[maybe_unused]] constexpr std::uintptr_t kCountStartupStep = 0x00405d90;  // ours, through its hook
    [[maybe_unused]] constexpr std::uintptr_t kSetGameState = 0x00405de0;      // ours, through its hook
    CConsoleThread* const thread = framework::ObjectFromQueue(target);
    if (message == kMessageStartupStep) {
        return thread->CountStartupStep(static_cast<std::uint32_t>(wParam));  // x64-ok: a number, no address
    }
    if (message == kMessageSetGameState) {
        // 0x405c49: `setne dl` on the loaded lParam, then the whole EDX is
        // pushed (the callee reads only the low byte).
        const std::uint32_t flag = (static_cast<std::uint32_t>(lParam) & 0xffffff00u) | (lParam != 0 ? 1u : 0u);  // x64-ok: a number, no address
        return thread->SetGameState(static_cast<std::uint32_t>(wParam), flag);  // x64-ok: a number, no address
    }
    return S3RE_CALL(kAppOnThreadMessage, Win32_CWindowedApp_OnThreadMessage)(
        framework::QueueOverridePlace<framework::CWindowedApp>(thread), nullptr, message, wParam, lParam);
}

std::uint32_t CConsoleThread::OnThreadMessage(std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) {
    return CConsoleThread_OnThreadMessage(framework::QueueOverridePlace(this), nullptr, message, wParam, lParam);
}

// Purpose: Tears down what a running game needed when the console thread
// leaves the game (threads, graphics lock, game objects; resets the game
// setup of a single-player game).
void __fastcall CConsoleThread_LeaveGame(CConsoleThread* self, void*) {
    self->ready_b0 = 0;
    self->main_window->SetActiveMode(self->game_state, 0);
    S3RE_CALL(kAppShutdown, DirectX_CGameAppDraw_Shutdown)(self, nullptr);
    framework::CWin32Waitable*& graphicsLock = g_graphicsDataLock.get();
    if (graphicsLock != nullptr) {
        DeleteWaitable(graphicsLock);
    }
    graphicsLock = nullptr;
    if (self->object4c != 0) {
        DeleteWaitable(self->object4c);
    }
    self->object4c = 0;
    if (self->object50 != 0) {
        DeleteWaitable(self->object50);
    }
    self->object50 = 0;
    if (self->object60 != 0) {
        S3RE_CALL(kDestroy405a50, DrawData_Destroy)(self->object60, nullptr);
        msvc6::GameOperatorDelete(self->object60);
    }
    self->object60 = 0;
    // (through pointers: the original calls both through their vtables)
    framework::CWin32Waitable* const drawRequest = &self->event78;
    framework::CWin32Waitable* const draw = &self->event64;
    drawRequest->Close();
    draw->Close();
    if ((g_gameSettings->IsMultiplayer() & 0xff) != 0) {
        self->net_session->CloseSession();
    } else {
        g_gameSettings->Reset();
    }
}

// Purpose: Tears down the menus when the console thread leaves them.
void __fastcall CConsoleThread_LeaveMenus(CConsoleThread* self, void*) {
    S3RE_CALL(kAppShutdown, DirectX_CGameAppDraw_Shutdown)(self, nullptr);
    if (self->menu_shared != nullptr) {
        self->menu_shared->Destroy();
        msvc6::GameOperatorDelete(self->menu_shared);
    }
    self->menu_shared = nullptr;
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
constexpr std::uint32_t kMenuSharedBytes = sizeof(MenuSharedData);  // 0x2dc
static_assert(sizeof(void*) != 4 || kMenuSharedBytes == 0x2dc);
constexpr std::uint32_t kMenuDrawBytes = sizeof(menus::CDrawThread);  // 0x170
static_assert(sizeof(void*) != 4 || kMenuDrawBytes == 0x170);
constexpr std::uint32_t kMenuNetBytes = sizeof(menus::CNetThread);  // 0xfc
static_assert(sizeof(void*) != 4 || kMenuNetBytes == 0xfc);
constexpr std::int32_t kMenuSharedLine = 0x1c8;
constexpr std::int32_t kMenuDrawLine = 0x1cc;
constexpr std::int32_t kMenuNetLine = 0x1d2;

void ThrowOutOfMemory(const GameText& name, std::int32_t line) {
    using ThrowFn = void(__fastcall*)(const char* name, const char* file, std::int32_t line);
    S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(name.c_str(), texts::kConsoleFile.c_str(), line);
}

// `new T(...)` of EnterMenus: a block of `bytes`, constructed by
// `construct(block)` unless the allocation failed (null then); while an
// exception from the constructor unwinds, the block is freed again (EH
// states 0 / 1 / 2 of 0x405450, map 0x62f3c1).
template <typename T, typename Construct>
auto NewConstructed(std::uint32_t bytes, Construct construct) -> decltype(construct(static_cast<T*>(nullptr))) {
    T* const block = framework::AllocateObject<T>(bytes);
    decltype(construct(block)) result = nullptr;
    if (block == nullptr) {
        return result;
    }
    framework::UndoOnUnwind([&] { result = construct(block); },
                            [&] { msvc6::GameOperatorDelete(block); });
    return result;
}

}  // namespace

// Purpose: Builds the menus when the console thread enters them: the menus'
// shared data, the menu draw thread and, in a network session, the menu
// net thread.
void __fastcall CConsoleThread_EnterMenus(CConsoleThread* self, void*, std::uint32_t flag) {
    if (self->network_b2 != 0 && (flag & 0xff) != 0) {
        self->net_session->ReadConnectionSettings();
    }
    self->menu_shared = NewConstructed<MenuSharedData>(
        kMenuSharedBytes, [&](MenuSharedData* block) { return block->Construct(self->lobby, self->lobby_manager); });
    if (self->menu_shared == nullptr) {
        ThrowOutOfMemory(texts::kLpMenuSharedData, kMenuSharedLine);
    }
    self->menu_draw_thread = NewConstructed<menus::CDrawThread>(kMenuDrawBytes, [&](menus::CDrawThread* block) {
        return S3RE_CALL(kMenuDrawConstruct, MenusDrawThread_Construct)(
            block, nullptr, self->console_queue, self->direct_draw, self->menu_shared, flag, self->value_bc, 1);
    });
    if (self->menu_draw_thread == nullptr) {
        ThrowOutOfMemory(texts::kLpMenuDrawThread, kMenuDrawLine);
    }
    if (self->network_b2 != 0) {
        self->menu_net = NewConstructed<menus::CNetThread>(kMenuNetBytes, [&](menus::CNetThread* block) {
            return block->Construct(self->net_session, self->menu_shared, flag);
        });
        if (self->menu_net == nullptr) {
            ThrowOutOfMemory(texts::kLpMenuNetThread, kMenuNetLine);
        }
        self->menu_net->Start();
        S3RE_CALL(kAppAddThread, DirectX_CGameApp_AddThread)(self, nullptr, self->menu_net);
    }
    S3RE_CALL(kAppMenusStarted, DirectX_CGameAppDraw_Initialize)(self, nullptr);
    self->main_window->SetActiveMode(self->game_state, 1);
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
constexpr std::uint32_t kQueueBytes = sizeof(MessageQueue);  // 0x34
static_assert(sizeof(void*) != 4 || kQueueBytes == 0x34);
constexpr std::uint32_t kQueueSize = 0x1000;
constexpr std::uint32_t kSemaphoreBytes = sizeof(framework::CSemaphore);  // 0x14
static_assert(sizeof(void*) != 4 || kSemaphoreBytes == 0x14);
constexpr std::uint32_t kNetThreadBytes = sizeof(net::NetThread);  // 0x1278
static_assert(sizeof(void*) != 4 || kNetThreadBytes == 0x1278);
constexpr std::uint32_t kBounceMessageBytes = 0x4000;  // the message buffer, from its last member on
constexpr std::uint32_t kBounceThreadBytes = offsetof(net::BounceThread, messages) + kBounceMessageBytes;  // 0x4074
static_assert(sizeof(void*) != 4 || kBounceThreadBytes == 0x4074);
constexpr std::uint32_t kDrawThreadBytes = sizeof(gfx::CDrawThread);  // 0x74
static_assert(sizeof(void*) != 4 || kDrawThreadBytes == 0x74);
constexpr std::uint32_t kLogicThreadBytes = sizeof(CLogicThread);  // 0x678
static_assert(sizeof(void*) != 4 || kLogicThreadBytes == 0x678);
constexpr std::int32_t kToQueueLine = 0x1f5;
constexpr std::int32_t kFromQueueLine = 0x1f6;
constexpr std::int32_t kGraphicsLockLine = 0x200;
constexpr std::int32_t kNetThreadLine = 0x20e;
constexpr std::int32_t kDrawThreadLine = 0x214;
constexpr std::int32_t kLogicThreadLine = 0x21a;

// A block from operator new for a T, constructed by `construct` unless null.
template <typename T, typename Construct>
auto NewObject(std::uint32_t bytes, Construct construct) -> decltype(construct(static_cast<T*>(nullptr))) {
    T* const block = framework::AllocateObject<T>(bytes);
    return block != nullptr ? construct(block) : nullptr;
}

void StartAndAdd(CConsoleThread* self, framework::CGameThread* thread) {
    thread->Start();
    S3RE_CALL(kAppAddThread, DirectX_CGameApp_AddThread)(self, nullptr, thread);
}

}  // namespace

// Purpose: Builds the threads of a game when the console thread enters it:
// the network queues, the events, the graphics lock, the network (or
// single-player echo) thread, the draw thread and the logic thread.
void __fastcall CConsoleThread_EnterGame(CConsoleThread* self, void*) {
    self->steps_b4 = 1;
    ++self->step_key_b8;
    const auto makeQueue = [](MessageQueue* block) {
        return S3RE_CALL(kEventQueueConstruct, CEventQueue_Construct)(block, nullptr, kQueueSize);
    };
    self->object4c = NewObject<MessageQueue>(kQueueBytes, makeQueue);
    MessageQueue* const fromQueueBlock = framework::AllocateObject<MessageQueue>(kQueueBytes);
    self->object50 = fromQueueBlock != nullptr ? makeQueue(fromQueueBlock) : nullptr;
    if (self->object4c == nullptr) {
        ThrowOutOfMemory(texts::kLpNetToQueue, kToQueueLine);
    }
    if (self->object50 == nullptr) {
        ThrowOutOfMemory(texts::kLpNetFromQueue, kFromQueueLine);
    }
    self->event78.Create(0, 0, 1, 0);
    self->event64.Create(0, 0, 0, 0);
    const std::uint32_t localPlayer =
        g_gameSettings.get().LocalPlayerId() & 0xff;
    framework::CWin32Waitable*& graphicsLock = g_graphicsDataLock.get();
    graphicsLock = NewObject<framework::CSemaphore>(kSemaphoreBytes, [](framework::CSemaphore* block) {
        return S3RE_CALL(kSemaphoreConstruct, Win32_CSemaphore_Construct)(block, nullptr);
    });
    if (graphicsLock == nullptr) {
        ThrowOutOfMemory(texts::kGraphicsDataLockName, kGraphicsLockLine);
    }
    S3RE_CALL(kSemaphoreCreate, Win32_CSemaphore_Create)(graphicsLock, nullptr, 0, 0, 1, nullptr);
    const bool multiplayer = (g_gameSettings.get().IsMultiplayer() & 0xff) != 0;
    // Both threads are CNetThreadBase.
    net::NetThreadBase* netThread = nullptr;
    if (multiplayer) {
        netThread = NewObject<net::NetThread>(kNetThreadBytes, [](net::NetThread* block) {
            return block->Construct();
        });
    } else {
        netThread = NewObject<net::BounceThread>(kBounceThreadBytes, [](net::BounceThread* block) {
            return S3RE_CALL(kBounceThreadConstruct, CNetBounceThread_Construct)(block, nullptr);
        });
    }
    self->net_thread = netThread;
    if (self->net_thread == nullptr) {
        ThrowOutOfMemory(texts::kLpNetThread, kNetThreadLine);
    }
    S3RE_CALL(kNetSetConnections, CNetThreadBase_SetConnections)(netThread, nullptr, self->net_session, self->object4c,
                                                                 self->object50, self->step_key_b8);
    StartAndAdd(self, self->net_thread);
    self->draw_thread =
        NewObject<gfx::CDrawThread>(kDrawThreadBytes, [](gfx::CDrawThread* block) { return block->Construct(); });
    if (self->draw_thread == nullptr) {
        ThrowOutOfMemory(texts::kLpDrawThread, kDrawThreadLine);
    }
    const bool lobby =
        self->lobby != nullptr &&
        (self->lobby->IsLoggedIn() & 0xff) != 0;
    self->draw_thread->Setup(&self->object60, &self->event64, &self->event78, self->direct_draw, g_drawSetupByte.get(),
                             self->step_key_b8, static_cast<std::uint32_t>(lobby ? 1 : 0));
    S3RE_CALL(kAppMenusStarted, DirectX_CGameAppDraw_Initialize)(self, nullptr);
    self->logic_90 = NewObject<CLogicThread>(kLogicThreadBytes, [](CLogicThread* block) {
        return S3RE_CALL(kLogicThreadConstruct, CLogicThread_Construct)(block, nullptr);
    });
    if (self->logic_90 == nullptr) {
        ThrowOutOfMemory(texts::kLpLogicThread, kLogicThreadLine);
    }
    // 0x40592d: the original passes the stack slot that held the second
    // queue's block address with the local player id written over its low
    // byte (CLogicThread::Setup keeps the byte).
    const std::uint32_t localPlayerSlot = msvc6::ByteOverLeftover(fromQueueBlock, static_cast<std::uint8_t>(localPlayer));
    self->logic_90->Setup(self->console_queue, self->object4c, self->object50, localPlayerSlot, &self->object60,
                          &self->event64, &self->event78, self->step_key_b8, self->lobby, self->lobby_manager);
    StartAndAdd(self, self->logic_90);
    GameDebugLog(texts::kConsoleInitDone);
}

using EnterGameFn = decltype(&CConsoleThread_EnterGame);
S3RE_HOOK(0x00405630, CConsoleThread_EnterGame, EnterGameFn, Original_CConsoleThread_EnterGame,
          CConsoleThread_EnterGame);

namespace {

constexpr std::uintptr_t kGameAppOnExit = 0x005b5530;         // DirectX::CGameApp::OnExit
constexpr std::uintptr_t kConfigOnExit = 0x0040f4a0;          // App_sub_40f4a0 (on g_config)
constexpr std::uintptr_t kConsoleOnExitTail = 0x00407c30;     // App_sub_407c30 (on the thread)
constexpr std::uintptr_t kHandleUnhandled = 0x0060f010;       // Win32::CApplication::HandleUnhandledException
constexpr std::uintptr_t kMessageTargetDestroy = 0x005befd0;  // jmp Win32::CObject::~CObject
constexpr std::uintptr_t kThreadDestroy = 0x0060dff0;         // Win32::CThread::~CThread (verified)

}  // namespace

// Purpose: The console thread's exit: stops the application, saves the
// configuration (probably) and frees the mouse event.
void __fastcall CConsoleThread_OnExit(framework::ThreadOverrideThis<CConsoleThread>* part, void*) {
    CConsoleThread* const self = framework::ObjectFromThread(part);
    self->exiting_b1 = 1;
    S3RE_CALL(kGameAppOnExit, DirectX_CGameApp_OnExit)(framework::ThreadOverridePlace<framework::CGameApp>(self), nullptr);
    g_config.get().WriteSettings();
    framework::CEvent*& mouseEvent = g_mouseTypeChanged.get();
    if (mouseEvent != nullptr) {
        DeleteWaitable(mouseEvent);
    }
    mouseEvent = nullptr;
    self->RunPatches();
}

void CConsoleThread::OnExit() { CConsoleThread_OnExit(framework::ThreadOverridePlace(this), nullptr); }

// Purpose: Passes an exception nobody caught in a windowed application's
// thread on to the application's handler.
void __fastcall Win32_CWindowedApp_HandleUnhandledException(
    framework::ThreadOverrideThis<framework::CWindowedApp>* self, void*, std::uint32_t kind, void* exception) {
    S3RE_CALL(kHandleUnhandled, Win32_CApplication_HandleUnhandledException)(
        framework::ThreadOverridePlace<framework::CApplication>(framework::ObjectFromThread(self)), nullptr, kind,
        exception);
}

void framework::CWindowedApp::HandleUnhandledException(std::uint32_t kind, void* exception) {
    Win32_CWindowedApp_HandleUnhandledException(ThreadOverridePlace(this), nullptr, kind, exception);
}

// (Its mutex and events and the application base go by themselves.)
CConsoleThread::~CConsoleThread() noexcept(false) { S3RE_PART_FUNCTION(ConsoleThread_DestroyPart, 4); }

// The destructor under its second name (S3RE_PART_FUNCTION): it gets the
// CThread, the hooked function its CWin32Handle part.
S3RE_DESTROY_PART(framework::CThread, ConsoleThread_DestroyPart);

// Purpose: Destroys the console thread's members (the events and the
// application base).
void __fastcall CConsoleThread_DestroyMembers(framework::ThreadThis<CConsoleThread>* part, void*) {
    ConsoleThread_DestroyPart(framework::ObjectOfHandle<framework::CThread>(part));
}

// Purpose: Destroys the console thread and frees it when asked.
CConsoleThread* __fastcall CConsoleThread_ScalarDeletingDestructor(
    framework::ThreadThis<CConsoleThread>* part, void*, std::uint32_t flags) {
    CConsoleThread* const self = framework::ObjectFromThread(part);
    S3RE_CALL(0x0040a860, CConsoleThread_DestroyMembers)(part, nullptr);
    S3RE_CALL(kMessageTargetDestroy, Win32_CObject_Destroy)(framework::QueueOverridePlace(self), nullptr);
    S3RE_CALL(kThreadDestroy, Win32_CThread_Destroy)(part, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

S3RE_HOOK(0x00404b10, CConsoleThread_OnExit, decltype(&CConsoleThread_OnExit), Original_CConsoleThread_OnExit, CConsoleThread_OnExit);
S3RE_HOOK(0x0040a7f0, Win32_CWindowedApp_HandleUnhandledException, decltype(&Win32_CWindowedApp_HandleUnhandledException),
          Original_Win32_CWindowedApp_HandleUnhandledException, Win32_CWindowedApp_HandleUnhandledException);
S3RE_HOOK(0x0040a860, CConsoleThread_DestroyMembers, decltype(&CConsoleThread_DestroyMembers), Original_CConsoleThread_DestroyMembers,
          CConsoleThread_DestroyMembers);
using DeletingFn = decltype(&CConsoleThread_ScalarDeletingDestructor);
S3RE_HOOK(0x0040a820, CConsoleThread_ScalarDeletingDestructor, DeletingFn,
          Original_CConsoleThread_ScalarDeletingDestructor, CConsoleThread_ScalarDeletingDestructor);

using EnterMenusFn = decltype(&CConsoleThread_EnterMenus);
S3RE_HOOK(0x00405450, CConsoleThread_EnterMenus, EnterMenusFn, Original_CConsoleThread_EnterMenus,
          CConsoleThread_EnterMenus);

using LeaveFn = void(__fastcall*)(CConsoleThread* self, void* edx);
using CountStepHookFn = decltype(&CConsoleThread_CountStartupStep);
S3RE_HOOK(0x00405d90, CConsoleThread_CountStartupStep, CountStepHookFn, Original_CConsoleThread_CountStartupStep,
          CConsoleThread_CountStartupStep);
using SetStateHookFn = decltype(&CConsoleThread_SetGameState);
S3RE_HOOK(0x00405de0, CConsoleThread_SetGameState, SetStateHookFn, Original_CConsoleThread_SetGameState,
          CConsoleThread_SetGameState);
using OnMessageFn = decltype(&CConsoleThread_OnThreadMessage);
S3RE_HOOK(0x00405c20, CConsoleThread_OnThreadMessage, OnMessageFn, Original_CConsoleThread_OnThreadMessage,
          CConsoleThread_OnThreadMessage);
S3RE_HOOK(0x00405990, CConsoleThread_LeaveGame, decltype(&CConsoleThread_LeaveGame), Original_CConsoleThread_LeaveGame,
          CConsoleThread_LeaveGame);
S3RE_HOOK(0x00405600, CConsoleThread_LeaveMenus, decltype(&CConsoleThread_LeaveMenus), Original_CConsoleThread_LeaveMenus,
          CConsoleThread_LeaveMenus);

using Vf06Fn = decltype(&CConsoleThread_vf06);
S3RE_HOOK(0x00405b00, CConsoleThread_vf06, Vf06Fn, Original_CConsoleThread_vf06, CConsoleThread_vf06);
using Vf07Fn = decltype(&CConsoleThread_vf07);
S3RE_HOOK(0x00405b10, CConsoleThread_vf07, Vf07Fn, Original_CConsoleThread_vf07, CConsoleThread_vf07);
S3RE_HOOK(0x00409e50, String_Refcnt, decltype(&String_Refcnt), Original_String_Refcnt, String_Refcnt);
using EqualsFn = decltype(&WCValOrderedVector_String_Equals);
S3RE_HOOK(0x00409bd0, WCValOrderedVector_String_Equals, EqualsFn, Original_WCValOrderedVector_String_Equals,
          WCValOrderedVector_String_Equals);
using ApplyFn = decltype(&ostream_ApplyManipulator);
S3RE_HOOK(0x004063f0, ostream_ApplyManipulator, ApplyFn, Original_ostream_ApplyManipulator,
          ostream_ApplyManipulator);

namespace {
constexpr std::uintptr_t kOstreamFlush = 0x0061c6db;  // MSVCIRT ostream::flush (platform)
}  // namespace

// Purpose: The flush manipulator (`stream << flush`): writes out what the
// stream has buffered.
msvc6::old_ios::Ostream* __cdecl ostream_Flush(msvc6::old_ios::Ostream* stream) {
    return S3RE_CALL(kOstreamFlush, msvc6::old_ios::Host_Ostream_Flush)(stream, nullptr);
}

using StreamFn = decltype(&ostream_Flush);
S3RE_HOOK(0x00406410, ostream_Flush, StreamFn, Original_ostream_Flush, ostream_Flush);

}  // namespace s3re::game
