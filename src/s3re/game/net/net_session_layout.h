#pragma once

// CNetSession, the game's DirectPlay session (a DirectX::CGameNetSession).
// Merged from what its functions in net_session_*.cpp showed.

#include "game/class_types.h"
#include "game/framework/netsession_layout.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {
struct CPlayer;
}

namespace s3re::game::net {

inline constexpr std::size_t kSessionNameBytes = 0x400;

#pragma pack(push, 1)
// WCValSkipListDict<unsigned long, CNetSession::CSyncInfo>
struct SyncInfoDictionary {
    std::uint32_t vtable;
    std::uint8_t unk004[0x74 - 0x04];  // (+0x70 its header)
    std::uint32_t unk074;  // +0x74 when set, the destructor calls the error hook first
    std::uint32_t key;     // +0x78 the key the lookups take
    std::uint32_t unk07c;
    std::uint32_t unk080;
};
struct NetSession {
    framework::CGameNetSession game;  // +0x00 the base class
    std::uint8_t unk0f5[0xf8 - sizeof(framework::CGameNetSession)];
    s3re::game::framework::CPlayer* local_player;   // +0xf8 the local player's record (a DirectX::CLocalPlayer; +8 its id, slot 4: send)
    std::uint32_t remote_player;  // +0xfc a DirectX::CGameRemotePlayer: the host, 0 when we are the host
    std::uint8_t closed;          // +0x100 joining closed (the game starts); SetPlayerData then ignores players
    std::uint8_t became_host;     // +0x101 set by BecomeHost (once)
    std::uint8_t killed;          // +0x102 KillPlayer received
    std::uint8_t killed_reason0;  // +0x103
    std::uint8_t killed_reason2;  // +0x104
    std::uint8_t complete;        // +0x105 the final player list arrived
    std::uint8_t setup_refused;   // +0x106
    std::uint8_t save_refused;    // +0x107
    msvc6::String long_name;      // +0x108
    msvc6::String short_name;     // +0x118
    char short_text[kSessionNameBytes];  // +0x128
    char long_text[kSessionNameBytes];   // +0x528
    SyncInfoDictionary sync_list;  // +0x928

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t BecomeHost(std::uint32_t arg2);
    void CloseJoining();
    std::uint32_t CloseSession();
    std::uint32_t CombinedSyncFlags();
    std::uint32_t Construct();
    std::uint32_t CreateLocalPlayer(const void* name, std::uint32_t clan, std::uint32_t text);
    std::uint32_t CreateRemotePlayer(std::uint32_t id, std::uint32_t data);
    std::uint32_t Destroy();
    s3re::watcom::VectorBase* GetUsableConnections(s3re::watcom::VectorBase* result);
    std::uint32_t KillPlayer(std::uint32_t target, std::uint32_t reason);
    std::uint32_t OnCreatePlayer(std::uint32_t player);
    std::uint32_t OnDeletePlayer(std::uintptr_t player);
    std::uint32_t OpenGame(std::uint32_t session, const s3re::msvc6::String* name, const s3re::msvc6::String* password, std::uint32_t isPrivate);
    std::uint32_t ReadConnectionSettings();
    std::uint32_t ReceiveSetupMessage();
    std::uint32_t RememberRemotePlayer(std::uint32_t player);
    std::uint32_t RemotePlayer();
    std::uint32_t ScalarDeletingDestructor(std::uint32_t flags);
    std::uint32_t SendAliveToPlayers();
    std::uint32_t SendKillPlayer(std::uint32_t to, std::uint32_t target, std::uint32_t reason);
    std::uint32_t SendPlayerSetups(std::uint32_t closed);
    std::uint32_t SendTypedKeys(const s3re::watcom::VectorBase* keys);
    void SetMaxPlayers(std::uint32_t count);
    std::uint32_t SetPlayerData(std::uint32_t player);
    std::uint32_t SyncPlayerList(std::uint32_t records);
    std::uint32_t vf11(std::uint32_t arg2);
    // </generated methods>
};
#pragma pack(pop)
static_assert(offsetof(NetSession, local_player) == 0xf8);
static_assert(offsetof(NetSession, closed) == 0x100);
static_assert(offsetof(NetSession, save_refused) == 0x107);
static_assert(offsetof(NetSession, long_name) == 0x108);
static_assert(offsetof(NetSession, short_name) == 0x118);
static_assert(offsetof(NetSession, sync_list) == 0x928);
static_assert(offsetof(NetSession, sync_list.key) == 0x9a0);

}  // namespace s3re::game::net

#include "game/net/net_session_methods.h"
