// Small CLogicThread members that mostly call others.

#include "game/framework/win32_synchronize.h"
#include "game/framework/win32_timer.h"
#include "game/ai/ai_layout.h"
#include "game/graphics/draw_data_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/world.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <memory>

namespace s3re::game::framework {
struct CTimer;
}  // namespace s3re::game::framework

namespace s3re::game {

namespace {

constexpr std::uint32_t kReleaseOne = 1;

}  // namespace

S3RE_METHOD(0x0051f0b0, CLogicThread::TakeDrawRequest);
S3RE_METHOD(0x00541170, CLogicThread::UpdateLobby);

// Whether the draw thread asked for new draw data (the request is taken: the event is reset).
std::uint32_t CLogicThread::TakeDrawRequest() {
    framework::CEvent* const event = draw_request_event;
    const auto signalled = static_cast<std::uint8_t>(event->Wait(0, 0));
    draw_request_event->Reset();
    return signalled;
}

// Polls the lobby (multiplayer over the Blue Byte lobby) once per step when it is connected.
void CLogicThread::UpdateLobby() {
    if (this->lobby == nullptr ||
        static_cast<std::uint8_t>(static_cast<lobby::LobbyClient*>(this->lobby)->IsLoggedIn()) == 0) {
        return;
    }
    lobby_client->Update();
    PollLobbyStatus();
    PollLobbyChat();
}

void CLogicThread::OnExit() {
    wait_set.Clear();
    this->StopMusic();
    Win32_CTimer_Stop(&timer);
    Win32_CSemaphore_Release(g_graphicsDataLock.get(), kReleaseOne);
    framework::CGameThread::OnExit();
    draw_data.reset();
    for (std::unique_ptr<ai::ComputerPlayer>& player : computer_players) {
        player.reset();
    }
}

}  // namespace s3re::game
