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
//   +0xa0 = 0, ttp_refused = 1, new_host_time = now, status_player = -1;
//   DebugLog "NET: OnNetNewHost: %u %i" (player, +0xa4). With +0xa4 set
//   (the local player is the host): status_player = local_index, then
//   OnMaxExecuteTo(message, local_index) and its EAX. Otherwise: +0xa0 =
//   Net_sub_471590(player) on the session (+0x44), status_player = the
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

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall CNetThread_BroadcastCorrectExecuteTo(::s3re::game::net::NetThread* self,
                                                              void*);  // game/net/net_thread_broadcast_execute.cpp
std::uint32_t __stdcall NetPlayerOfId(std::uint32_t id);               // game/net/net_small.cpp
std::uint32_t __fastcall GameSettings_NetIdOfPlayer(::s3re::game::GameSettings* self, void*,
                                                    std::uint32_t id);  // game/ui/game_settings_player_update.cpp
std::uint32_t __fastcall CNetThread_Crc32(std::uintptr_t self, void*, std::uint32_t data,
                                          std::int32_t dwords);               // game/net/net_small.cpp
std::uint32_t __fastcall CNetThreadBase_Destroy(std::uintptr_t part, void*);  // game/net/net_thread_base.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPGetSessionDesc(void* self, void*, std::uint32_t a,
                                                              std::uint32_t b);  // game/framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPSetSessionDesc(void* self, void*, std::uint32_t a,
                                                              std::uint32_t b);  // game/framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPLGetConnectionSettings(
    void* self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c);  // game/framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPLSetConnectionSettings(
    void* self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c);  // game/framework/directx_play.cpp
std::uint32_t __fastcall CNetSession_SendPlayerSetups(std::uintptr_t self, void*,
                                                      std::uint32_t closed);  // game/net/net_session_setups.cpp
void NoOp();                                                                  // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall GameSettings_FirstSetupHasParty(::s3re::game::GameSettings* self,
                                                         void*);  // game/ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_UpdatePlayerFromNet(
    ::s3re::game::GameSettings* self, void*, std::uint32_t id);  // game/ui/game_settings_player_update.cpp
void* __fastcall DirectX_CGameRemotePlayer_Construct(
    void* self, void*, std::uint32_t id, std::uint32_t name);  // game/framework/directx_netsession_game.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
std::uint32_t __fastcall DirectX_CPlayer_SetDirectPlay(
    void* self, void*, std::uint32_t directPlay);  // game/framework/directx_play.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
void Crt_OperatorDelete();  // msvc6/crt_heap.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using net::kNetPlayers;
using net::NetThread;

constexpr std::uintptr_t kNet46f250 = 0x0046f250;           // CNetThread::BroadcastCorrectExecuteTo (ours)
constexpr std::uintptr_t kOnMaxExecuteTo = 0x0046d7c0;      // CNetThread::OnMaxExecuteTo (ours, below)
constexpr std::uintptr_t kSessionHostRecord = 0x00471590;   // Net_sub_471590 (the session's player record)
constexpr std::uintptr_t kSettingsPlayerIndex = 0x00434ec0;  // GameSetup_sub_434ec0 (index of a net id; -1: none)
constexpr std::uintptr_t kCrc32 = 0x0046dbd0;               // CNetThread's packet CRC
constexpr std::uintptr_t kNetThreadBaseDestroy = 0x0046a050;  // CNetThreadBase::~CNetThreadBase (ours)
constexpr std::uintptr_t kGetSessionDesc = 0x005c0900;      // DirectX::CNetSession: read the session description
constexpr std::uintptr_t kSetSessionDesc = 0x005c0930;      // ... write it
constexpr std::uintptr_t kGetConnectionSettings = 0x005c0a90;
constexpr std::uintptr_t kSetConnectionSettings = 0x005c0ac0;
constexpr std::uintptr_t kStringAssignText = 0x00413d70;    // std::string = const char*
constexpr std::uintptr_t kNet4718b0 = 0x004718b0;           // Net_sub_4718b0
constexpr std::uintptr_t kErrorHook = 0x0059f200;           // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kSettingsAcceptsPlayerData = 0x00431900;  // GameSettings (bool)
constexpr std::uintptr_t kSettingsSetPlayerData = 0x00435820;
constexpr std::uintptr_t kRemotePlayerConstruct = 0x005bd960;
constexpr std::uintptr_t kPlayerAttach = 0x005c0ee0;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;    // Win32::ThrowOutOfMemory (ours)
constexpr std::uintptr_t kFoldedDestructor = 0x00428720;    // a bare `ret` (DebugLog in this build)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;

// The game settings object.
std::uint32_t GameSettingsAddress() {
    return static_cast<std::uint32_t>(g_gameSettings.address());
}

