// Small members of CNetThread, CNetBounceThread and CNetSession (Dirk\Net.cpp)
// and a skip list node destructor (wip/net-r15). thiscall (ECX = the object)
// unless noted. CNetThread fields: net/net_thread_layout.h.
//
// CNetThread::OnMaxExecuteTo (0x0046d7c0; was Net_sub_46d7c0): (message,
//   player) ret 8, the handler of net message 0x17: with debug logging
//   "NET: MaxExecuteToReceived: %u, %u" (message +4, +8); per player:
//   max_execute_received = 1, max_execute_to = message +4, player_steps =
//   message +8; then CNetThread::BroadcastCorrectExecuteTo 0x46f250. EAX: its (the callers pass it on).
// CNetThread::OnNetNewHost (0x0046d6a0; was Net_sub_46d6a0): (message,
//   player) ret 8, the handler of net message 0x16: a MaxExecuteTo message
//   {0x17, 0, 12, 0; last_step; player_steps[local_index]} on the stack;
//   +0xa0 = 0, ttp_refused = 1, new_host_time = now, host_index = -1;
//   DebugLog "NET: OnNetNewHost: %u %i" (player, +0xa4). With +0xa4 set
//   (the local player is the host): host_index = local_index, then
//   OnMaxExecuteTo(message, local_index) and its EAX. Otherwise: +0xa0 =
//   Net_sub_471590(player) on the session (+0x44), host_index = the
//   game settings' index of that record's id (+8) (0x434ec0), and the
//   message, behind its CRC (0x46dbd0 over 3 dwords), sent to it through
//   the local player's slot 4 (record, 1, packet, 16). EAX: the send's.
// CNetBounceThread::~CNetBounceThread (0x0046f640; ECX = the handle part,
//   the object + 4): the vtables; the object at part +0x50, if any,
//   deleted (slot 0 with 1); ~CNetThreadBase 0x46a050. EAX: its.
// CNetSession::CombinedSyncFlags (0x00471df0; was Net_sub_471df0): walks
//   the WCValSkipListDict<unsigned long, CSyncInfo> at +0x928 (its header
//   +0x70, level-0 links at each node +0): DebugLog "NET: Sync entry %x
//   %u" (key, node -0xc; flags, node -8) per entry; EAX: the OR of the flags.
//   (The iterator's error hook paths are unreachable: the list is never
//   null and the iterator never at its end before the walk.)
// WCSkipListBase<unsigned int>::base_destroy_node (0x004a8f10): (node,
//   level) ret 8: with a node: the element's destructor (folded into the
//   bare `ret` at 0x428720, ECX = node - 8), then the list's deallocator
//   (+0x60; __fastcall(block, level * 4 + 12)) or operator delete. EAX: the
//   deallocator's or operator delete's; 0 without a node.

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
#include "watcom/error_hook.h"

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

// A node of a skip list of unsigned ints: the pair's 8 bytes, then the links.
using UIntNode = watcom::SkipNode<watcom::KeyValue<std::uint32_t>>;

using Member0 = std::uint32_t (*)(std::uintptr_t);
using Member1 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a);

}  // namespace

// Purpose: Takes a player's "max execute to" message: up to which step the
// player may run, and its current step (lockstep pacing in multiplayer).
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

// Purpose: Reacts to a new session host: the local player tells the host
// (or, being the host, itself) how far it may execute.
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

// Purpose: Sets the session's player limit (never below its minimum).
void net::NetSession::SetMaxPlayers(std::uint32_t count) {
    framework::CRunningSession description = GetSessionDesc();
    if (description.max_players == count) {
        return;
    }
    description.max_players = std::max(playerIndex.size(), count);
    Network().Change(description);
}

// Purpose: Closes the session to new players (the game is starting,
// probably).
void net::NetSession::CloseJoining() {
    framework::CRunningSession description = GetSessionDesc();
    DebugLog(texts::kNetSessionDescFlags, description.flags);
    description.flags |=
        framework::session_flags::kSessionNewPlayersDisabled | framework::session_flags::kSessionJoinDisabled;
    Network().Change(description);
    SendPlayerSetups(1);
    watcom::ErrorHook(&g_gameSettings.get());
    closed = 1;
    watcom::ErrorHook(this);
}

// Purpose: Passes a remote player's changed data on to the game settings.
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

// Purpose: Creates the record of a player who joined the session.
framework::CPlayer* net::NetSession::CreateRemotePlayer(const host::Player& player) {
    DebugLog(texts::kNetCreateRemotePlayer, player.id);
    return new framework::CGameRemotePlayer(player);
}

// Purpose: Combines the flags of all synchronisation entries (with a log
// line per entry).
std::uint32_t net::NetSession::CombinedSyncFlags() {
    std::uint32_t flags = 0;
    for (const watcom::SkipLinks* links = sync_list.header->next[0]; links != nullptr; links = links->next[0]) {
        const net::SyncInfoNode* const node = net::SyncInfoNode::Of(links);
        DebugLog(texts::kNetSyncEntry, node->pair.key, node->pair.value.flags);
        flags |= node->pair.value.flags;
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
