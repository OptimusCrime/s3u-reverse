// Players who have left a network game (Dirk\Net.cpp).

#include "game/net/message_bytes.h"
#include "game/net/net_help_layout.h"
#include "game/framework/local_player.h"
#include "game/net/net_session_layout.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/logic/message_queue.h"
#include "game/net/net_thread_layout.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
namespace rtti {
struct TypeDescriptor;
}  // namespace rtti
}  // namespace s3re::msvc6
namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti
namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::game {

namespace {

constexpr int kPlayers = 20;
constexpr std::uint32_t kAckDumpPlayers = 11;     // the NoAck log shows players 0..10
constexpr std::uint32_t kAssertLine = 1875;       // Net.cpp line of "Es dürfen keine Spieler hinzustossen"
constexpr std::uint8_t kMessagePlayerLeft = 5;    // net -> logic {5, player, 8, 0, 0}
constexpr std::uint8_t kMessageStopPlayback = 4;  // net -> logic {4, 1, 4, 1}
constexpr std::uint8_t kMessageNewHost = 0x16;    // net message {0x16, player, 8, 0, step}
constexpr std::uint8_t kMessageBytes = 8;
constexpr std::uint32_t kNoPlayer = 0xffffffffu;

struct NetMessage {
    std::uint8_t header[4];
    std::uint32_t value;  // +4
};
static_assert(sizeof(NetMessage) == kMessageBytes);

using Member0 = std::uint32_t (*)(std::uint32_t);
using Member1 = std::uint32_t (*)(std::uint32_t, std::uint32_t a);
using Member4 = std::uint32_t (*)(std::uint32_t, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d);

bool Flag(std::uint32_t eax) { return (eax & 0xff) != 0; }

// The player's record as a remote player (null: another kind).
framework::CRemotePlayer* RemotePlayerOf(const net::NetThread* thread, std::uint32_t p) {
    return dynamic_cast<framework::CRemotePlayer*>(thread->session->PlayerOfId(p));
}

using PendingVector = net::AnnounceVector;

// The packets the leaving player was the last to acknowledge are done (0x46e38d).
void AcknowledgeForLeavingPlayer(net::NetThread* thread, std::uint32_t p) {
    PendingVector& pending = thread->pending;
    for (std::uint32_t i = 0; i < pending.size();) {
        net::CAnnounceType* const packet = pending[i];
        if (!Flag(packet->Acknowledge(p))) {
            ++i;
            continue;
        }
        pending.RemoveAt(static_cast<std::int32_t>(i));
        packet->FreeData();
        msvc6::GameOperatorDelete(packet);
    }
}

// The debug log of the packets still pending (0x46e421).
void LogPendingPackets(net::NetThread* thread) {
    const PendingVector& pending = thread->pending;
    DebugLog(texts::kNetNowAnnouncesPending, pending.size());
    if (!pending.empty()) {
        const net::CAnnounceType* const first = pending[0];
        std::uint32_t step = 0;
        std::memcpy(&step, first->data + 6, 4);
        DebugLog(texts::kNetFirstForStep, step);
    }
    for (std::uint32_t i = 0; i < pending.size(); ++i) {
        std::uint32_t acks[kAckDumpPlayers];
        for (std::uint32_t k = kAckDumpPlayers; k-- > 0;) {  // called from player 10 down to 0
            acks[k] = pending[i]->IsAcknowledged(k) & 0xff;
        }
        const std::uint8_t* const data = pending[i]->data;
        DebugLog(texts::kNetNoAck, i, static_cast<std::uint32_t>(data[4]), static_cast<std::uint32_t>(data[5]), acks[0],
                 acks[1], acks[2], acks[3], acks[4], acks[5], acks[6], acks[7], acks[8], acks[9], acks[10]);
    }
}

// Player p has left (0x46e33d).
void HandleLeftPlayer(net::NetThread* thread, std::uint32_t p) {
    DebugLog(texts::kNetPlayerHasLeft, p);
    DebugLog(texts::kNetAnnouncesPending, thread->pending.size());
    AcknowledgeForLeavingPlayer(thread, p);
    if (thread->debug_log != 0) {
        LogPendingPackets(thread);
    }
    NetMessage left{{kMessagePlayerLeft, static_cast<std::uint8_t>(p), kMessageBytes, 0}, 0};
    replay::Hooked_MessageQueue_Push(thread->from_net_queue, &left, 2, 0);
    if (thread->is_host != 0 && Flag(g_gameSettings->HasPlayerId(p))) {
        if (RemotePlayerOf(thread, p) != nullptr) {
            RemotePlayerOf(thread, p)->DestroyPlayer();
        } else {
            thread->session->PlayerOfId(p)->Clear();
        }
    }
    if (thread->ttp_refused != 0 && thread->is_host != 0) {
        thread->BroadcastCorrectExecuteTo();
    }
    if (p != thread->host_index) {
        return;
    }
    // the time server left
    thread->host_player = nullptr;
    thread->host_index = kNoPlayer;
    thread->ttp_refused = 1;
    thread->new_host_time = thread->now;
    DebugLog(texts::kNetTtpActivated);
    if (thread->playing == 0) {
        return;
    }
    thread->playing = 0;
    const std::uint8_t stop[4] = {kMessageStopPlayback, 1, 4, 1};
    replay::Hooked_MessageQueue_Push(thread->from_net_queue, stop, 1, 0);
    if (thread->debug_log != 0) {
        DebugLog(texts::kNetEventPlaybackStopped);
    }
}

// No time server: maybe we become it (0x46eb9f).
void TakeOverAsHost(net::NetThread* thread) {
    DebugLog(texts::kNetNoTimeServer, static_cast<std::uint32_t>(thread->ttp_refused));
    if (!Flag(thread->session->IsTimeServer())) {
        return;
    }
    DebugLog(texts::kNetNewTimeServer);
    thread->host_index = thread->local_index;
    net::NewHostMessage newHost{{kMessageNewHost, static_cast<std::uint8_t>(thread->local_index), kMessageBytes, 0},
                                thread->last_step};
    std::uint32_t packet[3];
    std::memcpy(&packet[1], &newHost, sizeof(newHost));
    thread->is_host = 1;
    packet[0] = thread->Crc32(&packet[1], 2);
    thread->local_player->Send(nullptr, AsBytes(packet, sizeof(packet)));
    DebugLog(texts::kNetNewHostSent);
    std::memset(thread->max_execute_to, 0, sizeof(thread->max_execute_to));
    std::memset(thread->max_execute_received, 0, sizeof(thread->max_execute_received));
    thread->OnNetNewHost(&newHost, thread->host_index);
}

}  // namespace

S3RE_METHOD(0x0046e290, net::NetThread::UpdatePlayerPresence);

// In a network game, notices players that have left (marked, or gone from the session): stops waiting for their
// acknowledgements, tells the game, and when the time server (host) was among them, switches to the "no time server"
// state in which a player may take over as the new host.
void net::NetThread::UpdatePlayerPresence() {
    for (std::uint32_t p = 0; p < kPlayers; ++p) {
        const std::uint8_t wasActive = player_active[p];
        std::uint8_t alive = 0;
        if (player_marks[p] == 0 && wasActive != 0) {
            alive = static_cast<std::uint8_t>(CNetSession_IsNetPlayer(session, p));
        }
        if (p == local_index && alive == 0) {
            DebugLog(texts::kNetLocalPlayerNotActive, p);
        }
        player_marks[p] = 0;
        player_active[p] = alive;
        if (alive != 0) {
            if (wasActive == 0) {
                Win32_ThrowAssertmentFailed(texts::kNetNoPlayersMayJoin, texts::kNetCppFile, kAssertLine);
            }
            continue;
        }
        if (wasActive != 0) {
            HandleLeftPlayer(this, p);
        }
    }
    if (host_player == nullptr && is_host == 0) {
        TakeOverAsHost(this);
    }
}

}  // namespace s3re::game