constexpr std::uint8_t kMessageMaxExecuteTo = 0x17;
constexpr std::uint32_t kMaxExecuteToBytes = 12;
constexpr std::uint32_t kMaxExecuteToDwords = 3;
constexpr std::uint32_t kPacketBytes = 16;           // CRC + the message
constexpr std::uint32_t kSendSlot = 4;               // DirectX::CLocalPlayer: send
constexpr std::uint32_t kSendGuaranteed = 1;
constexpr std::uint32_t kSessionDescBytes = 0x190;
constexpr std::uint32_t kConnectionBytes = 0x400;
constexpr std::uint32_t kSessionFlagsClosed = 0x21;  // DPSESSION_NEWPLAYERSDISABLED | DPSESSION_JOINDISABLED
constexpr std::uint32_t kSessionFlagsLobby = 0x44;   // DPSESSION_KEEPALIVE | DPSESSION_MIGRATEHOST
constexpr std::uint32_t kLobbyMaxPlayers = 20;
constexpr std::uint32_t kRemotePlayerBytes = 0x2c;
constexpr std::uint32_t kLineRemotePlayer = 2722;
constexpr std::uint32_t kHandlePart = 4;

#pragma pack(push, 1)
// DPSESSIONDESC2 (the part used).
struct SessionDesc {
    std::uint32_t size;          // +0x00
    std::uint32_t flags;         // +0x04
    std::uint8_t guids[0x20];    // +0x08
    std::uint32_t max_players;   // +0x28
};
static_assert(offsetof(SessionDesc, max_players) == 0x28);
// DPLCONNECTION (the part used).
struct ConnectionSettings {
    std::uint32_t size;          // +0x00
    std::uint32_t flags;         // +0x04
    std::uint32_t session_desc;  // +0x08 a SessionDesc
    std::uint32_t player_name;   // +0x0c a DPNAME {size, flags, short name, long name}
};
// The members of CNetSession used here.
struct NetSession {
    std::uint8_t unk000[0x24];
    std::uint32_t min_max_players;  // +0x24 SetMaxPlayers never sets fewer
    std::uint8_t unk028[0xf8 - 0x28];
    std::uint32_t local_player;     // +0xf8 the local player's record (+8 its id)
    std::uint32_t unk0fc;
    std::uint8_t closed;            // +0x100 CloseJoining sets it; SetPlayerData then ignores players
    std::uint8_t unk101[0x108 - 0x101];
    std::uint8_t long_name[0x10];   // +0x108 std::string
    std::uint8_t short_name[0x10];  // +0x118 std::string
    std::uint8_t unk128[0x928 - 0x128];
    std::uint8_t sync_list[0x74];   // +0x928 WCValSkipListDict<unsigned long, CSyncInfo> (+0x70 its header)
};
#pragma pack(pop)
static_assert(offsetof(NetSession, local_player) == 0xf8);
static_assert(offsetof(NetSession, closed) == 0x100);
static_assert(offsetof(NetSession, long_name) == 0x108);
static_assert(offsetof(NetSession, short_name) == 0x118);
static_assert(offsetof(NetSession, sync_list) == 0x928);
constexpr std::uint32_t kSkipListHeader = 0x70;

// A skip list node's fields before its level-0 link.
constexpr std::uint32_t kSyncKey = 0x0c;    // node - 0xc
constexpr std::uint32_t kSyncFlags = 0x08;  // node - 8
constexpr std::uint32_t kNodeElement = 8;   // the block starts 8 bytes before the link
constexpr std::uint32_t kListDeallocator = 0x60;

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using FastFn = std::uint32_t(__fastcall*)(std::uint32_t ecx, std::uint32_t edx);
using DeleteFn = std::uint32_t(__cdecl*)(std::uint32_t block);

std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t& DwordAt(std::uint32_t address) {
    return *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(address));  // raw-ok: records the game hands over
}
std::uint32_t Call1(std::uintptr_t function, std::uintptr_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(function)(self, nullptr, a);
}
NetThread* AsThread(std::uintptr_t self) {
    return reinterpret_cast<NetThread*>(self);
}
NetSession* AsSession(std::uintptr_t self) {
    return reinterpret_cast<NetSession*>(self);
}

}  // namespace

// Purpose: Takes a player's "max execute to" message: up to which step the
// player may run, and its current step (lockstep pacing in multiplayer).
std::uint32_t __fastcall CNetThread_OnMaxExecuteTo(std::uintptr_t self, void*, std::uint32_t message,
                                                   std::uint32_t player) {
    NetThread* const thread = AsThread(self);
    const std::uint32_t executeTo = DwordAt(message + 4);
    const std::uint32_t step = DwordAt(message + 8);
    if (thread->debug_log != 0) {
        GameDebugLog(texts::kNetMaxExecuteToReceived, executeTo, step);
    }
    thread->max_execute_received[player] = 1;
    thread->max_execute_to[player] = DwordAt(message + 4);
    thread->player_steps[player] = DwordAt(message + 8);
    return S3RE_CALL(kNet46f250, CNetThread_BroadcastCorrectExecuteTo)(
        reinterpret_cast<net::NetThread*>(static_cast<std::uintptr_t>(self)), nullptr);
}

