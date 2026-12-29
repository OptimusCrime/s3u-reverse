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
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game::ui {
// Our replacements called here.
std::uint32_t CLobbyManager_Update(CLobbyManager* self, std::uint32_t);  // ui/lobby_manager_update.cpp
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
// Our replacements called here.
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here.
std::uint32_t Win32_CTimer_Stop(framework::CTimer* self);  // framework/win32_timer.cpp
std::uint32_t Win32_CSemaphore_Release(framework::CWin32Waitable* self, std::uint32_t count);  // framework/win32_synchronize.cpp
void DirectX_CGameThread_OnExit(framework::CGameThread* self);  // framework/win32_synchronize.cpp
void DrawData_Destroy(DrawDataView* self);  // framework/console_thread_members.cpp

namespace {

constexpr std::uint32_t kPollOnce = 1;                    // CLobbyManager::Update's argument
constexpr std::uint32_t kReleaseOne = 1;
constexpr std::uint32_t kDeleteObject = 1;                // the deleting destructor's flag

}  // namespace

S3RE_METHOD(0x0051f0b0, CLogicThread::TakeDrawRequest);
S3RE_METHOD(0x00541170, CLogicThread::UpdateLobby);

// Purpose: Whether the draw thread asked for new draw data (the request
// is taken: the event is reset).
std::uint32_t CLogicThread::TakeDrawRequest() {
    framework::CEvent* const event = draw_request_event;
    const auto signalled = static_cast<std::uint8_t>(event->Wait(0, 0));
    draw_request_event->Reset();
    return signalled;
}

// Purpose: Polls the lobby (multiplayer over the Blue Byte lobby) once per
// step when it is connected.
void CLogicThread::UpdateLobby() {
    if (this->lobby == nullptr ||
        static_cast<std::uint8_t>(static_cast<lobby::LobbyClient*>(this->lobby)->IsLoggedIn()) == 0) {
        return;
    }
    game::ui::CLobbyManager_Update(lobby_client, kPollOnce);
    PollLobbyStatus();
    PollLobbyChat();
}

void CLogicThread::OnExit() {
    wait_set.get()->ClearAndDestroy();
    this->StopMusic();
    Win32_CTimer_Stop(timer);
    Win32_CSemaphore_Release(g_graphicsDataLock.get(), kReleaseOne);
    DirectX_CGameThread_OnExit(this);
    if (void* data = draw_data; data != nullptr) {
        DrawData_Destroy(static_cast<DrawDataView*>(data));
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
