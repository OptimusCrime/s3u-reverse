// Small members of the network thread and the network session (Dirk\Net.cpp).

#include "game/net/message_bytes.h"
#include "game/strings.h"
#include "game/net/event_file_layout.h"
#include "game/framework/running_session.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/net_bounce_thread_layout.h"
#include "game/net/net_session_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uint8_t kMessageMaxExecuteTo = 0x17;
constexpr std::uint32_t kMaxExecuteToBytes = 12;
constexpr std::uint32_t kMaxExecuteToDwords = 3;
constexpr std::uint32_t kPacketBytes = 16;  // CRC + the message

using Member0 = std::uint32_t (*)(std::uintptr_t);
using Member1 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a);

}  // namespace

// Takes a player's "max execute to" message: up to which step the player may run, and its current step (lockstep pacing
// in multiplayer).
void net::NetThread::OnMaxExecuteTo(const s3re::game::net::MaxExecuteToMessage* message, std::uint32_t player) {
    const std::uint32_t executeTo = message->execute_to;
    const std::uint32_t step = message->step;
    if (debug_log != 0) {
        DebugLog(texts::kNetMaxExecuteToReceived, executeTo, step);
    }
    max_execute_received[player] = 1;
    max_execute_to[player] = message->execute_to;
    player_steps[player] = message->step;
    BroadcastCorrectExecuteTo();
}

// Reacts to a new session host: the local player tells the host (or, being the host, itself) how far it may execute.
void net::NetThread::OnNetNewHost(const net::NewHostMessage*, std::uint32_t player) {
    net::MaxExecuteToMessage message{{kMessageMaxExecuteTo, 0, static_cast<std::uint8_t>(kMaxExecuteToBytes), 0}, 0, 0};
    host_player = nullptr;
    ttp_refused = 1;
    new_host_time = now;
    host_index = 0xFFFFFFFFu;
    DebugLog(texts::kNetOnNetNewHost, player, static_cast<std::uint32_t>(is_host));
    message.execute_to = last_step;
    message.step = player_steps[local_index];
    if (is_host != 0) {
        host_index = local_index;
        OnMaxExecuteTo(&message, local_index);
        return;
    }
    host_player = session->PlayerOfId(player);
    host_index = g_gameSettings->NetIdOfPlayer(host_player->id);
    std::uint32_t packet[1 + kMaxExecuteToDwords];
    std::memcpy(&packet[1], &message, sizeof(message));
    packet[0] = Crc32(&packet[1], kMaxExecuteToDwords);
    local_player->Send(host_player, AsBytes(packet, kPacketBytes));
}

net::BounceThread::~BounceThread() noexcept(false) { delete event_file; }

// Sets the session's player limit (never below its minimum).
void net::NetSession::SetMaxPlayers(std::uint32_t count) {
    framework::CRunningSession description = GetSessionDesc();
    if (description.max_players == count) {
        return;
    }
    description.max_players = std::max(playerIndex.size(), count);
    Network().Change(description);
}

// Closes the session to new players (the game is starting, probably).
void net::NetSession::CloseJoining() {
    framework::CRunningSession description = GetSessionDesc();
    DebugLog(texts::kNetSessionDescFlags, description.flags);
    description.flags |=
        framework::session_flags::kSessionNewPlayersDisabled | framework::session_flags::kSessionJoinDisabled;
    Network().Change(description);
    SendPlayerSetups(1);
    closed = 1;
}

// Passes a remote player's changed data on to the game settings.
void net::NetSession::OnSetPlayerData(std::uint32_t id) {
    if (closed != 0 || id == local_player->id) {
        return;
    }
    if (static_cast<std::uint8_t>(g_gameSettings->FirstSetupHasParty()) == 0) {
        return;
    }
    const std::uint32_t index = g_gameSettings->NetIdOfPlayer(id);
    if (index != 0xFFFFFFFFu) {
        g_gameSettings->UpdatePlayerFromNet(index);
        return;
    }
    DebugLog(texts::kNetSetPlayerDataNoNetId, id);
}

// Creates the record of a player who joined the session.
framework::CPlayer* net::NetSession::CreateRemotePlayer(const host::Player& player) {
    DebugLog(texts::kNetCreateRemotePlayer, player.id);
    return new framework::CGameRemotePlayer(player);
}

// Combines the flags of all synchronisation entries (with a log line per entry).
std::uint32_t net::NetSession::CombinedSyncFlags() {
    std::uint32_t flags = 0;
    for (const auto& [id, info] : sync_list) {
        DebugLog(texts::kNetSyncEntry, id, info.flags);
        flags |= info.flags;
    }
    return flags;
}

S3RE_METHOD(0x0046d7c0, net::NetThread::OnMaxExecuteTo);
S3RE_METHOD(0x0046d6a0, net::NetThread::OnNetNewHost);
S3RE_METHOD(0x00471850, net::NetSession::SetMaxPlayers);
S3RE_METHOD(0x00471510, net::NetSession::CloseJoining);
S3RE_METHOD(0x00470aa0, net::NetSession::OnSetPlayerData);
S3RE_METHOD(0x00470d50, net::NetSession::CreateRemotePlayer);
S3RE_METHOD(0x00471df0, net::NetSession::CombinedSyncFlags);
using Member2 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a, std::uint32_t b);

}  // namespace s3re::game