// Purpose: Reacts to a new session host: the local player tells the host
// (or, being the host, itself) how far it may execute.
std::uint32_t __fastcall CNetThread_OnNetNewHost(std::uintptr_t self, void*, std::uint32_t, std::uint32_t player) {
    NetThread* const thread = AsThread(self);
    std::uint32_t message[kMaxExecuteToDwords] = {};
    auto* const header = reinterpret_cast<std::uint8_t*>(message);
    header[0] = kMessageMaxExecuteTo;
    header[1] = 0;
    header[2] = static_cast<std::uint8_t>(kMaxExecuteToBytes);
    header[3] = 0;
    thread->unk0a0 = 0;
    thread->ttp_refused = 1;
    thread->new_host_time = thread->now;
    thread->status_player = 0xFFFFFFFFu;
    GameDebugLog(texts::kNetOnNetNewHost, player, static_cast<std::uint32_t>(thread->status_zero));
    message[1] = thread->last_step;
    message[2] = thread->player_steps[thread->local_index];
    if (thread->status_zero != 0) {
        thread->status_player = thread->local_index;
        return S3RE_CALL(kOnMaxExecuteTo, CNetThread_OnMaxExecuteTo)(self, nullptr, Address(message),
                                                                     thread->local_index);
    }
    const std::uint32_t host =
        S3RE_CALL_AS(kSessionHostRecord, NetPlayerOfId, Member1)(thread->session, nullptr, player);
    thread->unk0a0 = host;
    thread->status_player = S3RE_CALL(kSettingsPlayerIndex, GameSettings_NetIdOfPlayer)(
        reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(GameSettingsAddress())), nullptr,
        DwordAt(host + 8));
    std::uint32_t packet[1 + kMaxExecuteToDwords] = {0, message[0], message[1], message[2]};
    packet[0] = S3RE_CALL(kCrc32, CNetThread_Crc32)(self, nullptr, Address(&packet[1]), kMaxExecuteToDwords);
    const std::uint32_t localPlayer = thread->local_player;
    const std::uint32_t send = reinterpret_cast<const std::uint32_t*>(DwordAt(localPlayer))[kSendSlot];
    using SendFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t to, std::uint32_t flags,
                                              std::uint32_t data, std::uint32_t size);
    return reinterpret_cast<SendFn>(send)(localPlayer, nullptr, thread->unk0a0, kSendGuaranteed, Address(packet),
                                          kPacketBytes);
}

// Purpose: Destroys the single-player bounce thread (its helper object,
// then the shared net thread base).
std::uint32_t __fastcall CNetBounceThread_Destroy(std::uintptr_t part, void*) {
    DwordAt(static_cast<std::uint32_t>(part - kHandlePart)) = vtables::kCNetBounceThread;
    DwordAt(static_cast<std::uint32_t>(part)) = vtables::kCNetBounceThread_sub4;
    const std::uint32_t owned = DwordAt(static_cast<std::uint32_t>(part + 0x50));
    if (owned != 0) {
        const std::uint32_t destructor = DwordAt(DwordAt(owned));
        Call1(destructor, owned, 1);
    }
    return S3RE_CALL(kNetThreadBaseDestroy, CNetThreadBase_Destroy)(part, nullptr);
}

// Purpose: Sets the session's player limit (never below its minimum).
void __fastcall CNetSession_SetMaxPlayers(std::uintptr_t self, void*, std::uint32_t count) {
    std::uint8_t buffer[kSessionDescBytes];
    std::uint32_t size = kSessionDescBytes;
    S3RE_CALL(kGetSessionDesc, DirectX_CDirectPlay_DPGetSessionDesc)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, Address(buffer), Address(&size));
    auto* const desc = reinterpret_cast<SessionDesc*>(buffer);
    if (desc->max_players == count) {
        return;
    }
    const std::uint32_t floor = AsSession(self)->min_max_players;
    desc->max_players = floor > count ? floor : count;
    S3RE_CALL(kSetSessionDesc, DirectX_CDirectPlay_DPSetSessionDesc)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, Address(buffer), 0);
}

// Purpose: Takes the lobby's connection settings (a game launched from a
// lobby, probably): the player's names, then the session made a 20-player
// session that keeps alive and migrates its host.
std::uint32_t __fastcall CNetSession_ReadConnectionSettings(std::uintptr_t self, void*) {
    std::uint8_t buffer[kConnectionBytes];
    std::uint32_t size = kConnectionBytes;
    S3RE_CALL(kGetConnectionSettings, DirectX_CDirectPlay_DPLGetConnectionSettings)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, 0, Address(buffer), Address(&size));
    const auto* const settings = reinterpret_cast<const ConnectionSettings*>(buffer);
    NetSession* const session = AsSession(self);
    S3RE_CALL(kStringAssignText, msvc6::String_AssignTextOrEmpty)(
        reinterpret_cast<msvc6::String*>(session->short_name), nullptr,
        reinterpret_cast<const char*>(static_cast<std::uintptr_t>(DwordAt(settings->player_name + 8))));
    S3RE_CALL(kStringAssignText, msvc6::String_AssignTextOrEmpty)(
        reinterpret_cast<msvc6::String*>(session->long_name), nullptr,
        reinterpret_cast<const char*>(static_cast<std::uintptr_t>(DwordAt(settings->player_name + 12))));
    auto* const desc = reinterpret_cast<SessionDesc*>(static_cast<std::uintptr_t>(settings->session_desc));
    desc->flags = kSessionFlagsLobby;
    desc->max_players = kLobbyMaxPlayers;
    return S3RE_CALL(kSetConnectionSettings, DirectX_CDirectPlay_DPLSetConnectionSettings)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, 0, 0, Address(buffer));
}

