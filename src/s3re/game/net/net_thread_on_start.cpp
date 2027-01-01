// The in-game network thread's start (Dirk\Net.cpp).

#include "containers/vector.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/event_file_layout.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/clock.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using net::NetThread;

constexpr std::uint32_t kReadMode = 0;  // CEventFile::Open
constexpr std::uint32_t kWriteMode = 1;
constexpr std::uint32_t kTimeoutDefault = 30000;  // ms
constexpr std::uint32_t kTimeout1 = 60000;
constexpr std::uint32_t kTimeout2 = 240000;
constexpr std::size_t kClearedDwords = 13;  // ..+0x87 zeroed

std::uint32_t PlayerNetId(const framework::CPlayer* player) { return g_gameSettings->NetIdOfPlayer(player->id); }
// The local player, which player is the time server (0x46a749).
void FindPlayers(NetThread* thread) {
    thread->InitCrcTable();
    thread->local_player = thread->session->LocalPlayer();
    thread->local_index = PlayerNetId(thread->local_player);
    const framework::CPlayer* reported;
    if ((thread->session->IsTimeServer() & 0xff) != 0) {
        if (thread->debug_log != 0) {
            DebugLog(texts::kNetTimeServer);
        }
        reported = thread->local_player;
        thread->is_host = 1;
        thread->host_player = nullptr;
    } else {
        thread->is_host = 0;
        thread->host_player = thread->session->RemotePlayer();
        reported = thread->host_player;
    }
    thread->host_index = PlayerNetId(reported);
}

// The per-player times and marks (0x46a81b).
void ResetPlayers(NetThread* thread, const containers::SortedVector<int>& ids) {
    for (int i = 0; i < net::kNetPlayers; ++i) {
        thread->player_active[i] = 0;
        thread->bad_packet_times[i] = Milliseconds();
    }
    for (std::uint32_t i = 0; i < ids.size(); ++i) {
        thread->player_active[ids[i]] = 1;
        const std::uint32_t time = Milliseconds();
        thread->player_times[ids[i]] = time;
        thread->player_misses[ids[i]] = 0;
        thread->player_marks[ids[i]] = 0;
    }
}

// The -record / -play event file (0x46aa09).
void OpenEventFile(NetThread* thread) {
    if (thread->recording != 0) {
        thread->event_file->Open(g_gameSettings->String18(), kWriteMode);
    } else if (thread->playing != 0) {
        thread->event_file->Open(g_gameSettings->String18(), kReadMode);
        thread->play_last_step = thread->event_file->GetLastStep();
    }
}

std::uint32_t SilenceTimeout() {
    switch (g_gameSettings->ValueC8()) {
    case 1: return kTimeout1;
    case 2: return kTimeout2;
    default: return kTimeoutDefault;
    }
}

}  // namespace

void net::NetThread::OnStart() {
    containers::SortedVector<int> ids;
    FindPlayers(this);
    ids = g_gameSettings->SortedPlayerIdsOfType1();
    ResetPlayers(this, ids);
    waits.Append(framework::CLocalPlayer::WaitableOf(local_player));
    waits.Append(to_net_queue);
    auto* const cleared = &packets_received;  // the 13 counters up to tick_count
    for (std::size_t i = 0; i < kClearedDwords; ++i) {
        cleared[i] = 0;
    }
    OpenEventFile(this);
    silence_timeout = SilenceTimeout();
    net::NetThreadBase::OnStart();
    if (debug_log != 0) {
        DebugLog(texts::kNetPlayerCount, ids.size());
    }
}

}  // namespace s3re::game
