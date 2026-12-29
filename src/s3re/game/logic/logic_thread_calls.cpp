// Small CLogicThread members that mostly call others (Volker\LogicInit.cpp,
// LogicDraw.cpp; wip/logic-r8).
//
// CLogicThread::TakeDrawRequest (0x0051f0b0): () thiscall: asks the
//   draw-request event (+0x3d8) whether it is signalled (vtable slot 0,
//   Wait(0 ms, no throw)), resets it (Win32::CEvent::Reset 0x523110) and
//   returns the wait's AL, zero-extended (PrepareDrawData tests EAX).
// CLogicThread::UpdateLobby (0x00541170): () thiscall, every step: when
//   there is a lobby object (+0x66c) and it is connected (0x5dd3a0, AL),
//   the lobby client (+0x670) is polled (CLobbyManager::Update(1) 0x4532f0),
//   then PollLobbyStatus 0x540980 and PollLobbyChat 0x540f40. EAX not used.
// CLogicThread::OnExit (0x0053dab0): () thiscall, vtable slot 6, EAX not
//   used (Win32::CThread::Execute keeps Main's): the wait set's list (+0x3e0)
//   clearAndDestroy (0x60b560), StopMusic 0x53f5c0, the timer's Stop
//   0x60d3e0, the graphics-data semaphore Release(1) 0x53e830,
//   DirectX::CGameThread::OnExit 0x5b6470; the draw-data buffer (+0x3d0)
//   destroyed (0x405a50, probably ~DrawData) and freed, +0x3d0 = 0; each
//   computer player deleted (vtable slot 0, the deleting destructor, with
//   1) and its slot cleared.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CLobbyManager_Update(CLobbyManager* self, void*, std::uint32_t);  // ui/lobby_manager_update.cpp
}  // namespace s3re::game::ui

namespace s3re::watcom {
// Types of the declarations below.
struct IsvSList;
struct SLink;
}  // namespace s3re::watcom

namespace s3re::game {
// Types of the declarations below.
struct DrawDataView;
}  // namespace s3re::game

namespace s3re::game::framework {
// Types of the declarations below.
struct CTimer;
}  // namespace s3re::game::framework

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall WCIsvSListBase_ClearAndDestroy(IsvSList* self, void*);  // watcom/isv_slist.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CEvent_Reset(framework::CEvent* self, void*);  // framework/win32_synchronize.cpp
std::uint32_t __fastcall LobbyClient_CLobbyClient_IsLoggedIn(lobby::LobbyClient* self, void*);  // net/lobby_client.cpp
void __fastcall CLogicThread_PollLobbyStatus(CLogicThread* self, void*);  // logic/logic_lobby.cpp
void __fastcall CLogicThread_PollLobbyChat(CLogicThread* self, void*);  // logic/logic_lobby.cpp
void __fastcall CLogicThread_StopMusic(CLogicThread* self, void*);  // logic/logic_music.cpp
std::uint32_t __fastcall Win32_CTimer_Stop(framework::CTimer* self, void*);  // framework/win32_timer.cpp
std::uint32_t __fastcall Win32_CSemaphore_Release(framework::CWin32Waitable* self, void*, std::uint32_t count);  // framework/win32_synchronize.cpp
void __fastcall DirectX_CGameThread_OnExit(framework::CGameThread* self, void*);  // framework/win32_synchronize.cpp
void __fastcall DrawData_Destroy(DrawDataView* self, void*);  // framework/console_thread_members.cpp

namespace {

constexpr std::uintptr_t kEventReset = 0x00523110;        // Win32::CEvent::Reset
constexpr std::uintptr_t kLobbyConnected = 0x005dd3a0;    // Lobby_sub_5dd3a0 (AL)
constexpr std::uintptr_t kLobbyUpdate = 0x004532f0;       // Menus::priv::CLobbyManager::Update(bool)
constexpr std::uintptr_t kPollLobbyStatus = 0x00540980;   // CLogicThread::PollLobbyStatus
constexpr std::uintptr_t kPollLobbyChat = 0x00540f40;     // CLogicThread::PollLobbyChat
constexpr std::uintptr_t kClearAndDestroy = 0x0060b560;   // WCIsvSListBase::clearAndDestroy
constexpr std::uintptr_t kStopMusic = 0x0053f5c0;         // CLogicThread::StopMusic
constexpr std::uintptr_t kTimerStop = 0x0060d3e0;         // Win32::CTimer::Stop
constexpr std::uintptr_t kSemaphoreRelease = 0x0053e830;  // Win32::CSemaphore::Release(count)
constexpr std::uintptr_t kGameThreadOnExit = 0x005b6470;  // DirectX::CGameThread::OnExit
constexpr std::uintptr_t kDrawDataDestroy = 0x00405a50;   // DrawData::~DrawData (ours, through its hook)
constexpr std::uint32_t kPollOnce = 1;                    // CLobbyManager::Update's argument
constexpr std::uint32_t kReleaseOne = 1;
constexpr std::uint32_t kDeleteObject = 1;                // the deleting destructor's flag

}  // namespace