// Purpose: Closes the session to new players (the game is starting,
// probably).
void __fastcall CNetSession_CloseJoining(std::uintptr_t self, void*) {
    std::uint8_t buffer[kSessionDescBytes];
    std::uint32_t size = kSessionDescBytes;
    S3RE_CALL(kGetSessionDesc, DirectX_CDirectPlay_DPGetSessionDesc)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, Address(buffer), Address(&size));
    auto* const desc = reinterpret_cast<SessionDesc*>(buffer);
    GameDebugLog(texts::kNetSessionDescFlags, desc->flags);
    desc->flags |= kSessionFlagsClosed;
    S3RE_CALL(kSetSessionDesc, DirectX_CDirectPlay_DPSetSessionDesc)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, Address(buffer), 0);
    S3RE_CALL(kNet4718b0, CNetSession_SendPlayerSetups)(self, nullptr, 1);
    S3RE_CALL_AS(kErrorHook, NoOp, Member0)(GameSettingsAddress(), nullptr);
    AsSession(self)->closed = 1;
    S3RE_CALL_AS(kErrorHook, NoOp, Member0)(self, nullptr);
}

// Purpose: Passes a remote player's changed data on to the game settings.
std::uint32_t __fastcall CNetSession_SetPlayerData(std::uintptr_t self, void*, std::uint32_t player) {
    NetSession* const session = AsSession(self);
    if (session->closed != 0) {
        return 0;
    }
    const std::uint32_t id = DwordAt(player + 8);
    if (id == DwordAt(session->local_player + 8)) {
        return 0;
    }
    if (static_cast<std::uint8_t>(S3RE_CALL(kSettingsAcceptsPlayerData, GameSettings_FirstSetupHasParty)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(GameSettingsAddress())), nullptr)) == 0) {
        return 0;
    }
    const std::uint32_t index = S3RE_CALL(kSettingsPlayerIndex, GameSettings_NetIdOfPlayer)(
        reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(GameSettingsAddress())), nullptr,
        DwordAt(player + 8));
    if (index != 0xFFFFFFFFu) {
        S3RE_CALL(kSettingsSetPlayerData, GameSettings_UpdatePlayerFromNet)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(GameSettingsAddress())), nullptr, index);
        return 0;
    }
    GameDebugLog(texts::kNetSetPlayerDataNoNetId, DwordAt(player + 8));
    return 0;
}

// Purpose: Creates the record of a player who joined the session.
std::uint32_t __fastcall CNetSession_CreateRemotePlayer(std::uintptr_t self, void*, std::uint32_t id,
                                                        std::uint32_t data) {
    GameDebugLog(texts::kNetCreateRemotePlayer, id);
    void* const block = msvc6::GameOperatorNew(kRemotePlayerBytes);
    const std::uint32_t player =
        block != nullptr ? Address(S3RE_CALL(kRemotePlayerConstruct, DirectX_CGameRemotePlayer_Construct)(
                               block, nullptr, id, data))
                         : 0;
    if (player == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpPlayer, texts::kNetCppFile,
                                                             kLineRemotePlayer);
    }
    S3RE_CALL(kPlayerAttach, DirectX_CPlayer_SetDirectPlay)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(player)), nullptr, static_cast<std::uint32_t>(self));
    return player;
}

// Purpose: Combines the flags of all synchronisation entries (with a log
// line per entry).
std::uint32_t __fastcall CNetSession_CombinedSyncFlags(std::uintptr_t self, void*) {
    std::uint32_t flags = 0;
    std::uint32_t node = DwordAt(Address(AsSession(self)->sync_list) + kSkipListHeader);
    for (node = DwordAt(node); node != 0; node = DwordAt(node)) {
        GameDebugLog(texts::kNetSyncEntry, DwordAt(node - kSyncKey), DwordAt(node - kSyncFlags));
        flags |= DwordAt(node - kSyncFlags);
    }
    return flags;
}

// Purpose: Frees a node of a skip list of unsigned ints (through the
// list's own deallocator when it has one).
std::uint32_t __fastcall SkipListUInt_DestroyNode(std::uintptr_t self, void*, std::uint32_t node,
                                                  std::uint32_t level) {
    if (node == 0) {
        return 0;
    }
    const std::uint32_t block = node - kNodeElement;
    S3RE_CALL_FOLDED_RET(Member0)(block, nullptr);
    const std::uint32_t deallocator = DwordAt(static_cast<std::uint32_t>(self + kListDeallocator));
    if (deallocator != 0) {
        return reinterpret_cast<FastFn>(deallocator)(block, level * 4 + 12);
    }
    return S3RE_CALL_AS(kOperatorDelete, msvc6::Crt_OperatorDelete, DeleteFn)(block);
}

