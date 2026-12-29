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
// CNetSession::SetMaxPlayers (0x00471850; was Net_sub_471850): (count)
//   ret 4: the session description (DPSESSIONDESC2, 0x190 bytes) read
//   (0x5c0900); when its dwMaxPlayers (+0x28) differs from count, it is set
//   to the larger of count and +0x24 and written back (0x5c0930, flags 0).
// CNetSession::ReadConnectionSettings (0x004700e0; was Net_sub_4700e0):
//   the connection settings (DPLCONNECTION, 0x400 bytes) read (0x5c0a90 with
//   id 0); the strings at +0x118 and +0x108 assigned (0x413d70) its player
//   name's short and long names (DPNAME +8, +0xc); its session description
//   gets dwFlags (+4) = 0x44 and dwMaxPlayers (+0x28) = 20; written back
//   (0x5c0ac0(0, 0, settings)). EAX: its (the caller ignores it).
// CNetSession::CloseJoining (0x00471510; was Net_sub_471510): the session
//   description read; DebugLog "NET: dpsd->dwFlags: %u"; dwFlags |= 0x21
//   (DPSESSION_NEWPLAYERSDISABLED | DPSESSION_JOINDISABLED), written back;
//   Net_sub_4718b0(1); the (empty) error hook 0x59f200 on the game settings;
//   +0x100 = 1; the error hook on the session. EAX: the callers ignore it.
// CNetSession::SetPlayerData (0x00470aa0, slot 9; was vf09): (player) ret
//   4: unless +0x100 is set, the player is the local one (+0xf8, id +8) or
//   GameSettings 0x431900 says no: the settings index of the player's id
//   (0x434ec0); -1: DebugLog "NET: SetPlayerData: no netid known for player
//   %x"; else GameSettings 0x435820(index). EAX: whatever the path leaves
//   (CGameLocalPlayer::vf07 0x5bd490, the only caller of the dispatcher
//   0x5bcdc0 that calls it, replaces AL); ours returns 0.
// CNetSession::CreateRemotePlayer (0x00470d50, slot 2; was vf02): (id,
//   data) ret 8: DebugLog "NET: CreateRemotePlayer mit Id %x"; new (0x2c)
//   CRemotePlayer 0x5bd960(id, data); none: ThrowOutOfMemory("lpPlayer",
//   Net.cpp, 2722); 0x5c0ee0(session) on it. EAX: the player.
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

#include "game/framework/running_session.h"
#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/net_bounce_thread_layout.h"
#include "game/net/net_session_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
s3re::game::framework::CPlayer* __stdcall NetPlayerOfId(std::uint32_t id);               // game/net/net_small.cpp
void __fastcall CNetThreadBase_Destroy(s3re::game::framework::CWin32Handle* part, void*);  // game/net/net_thread_base.cpp
void NoOp();                                                                  // game/ai/ai_constant_slots.cpp
framework::CPlayer* __fastcall DirectX_CGameRemotePlayer_Construct(
    s3re::game::framework::CPlayer* self, void*, std::uint32_t id, const s3re::game::framework::DirectPlayName* name);  // game/framework/directx_netsession_game.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
std::uint32_t __cdecl Crt_OperatorDelete(void* block);  // msvc6/crt_heap.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using net::kNetPlayers;
using net::NetThread;

constexpr std::uintptr_t kErrorHook = 0x0059f200;           // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kRemotePlayerConstruct = 0x005bd960;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;    // Win32::ThrowOutOfMemory (ours)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;

constexpr std::uint8_t kMessageMaxExecuteTo = 0x17;
constexpr std::uint32_t kMaxExecuteToBytes = 12;
constexpr std::uint32_t kMaxExecuteToDwords = 3;
constexpr std::uint32_t kPacketBytes = 16;           // CRC + the message
constexpr std::uint32_t kSendGuaranteed = 1;
constexpr std::uint32_t kSessionDescBytes = 0x190;
constexpr std::uint32_t kConnectionBytes = 0x400;
constexpr std::uint32_t kSessionFlagsClosed = 0x21;  // DPSESSION_NEWPLAYERSDISABLED | DPSESSION_JOINDISABLED
constexpr std::uint32_t kSessionFlagsLobby = 0x44;   // DPSESSION_KEEPALIVE | DPSESSION_MIGRATEHOST
constexpr std::uint32_t kLobbyMaxPlayers = 20;
constexpr std::uint32_t kRemotePlayerBytes = sizeof(framework::CGameRemotePlayer);  // 0x2c
constexpr std::uint32_t kLineRemotePlayer = 2722;