using ThreadVoidFn = void(__fastcall*)(CLogicThread* self, void* edx);
std::uint32_t __fastcall CLogicThread_TakeDrawRequest(CLogicThread* self, void* edx);
void __fastcall CLogicThread_UpdateLobby(CLogicThread* self, void* edx);
void __fastcall CLogicThread_OnExit(CLogicThread* self, void* edx);

using TakeDrawRequestFn = decltype(&CLogicThread_TakeDrawRequest);
S3RE_HOOK(0x0051f0b0, CLogicThread_TakeDrawRequest, TakeDrawRequestFn, Original_CLogicThread_TakeDrawRequest,
          CLogicThread_TakeDrawRequest);
S3RE_HOOK(0x00541170, CLogicThread_UpdateLobby, decltype(&CLogicThread_UpdateLobby), Original_CLogicThread_UpdateLobby,
          CLogicThread_UpdateLobby);
S3RE_HOOK(0x0053dab0, CLogicThread_OnExit, decltype(&CLogicThread_OnExit), Original_CLogicThread_OnExit, CLogicThread_OnExit);

// Purpose: Whether the draw thread asked for new draw data (the request
// is taken: the event is reset).
std::uint32_t __fastcall CLogicThread_TakeDrawRequest(CLogicThread* self, void* /*edx*/) {
    framework::CEvent* const event = self->draw_request_event;
    const auto signalled = static_cast<std::uint8_t>(event->Wait(0, 0));
    S3RE_CALL(kEventReset, Win32_CEvent_Reset)(self->draw_request_event, nullptr);
    return signalled;
}

// Purpose: Polls the lobby (multiplayer over the Blue Byte lobby) once per
// step when it is connected.
void __fastcall CLogicThread_UpdateLobby(CLogicThread* self, void* /*edx*/) {
    if (self->lobby == nullptr ||
        static_cast<std::uint8_t>(S3RE_CALL(kLobbyConnected, LobbyClient_CLobbyClient_IsLoggedIn)(
            static_cast<lobby::LobbyClient*>(self->lobby), nullptr)) == 0) {
        return;
    }
    S3RE_CALL(kLobbyUpdate, game::ui::CLobbyManager_Update)(self->lobby_client, nullptr, kPollOnce);
    S3RE_CALL(kPollLobbyStatus, CLogicThread_PollLobbyStatus)(self, nullptr);
    S3RE_CALL(kPollLobbyChat, CLogicThread_PollLobbyChat)(self, nullptr);
}

// Purpose: The logic thread's shutdown: stops the music and the tick
// timer, releases the graphics lock, frees the draw data and deletes the
// computer players.
void __fastcall CLogicThread_OnExit(CLogicThread* self, void* /*edx*/) {
    self->CLogicThread::OnExit();
}

void CLogicThread::OnExit() {
    S3RE_CALL(kClearAndDestroy, watcom::WCIsvSListBase_ClearAndDestroy)(wait_set.get(), nullptr);
    S3RE_CALL(kStopMusic, CLogicThread_StopMusic)(this, nullptr);
    S3RE_CALL(kTimerStop, Win32_CTimer_Stop)(timer, nullptr);
    S3RE_CALL(kSemaphoreRelease, Win32_CSemaphore_Release)(g_graphicsDataLock.get(), nullptr, kReleaseOne);
    S3RE_CALL(kGameThreadOnExit, DirectX_CGameThread_OnExit)(this, nullptr);
    if (void* data = draw_data; data != nullptr) {
        S3RE_CALL(kDrawDataDestroy, DrawData_Destroy)(static_cast<DrawDataView*>(data), nullptr);
        msvc6::GameOperatorDelete(data);
    }
    draw_data = nullptr;
    for (ai::ComputerPlayer*& player : computer_players) {
        if (player != nullptr) {
            framework::DestructorOf(player).DeletingDestructor(kDeleteObject);
        }
        player = nullptr;
    }
}

}  // namespace s3re::game