using SetMaxFn = void(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t count);
using VoidFn = void(__fastcall*)(std::uintptr_t self, void* edx);

S3RE_HOOK(0x0046d7c0, CNetThread_OnMaxExecuteTo, Member2, Original_CNetThread_OnMaxExecuteTo,
          CNetThread_OnMaxExecuteTo);
S3RE_HOOK(0x0046d6a0, CNetThread_OnNetNewHost, Member2, Original_CNetThread_OnNetNewHost, CNetThread_OnNetNewHost);
S3RE_HOOK(0x0046f640, CNetBounceThread_Destroy, Member0, Original_CNetBounceThread_Destroy, CNetBounceThread_Destroy);
S3RE_HOOK(0x00471850, CNetSession_SetMaxPlayers, SetMaxFn, Original_CNetSession_SetMaxPlayers,
          CNetSession_SetMaxPlayers);
S3RE_HOOK(0x004700e0, CNetSession_ReadConnectionSettings, Member0, Original_CNetSession_ReadConnectionSettings,
          CNetSession_ReadConnectionSettings);
S3RE_HOOK(0x00471510, CNetSession_CloseJoining, VoidFn, Original_CNetSession_CloseJoining, CNetSession_CloseJoining);
S3RE_HOOK(0x00470aa0, CNetSession_SetPlayerData, Member1, Original_CNetSession_SetPlayerData,
          CNetSession_SetPlayerData);
S3RE_HOOK(0x00470d50, CNetSession_CreateRemotePlayer, Member2, Original_CNetSession_CreateRemotePlayer,
          CNetSession_CreateRemotePlayer);
S3RE_HOOK(0x00471df0, CNetSession_CombinedSyncFlags, Member0, Original_CNetSession_CombinedSyncFlags,
          CNetSession_CombinedSyncFlags);
S3RE_HOOK(0x004a8f10, SkipListUInt_DestroyNode, Member2, Original_SkipListUInt_DestroyNode, SkipListUInt_DestroyNode);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the object at kThis in a random buffer,
// callees recording stubs. Buffers on the stack (session descriptions,
// messages) are recorded by their defined bytes only: the stubs that read
// them hash them, the ones that fill them write deterministic bytes.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uint32_t kDebugLog = 0x00428720;
constexpr std::size_t kOther = 0x2c00;    // records, names, the connection settings' parts
constexpr std::size_t kFlags = 0x2f00;    // per-case choices read by the effects
constexpr std::size_t kNodes = 0x3000;    // skip list nodes (0x20 bytes each)
constexpr std::size_t kSendVtable = 0x3b00;  // the local player's vtable (slot 4: a recording stub)

std::uint8_t* Buffer() {
    return reinterpret_cast<std::uint8_t*>(kit::Current().base);
}
std::uint32_t BufferAddress(std::size_t offset) {
    return static_cast<std::uint32_t>(kit::Current().base + offset);
}
std::uint32_t Flags() {
    return *reinterpret_cast<const std::uint32_t*>(Buffer() + kFlags);
}
std::uint32_t HashBytes(std::uint32_t address, std::uint32_t count) {
    std::uint32_t hash = 0x811c9dc5u;
    for (std::uint32_t i = 0; i < count; ++i) {
        hash = (hash ^ reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(address))[i]) * 16777619u;
    }
    return hash;
}