static_assert(offsetof(framework::SessionDescription, max_players) == 0x28);
// DPLCONNECTION (the part used).
struct ConnectionSettings {
    std::uint32_t size;          // +0x00
    std::uint32_t flags;         // +0x04
    framework::SessionDescription* session_desc;  // +0x08 a framework::SessionDescription
    const framework::DirectPlayName* player_name;  // +0x0c
};

// DirectPlay writes the record and the texts it points to into one buffer.
union SessionDescBuffer {
    std::uint8_t bytes[kSessionDescBytes];
    framework::SessionDescription desc;
};
union ConnectionBuffer {
    std::uint8_t bytes[kConnectionBytes];
    ConnectionSettings settings;
};

// A node of a skip list of unsigned ints: the pair's 8 bytes, then the links.
using UIntNode = watcom::SkipNode<watcom::KeyValue<std::uint32_t>>;
static_assert(sizeof(void*) != 4 || (sizeof(watcom::SkipNodePair<watcom::KeyValue<std::uint32_t>>) == 8 && sizeof(UIntNode) == 12));
using DestroyPairFn = std::uint32_t(__fastcall*)(watcom::KeyValue<std::uint32_t>* self, void* edx);

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);

}  // namespace

// Purpose: Takes a player's "max execute to" message: up to which step the
// player may run, and its current step (lockstep pacing in multiplayer).
void __fastcall CNetThread_OnMaxExecuteTo(net::NetThread* self, void*, const s3re::game::net::MaxExecuteToMessage* message,
                                                   std::uint32_t player) {
    const std::uint32_t executeTo = message->execute_to;
    const std::uint32_t step = message->step;
    if (self->debug_log != 0) {
        GameDebugLog(texts::kNetMaxExecuteToReceived, executeTo, step);
    }
    self->max_execute_received[player] = 1;
    self->max_execute_to[player] = message->execute_to;
    self->player_steps[player] = message->step;
    self->BroadcastCorrectExecuteTo();
}

// Purpose: Reacts to a new session host: the local player tells the host
// (or, being the host, itself) how far it may execute.
void __fastcall CNetThread_OnNetNewHost(net::NetThread* self, void*, const net::NewHostMessage*, std::uint32_t player) {
    net::MaxExecuteToMessage message{{kMessageMaxExecuteTo, 0, static_cast<std::uint8_t>(kMaxExecuteToBytes), 0}, 0, 0};
    self->host_player = nullptr;
    self->ttp_refused = 1;
    self->new_host_time = self->now;
    self->host_index = 0xFFFFFFFFu;
    GameDebugLog(texts::kNetOnNetNewHost, player, static_cast<std::uint32_t>(self->is_host));
    message.execute_to = self->last_step;
    message.step = self->player_steps[self->local_index];
    if (self->is_host != 0) {
        self->host_index = self->local_index;
        self->OnMaxExecuteTo(&message, self->local_index);
        return;
    }
    self->host_player = self->session->PlayerOfId(player);
    self->host_index = g_gameSettings->NetIdOfPlayer(self->host_player->id);
    std::uint32_t packet[1 + kMaxExecuteToDwords];
    std::memcpy(&packet[1], &message, sizeof(message));
    packet[0] = self->Crc32(&packet[1], kMaxExecuteToDwords);
    self->local_player->Send(self->host_player, kSendGuaranteed, packet, kPacketBytes);
}

// Purpose: Destroys the single-player bounce thread (its helper object,
// then the shared net thread base).
void __fastcall CNetBounceThread_Destroy(s3re::game::framework::CWin32Handle* part, void*) {
    framework::ObjectOfHandle<net::BounceThread>(part)->BounceThread::~BounceThread();
}

net::BounceThread::~BounceThread() noexcept(false) {
    framework::CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCNetBounceThread);
    S3RE_ORIGINAL_VTABLE(handlePart, kCNetBounceThread_sub4);
    if (event_file != nullptr) {
        // Its first virtual function: the deleting destructor.
        framework::DestructorOf(event_file).DeletingDestructor(1);
    }
}