// Stubs that record without pointees (their buffers are on the stack).
template <std::uint32_t Id, std::uint32_t HashedBytes>
std::uint32_t __fastcall HashStub1(std::uint32_t self, void*, std::uint32_t buffer) {
    const std::uint32_t args[1] = {HashBytes(buffer, HashedBytes)};
    return kit::Record(Id, self, args, 1, false);
}
template <std::uint32_t Id, std::uint32_t HashedBytes>
std::uint32_t __fastcall HashStub2(std::uint32_t self, void*, std::uint32_t buffer, std::uint32_t b) {
    const std::uint32_t args[2] = {HashBytes(buffer, HashedBytes), b};
    return kit::Record(Id, self, args, 2, false);
}
// GetSessionDesc: fills the description (flags, max players from the case).
std::uint32_t __fastcall GetSessionDescStub(std::uint32_t self, void*, std::uint32_t buffer, std::uint32_t size) {
    auto* const desc = reinterpret_cast<SessionDesc*>(static_cast<std::uintptr_t>(buffer));
    std::memset(desc, 0x5a, sizeof(SessionDesc));
    desc->flags = Flags() * 2654435761u;
    desc->max_players = (Flags() >> 4) & 3;  // compared with counts 0..3
    const std::uint32_t args[1] = {DwordAt(size)};
    return kit::Record(kGetSessionDesc, self, args, 1, false);
}
// SetSessionDesc: records the description's defined bytes.
std::uint32_t __fastcall SetSessionDescStub(std::uint32_t self, void*, std::uint32_t buffer, std::uint32_t flags) {
    const std::uint32_t args[2] = {HashBytes(buffer, sizeof(SessionDesc)), flags};
    return kit::Record(kSetSessionDesc, self, args, 2, false);
}
// GetConnectionSettings: points the settings at a session description and
// a player name in the test buffer.
std::uint32_t __fastcall GetConnectionStub(std::uint32_t self, void*, std::uint32_t id, std::uint32_t buffer,
                                           std::uint32_t size) {
    auto* const settings = reinterpret_cast<ConnectionSettings*>(static_cast<std::uintptr_t>(buffer));
    settings->size = 0x11;
    settings->flags = 0x22;
    settings->session_desc = BufferAddress(kOther);
    settings->player_name = BufferAddress(kOther + 0x80);
    const std::uint32_t args[2] = {id, DwordAt(size)};
    return kit::Record(kGetConnectionSettings, self, args, 2, false);
}
std::uint32_t __fastcall SetConnectionStub(std::uint32_t self, void*, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t buffer) {
    const std::uint32_t args[3] = {a, b, HashBytes(buffer, sizeof(ConnectionSettings))};
    return kit::Record(kSetConnectionSettings, self, args, 3, false);
}
// OnMaxExecuteTo as OnNetNewHost's callee: the message's 12 bytes.
std::uint32_t __fastcall MaxExecuteToStub(std::uint32_t self, void*, std::uint32_t message, std::uint32_t player) {
    const std::uint32_t args[4] = {DwordAt(message), DwordAt(message + 4), DwordAt(message + 8), player};
    return kit::Record(kOnMaxExecuteTo, self, args, 4, false);
}
// The CRC over the message's 3 dwords.
std::uint32_t __fastcall CrcStub(std::uint32_t self, void*, std::uint32_t data, std::uint32_t dwords) {
    const std::uint32_t args[2] = {HashBytes(data, 4 * dwords), dwords};
    return kit::Record(kCrc32, self, args, 2, false);
}
// The local player's send (slot 4): the packet's 16 bytes.
std::uint32_t __fastcall SendStub(std::uint32_t self, void*, std::uint32_t to, std::uint32_t flags,
                                  std::uint32_t data, std::uint32_t size) {
    const std::uint32_t args[4] = {to, flags, HashBytes(data, size), size};
    return kit::Record(0xf1000010u, self, args, 4, false);
}

class CustomStubs {
public:
    CustomStubs& Patch(std::uint32_t address, const void* stub) {
        test::PatchJump(address, stub);
        patched_[count_++] = address;
        return *this;
    }
    ~CustomStubs() {
        while (count_ > 0) {
            test::UnpatchJump(patched_[--count_]);
        }
    }

private:
    std::uint32_t patched_[8] = {};
    int count_ = 0;
};

std::uint32_t Effects(const kit::Call& call, const std::uint32_t*) {
    switch (call.callee) {
    case kSessionHostRecord:
        return BufferAddress(kOther + 0x40);
    case kSettingsPlayerIndex:
        return (Flags() & 1) != 0 ? 0xFFFFFFFFu : (call.args[0] & 0xff);
    case kSettingsAcceptsPlayerData:
        return (Flags() & 2) != 0 ? 0xabcd0000u : 0xabcd0001u;  // only AL counts
    case msvc6::kOperatorNew:
        return (Flags() & 4) != 0 ? 0 : BufferAddress(kOther + 0x100);
    case kRemotePlayerConstruct:
        return (Flags() & 8) != 0 ? 0 : call.self;
    default:
        return call.callee ^ call.self;
    }
}

void RandomFlags(test::Rng& r, std::uint8_t* b) {
    kit::Put(b, kFlags, r.Next32());
}

void MaxExecuteSetup(test::Rng& r, std::uint8_t* b) {
    b[kThis + 0x88] = r.Chance(1, 2) ? 0 : 1;  // raw-ok: test setup (debug_log)
}

void NewHostSetup(test::Rng& r, std::uint8_t* b) {
    RandomFlags(r, b);
    b[kThis + 0xa4] = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(r.Range(1, 255));  // raw-ok: status_zero
    kit::Put(b, kThis + 0x9c, r.Below(kNetPlayers));
    kit::Link(b, kThis + 0x98, kSendVtable - 0x100);  // the local player object
    kit::Link(b, kSendVtable - 0x100, kSendVtable);
    kit::Put(b, kSendVtable + 4 * kSendSlot, Address(reinterpret_cast<const void*>(&SendStub)));
}

void BounceSetup(test::Rng& r, std::uint8_t* b) {
    // The owned object at part + 0x50 (the object + 0x54).
    if (r.Chance(1, 4)) {
        kit::Put(b, kThis + 0x54, 0);
    } else {
        kit::FakeObject(b, kOther);
        kit::Link(b, kThis + 0x54, kOther);
    }
}

void SessionSetup(test::Rng& r, std::uint8_t* b) {
    RandomFlags(r, b);
    kit::Put(b, kThis + 0x24, r.Below(4));
}

void PlayerDataSetup(test::Rng& r, std::uint8_t* b) {
    RandomFlags(r, b);
    b[kThis + 0x100] = r.Chance(1, 4) ? static_cast<std::uint8_t>(r.Range(1, 255)) : 0;  // raw-ok: closed
    kit::Link(b, kThis + 0xf8, kOther);
    kit::Put(b, kOther + 0x48, r.Chance(1, 4) ? *reinterpret_cast<const std::uint32_t*>(b + kOther + 8) : r.Next32());
}

void SyncSetup(test::Rng& r, std::uint8_t* b) {
    // The header (in kOther) and a chain of 0..5 nodes.
    kit::Link(b, kThis + 0x928 + kSkipListHeader, kOther);
    std::size_t link = kOther;
    const std::uint32_t count = r.Below(6);
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::size_t node = kNodes + 0x20 * i + 0x10;
        kit::Link(b, link, node);
        link = node;
    }
    kit::Put(b, link, 0);
}

void DestroyNodeSetup(test::Rng& r, std::uint8_t* b) {
    // The deallocator: none, or a recording fastcall stub at 0x4715b0.
    kit::Put(b, kThis + kListDeallocator, r.Chance(1, 2) ? 0 : 0x004715b0u);
}

struct Functions {
    Member2 maxExecute = &CNetThread_OnMaxExecuteTo;
    Member2 newHost = &CNetThread_OnNetNewHost;
    Member0 bounce = &CNetBounceThread_Destroy;
    SetMaxFn setMax = &CNetSession_SetMaxPlayers;
    Member0 connection = &CNetSession_ReadConnectionSettings;
    VoidFn close = &CNetSession_CloseJoining;
    Member1 playerData = &CNetSession_SetPlayerData;
    Member2 remote = &CNetSession_CreateRemotePlayer;
    Member0 sync = &CNetSession_CombinedSyncFlags;
    Member2 destroyNode = &SkipListUInt_DestroyNode;
};

template <typename Fn, typename Call>
void Pair(test::Context& ctx, const char* name, int cases, void (*setup)(test::Rng&, std::uint8_t*), Fn original,
          Fn ours, Call call, std::uint32_t eaxMask = 0xffffffffu) {
    kit::Compare(
        ctx, name, cases, setup, [&](std::uintptr_t base, test::Rng& r) { return call(original, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, eaxMask, Effects);
}

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    const auto m0 = [](Member0 fn, std::uintptr_t base, test::Rng&) { return fn(base + kThis, nullptr); };
    const auto v0 = [](VoidFn fn, std::uintptr_t base, test::Rng&) {
        fn(base + kThis, nullptr);
        return 0u;
    };
    {
        kit::Stubs stubs;
        stubs.This<kNet46f250, 0>().Cdecl<kDebugLog, 3>();
        Pair(ctx, "CNetThread::OnMaxExecuteTo", cases, MaxExecuteSetup, Original_CNetThread_OnMaxExecuteTo,
             f.maxExecute, [](Member2 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, static_cast<std::uint32_t>(base + kOther), r.Below(kNetPlayers));
             });
    }
    {
        kit::Stubs stubs;
        stubs.This<kSessionHostRecord, 1>().This<kSettingsPlayerIndex, 1>().Cdecl<kDebugLog, 3>();
        CustomStubs custom;
        custom.Patch(kOnMaxExecuteTo, reinterpret_cast<const void*>(&MaxExecuteToStub))
            .Patch(kCrc32, reinterpret_cast<const void*>(&CrcStub));
        Pair(ctx, "CNetThread::OnNetNewHost", cases, NewHostSetup, Original_CNetThread_OnNetNewHost, f.newHost,
             [](Member2 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, r.Next32(), r.Next32());
             });
    }
    {
        kit::Stubs stubs;
        stubs.This<kNetThreadBaseDestroy, 0>();
        Pair(ctx, "CNetBounceThread::~CNetBounceThread", cases, BounceSetup, Original_CNetBounceThread_Destroy,
             f.bounce, [](Member0 fn, std::uintptr_t base, test::Rng&) { return fn(base + kThis + 4, nullptr); });
    }
    {
        CustomStubs custom;
        custom.Patch(kGetSessionDesc, reinterpret_cast<const void*>(&GetSessionDescStub))
            .Patch(kSetSessionDesc, reinterpret_cast<const void*>(&SetSessionDescStub));
        Pair(ctx, "CNetSession::SetMaxPlayers", cases, SessionSetup, Original_CNetSession_SetMaxPlayers, f.setMax,
             [](SetMaxFn fn, std::uintptr_t base, test::Rng& r) {
                 fn(base + kThis, nullptr, r.Below(4));
                 return 0u;
             });
        kit::Stubs stubs;
        stubs.This<kNet4718b0, 1>().This<kErrorHook, 0>().Cdecl<kDebugLog, 2>();
        Pair(ctx, "CNetSession::CloseJoining", cases, SessionSetup, Original_CNetSession_CloseJoining, f.close, v0);
    }
    {
        CustomStubs custom;
        custom.Patch(kGetConnectionSettings, reinterpret_cast<const void*>(&GetConnectionStub))
            .Patch(kSetConnectionSettings, reinterpret_cast<const void*>(&SetConnectionStub));
        kit::Stubs stubs;
        stubs.This<kStringAssignText, 1>();
        Pair(ctx, "CNetSession::ReadConnectionSettings", cases, RandomFlags,
             Original_CNetSession_ReadConnectionSettings, f.connection, m0);
    }
    {
        kit::Stubs stubs;
        stubs.This<kSettingsAcceptsPlayerData, 0>()
            .This<kSettingsPlayerIndex, 1>()
            .This<kSettingsSetPlayerData, 1>()
            .Cdecl<kDebugLog, 2>();
        // EAX: what the path leaves (see the file header).
        Pair(ctx, "CNetSession::SetPlayerData", cases, PlayerDataSetup, Original_CNetSession_SetPlayerData,
             f.playerData, [](Member1 fn, std::uintptr_t base, test::Rng&) {
                 return fn(base + kThis, nullptr, static_cast<std::uint32_t>(base + kOther + 0x40));
             },
             0);
    }
    {
        kit::Stubs stubs;
        stubs.Cdecl<kDebugLog, 2>()
            .Cdecl<msvc6::kOperatorNew, 1>()
            .This<kRemotePlayerConstruct, 2>()
            .Fast<kThrowOutOfMemory, 1>()
            .This<kPlayerAttach, 1>();
        Pair(ctx, "CNetSession::CreateRemotePlayer", cases, RandomFlags, Original_CNetSession_CreateRemotePlayer,
             f.remote, [](Member2 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, r.Next32(), r.Next32()) - static_cast<std::uint32_t>(base);
             });
    }
    {
        kit::Stubs stubs;
        stubs.Cdecl<kDebugLog, 3>();
        Pair(ctx, "CNetSession::CombinedSyncFlags", cases, SyncSetup, Original_CNetSession_CombinedSyncFlags, f.sync,
             m0);
    }
    {
        kit::Stubs stubs;
        stubs.This<kFoldedDestructor, 0>().Fast<0x004715b0, 0>().Cdecl<kOperatorDelete, 1>();
        Pair(ctx, "WCSkipListBase<unsigned int>::base_destroy_node", cases, DestroyNodeSetup,
             Original_SkipListUInt_DestroyNode, f.destroyNode, [](Member2 fn, std::uintptr_t base, test::Rng& r) {
                 const std::uint32_t node = r.Chance(1, 5) ? 0 : static_cast<std::uint32_t>(base + kNodes + 8);
                 return fn(base + kThis, nullptr, node, r.Below(12));
             });
    }
}