// Purpose: Sets the session's player limit (never below its minimum).
void __fastcall CNetSession_SetMaxPlayers(net::NetSession* self, void*, std::uint32_t count) {
    SessionDescBuffer buffer;
    std::uint32_t size = kSessionDescBytes;
    self->DPGetSessionDesc(&buffer.desc, &size);
    auto* const desc = &buffer.desc;
    if (desc->max_players == count) {
        return;
    }
    const std::uint32_t floor = self->playerIndex.length;
    desc->max_players = floor > count ? floor : count;
    self->DPSetSessionDesc(&buffer.desc, 0);
}

// Purpose: Takes the lobby's connection settings (a game launched from a
// lobby, probably): the player's names, then the session made a 20-player
// session that keeps alive and migrates its host.
std::uint32_t __fastcall CNetSession_ReadConnectionSettings(net::NetSession* self, void*) {
    ConnectionBuffer buffer;
    std::uint32_t size = kConnectionBytes;
    self->DPLGetConnectionSettings(0, buffer.bytes, &size);
    const auto* const settings = &buffer.settings;
    net::NetSession* const session = self;
    (&session->short_name)
        ->AssignTextOrEmpty(
            settings->player_name->shortName);
    (&session->long_name)
        ->AssignTextOrEmpty(
            settings->player_name->longName);
    auto* const desc =
        settings->session_desc;
    desc->flags = kSessionFlagsLobby;
    desc->max_players = kLobbyMaxPlayers;
    return self->DPLSetConnectionSettings(0, 0, buffer.bytes);
}

// Purpose: Closes the session to new players (the game is starting,
// probably).
void __fastcall CNetSession_CloseJoining(net::NetSession* self, void*) {
    SessionDescBuffer buffer;
    std::uint32_t size = kSessionDescBytes;
    self->DPGetSessionDesc(&buffer.desc, &size);
    auto* const desc = &buffer.desc;
    GameDebugLog(texts::kNetSessionDescFlags, desc->flags);
    desc->flags |= kSessionFlagsClosed;
    self->DPSetSessionDesc(&buffer.desc, 0);
    self->SendPlayerSetups(1);
    watcom::ErrorHook(&g_gameSettings.get());
    self->closed = 1;
    watcom::ErrorHook(self);
}

std::uint32_t __fastcall CNetSession_SetPlayerData(net::NetSession* self, void* edx, const std::uint32_t* message);
framework::CPlayer* __fastcall CNetSession_CreateRemotePlayer(net::NetSession* self, void* edx, std::uint32_t id,
                                                              const framework::DirectPlayName* data);

constexpr std::size_t kMessagePlayerId = 2;  // DPMSG_SETPLAYERORGROUPDATA: the DirectPlay id (+8)

void net::NetSession::OnSetPlayerData(const std::uint32_t* message) { CNetSession_SetPlayerData(this, nullptr, message); }

// Purpose: Passes a remote player's changed data on to the game settings.
std::uint32_t __fastcall CNetSession_SetPlayerData(net::NetSession* self, void*, const std::uint32_t* message) {
    net::NetSession* const session = self;
    if (session->closed != 0) {
        return 0;
    }
    const std::uint32_t id = message[kMessagePlayerId];
    if (id == session->local_player->id) {
        return 0;
    }
    if (static_cast<std::uint8_t>(g_gameSettings->FirstSetupHasParty()) == 0) {
        return 0;
    }
    const std::uint32_t index = g_gameSettings->NetIdOfPlayer(message[kMessagePlayerId]);
    if (index != 0xFFFFFFFFu) {
        g_gameSettings->UpdatePlayerFromNet(index);
        return 0;
    }
    GameDebugLog(texts::kNetSetPlayerDataNoNetId, message[kMessagePlayerId]);
    return 0;
}

framework::CPlayer* net::NetSession::CreateRemotePlayer(std::uint32_t id, const framework::DirectPlayName* name) {
    return CNetSession_CreateRemotePlayer(this, nullptr, id, name);
}