// Wrong: the player's step taken from the message's +4.
std::uint32_t __fastcall WrongMaxExecute(std::uintptr_t self, void* edx, std::uint32_t message,
                                         std::uint32_t player) {
    const std::uint32_t result = CNetThread_OnMaxExecuteTo(self, edx, message, player);
    AsThread(self)->player_steps[player] = DwordAt(message + 4);
    return result;
}
// Wrong: the minimum player count ignored.
void __fastcall WrongSetMax(std::uintptr_t self, void* edx, std::uint32_t count) {
    const std::uint32_t floor = AsSession(self)->min_max_players;
    AsSession(self)->min_max_players = 0;
    CNetSession_SetMaxPlayers(self, edx, count);
    AsSession(self)->min_max_players = floor;
}
// Wrong: the last entry's flags left out.
std::uint32_t __fastcall WrongSync(std::uintptr_t self, void* edx) {
    std::uint32_t flags = 0;
    std::uint32_t node = DwordAt(DwordAt(Address(AsSession(self)->sync_list) + kSkipListHeader));
    for (; node != 0 && DwordAt(node) != 0; node = DwordAt(node)) {
        GameDebugLog(texts::kNetSyncEntry, DwordAt(node - kSyncKey), DwordAt(node - kSyncFlags));
        flags |= DwordAt(node - kSyncFlags);
    }
    if (node != 0) {
        GameDebugLog(texts::kNetSyncEntry, DwordAt(node - kSyncKey), DwordAt(node - kSyncFlags));
    }
    (void)edx;
    return flags;
}
// Wrong: the host's record kept when the local player is the host.
std::uint32_t __fastcall WrongNewHost(std::uintptr_t self, void* edx, std::uint32_t message, std::uint32_t player) {
    const std::uint32_t before = AsThread(self)->unk0a0;
    const std::uint32_t result = CNetThread_OnNetNewHost(self, edx, message, player);
    if (AsThread(self)->status_zero != 0) {
        AsThread(self)->unk0a0 = before;
    }
    return result;
}

}  // namespace

S3RE_TEST(NetSessionSmall_MatchOriginal) {
    CompareAll(ctx, Functions{}, 300);
}

S3RE_TEST(NetSessionSmall_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 4; ++k) {
        Functions wrong;
        switch (k) {
        case 0: wrong.maxExecute = &WrongMaxExecute; break;
        case 1: wrong.setMax = &WrongSetMax; break;
        case 2: wrong.sync = &WrongSync; break;
        default: wrong.newHost = &WrongNewHost; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 200);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