// Purpose: Creates the record of a player who joined the session.
framework::CPlayer* __fastcall CNetSession_CreateRemotePlayer(net::NetSession* self, void*, std::uint32_t id,
                                                              const framework::DirectPlayName* data) {
    GameDebugLog(texts::kNetCreateRemotePlayer, id);
    void* const block = msvc6::GameOperatorNew(kRemotePlayerBytes);
    framework::CPlayer* const player =
        block != nullptr ? S3RE_CALL(kRemotePlayerConstruct, DirectX_CGameRemotePlayer_Construct)(
                               static_cast<framework::CPlayer*>(block), nullptr, id, data)
                         : nullptr;
    if (player == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpPlayer, texts::kNetCppFile,
                                                             kLineRemotePlayer);
    }
    player->SetDirectPlay(self);
    return player;
}

// Purpose: Combines the flags of all synchronisation entries (with a log
// line per entry).
std::uint32_t __fastcall CNetSession_CombinedSyncFlags(net::NetSession* self, void*) {
    std::uint32_t flags = 0;
    for (const watcom::SkipLinks* links = self->sync_list->header->next[0]; links != nullptr; links = links->next[0]) {
        const net::SyncInfoNode* const node = net::SyncInfoNode::Of(links);
        GameDebugLog(texts::kNetSyncEntry, node->pair.key, node->pair.value.flags);
        flags |= node->pair.value.flags;
    }
    return flags;
}

// Purpose: Frees a node of a skip list of unsigned ints (through the
// list's own deallocator when it has one).
std::uint32_t __fastcall SkipListUInt_DestroyNode(s3re::watcom::SkipNonTempBase* self, void*, s3re::watcom::SkipLinks* links,
                                                  std::uint32_t level) {
    if (links == nullptr) {
        return 0;
    }
    UIntNode* const node = UIntNode::Of(links);
    S3RE_CALL_FOLDED_RET(DestroyPairFn)(&node->pair, nullptr);  // the pair's empty destructor
    if (self->deallocate != nullptr) {
        return self->deallocate(node, UIntNode::Bytes(level));
    }
    return msvc6::GameOperatorDelete(node);
}

using SetMaxFn = void(__fastcall*)(net::NetSession* self, void* edx, std::uint32_t count);
using VoidFn = void(__fastcall*)(net::NetSession* self, void* edx);

S3RE_HOOK(0x0046d7c0, CNetThread_OnMaxExecuteTo,decltype(&CNetThread_OnMaxExecuteTo), Original_CNetThread_OnMaxExecuteTo,
          CNetThread_OnMaxExecuteTo);
S3RE_HOOK(0x0046d6a0, CNetThread_OnNetNewHost,decltype(&CNetThread_OnNetNewHost), Original_CNetThread_OnNetNewHost, CNetThread_OnNetNewHost);
S3RE_HOOK(0x0046f640, CNetBounceThread_Destroy, decltype(&CNetBounceThread_Destroy), Original_CNetBounceThread_Destroy, CNetBounceThread_Destroy);
S3RE_HOOK(0x00471850, CNetSession_SetMaxPlayers, decltype(&CNetSession_SetMaxPlayers), Original_CNetSession_SetMaxPlayers,
          CNetSession_SetMaxPlayers);
S3RE_HOOK(0x004700e0, CNetSession_ReadConnectionSettings, decltype(&CNetSession_ReadConnectionSettings), Original_CNetSession_ReadConnectionSettings,
          CNetSession_ReadConnectionSettings);
S3RE_HOOK(0x00471510, CNetSession_CloseJoining, decltype(&CNetSession_CloseJoining), Original_CNetSession_CloseJoining, CNetSession_CloseJoining);
S3RE_HOOK(0x00470aa0, CNetSession_SetPlayerData, decltype(&CNetSession_SetPlayerData), Original_CNetSession_SetPlayerData,
          CNetSession_SetPlayerData);
S3RE_HOOK(0x00470d50, CNetSession_CreateRemotePlayer, decltype(&CNetSession_CreateRemotePlayer), Original_CNetSession_CreateRemotePlayer,
          CNetSession_CreateRemotePlayer);
S3RE_HOOK(0x00471df0, CNetSession_CombinedSyncFlags, decltype(&CNetSession_CombinedSyncFlags), Original_CNetSession_CombinedSyncFlags,
          CNetSession_CombinedSyncFlags);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using DestroyNodeFn = decltype(&SkipListUInt_DestroyNode);
S3RE_HOOK(0x004a8f10, SkipListUInt_DestroyNode, DestroyNodeFn, Original_SkipListUInt_DestroyNode, SkipListUInt_DestroyNode);

}  // namespace s3re::game
