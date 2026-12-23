#pragma once

// CNetSession, the game's DirectPlay session (a DirectX::CGameNetSession).
// Merged from what its functions in net_session_*.cpp showed.

#include "game/class_types.h"
#include "game/framework/netsession_layout.h"
#include "msvc6/string.h"
#include "watcom/skip_list.h"
#include "watcom/value_skip_list.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::ui {
struct CListView;
}

namespace s3re::game::framework {
struct CLocalPlayer;
struct CPlayer;
}

namespace s3re::game::net {

inline constexpr std::size_t kSessionNameBytes = 0x400;

#pragma pack(push, 1)
// CNetSession::CSyncInfo
struct SyncInfo {
    std::uint32_t flags;
    std::uint32_t unk04;
};
using SyncInfoDictionary = watcom::WCValSkipListDict<unsigned long, SyncInfo>;
static_assert(sizeof(SyncInfoDictionary) == 0x84);
using SyncInfoIterator = watcom::WCValSkipListDictIter<unsigned long, SyncInfo>;
// A node; the links lead from `next` to `next`.
struct SyncInfoNode {
    std::uint32_t key;
    SyncInfo info;
    watcom::SkipLinks links;  // to the next node's links (null: the last)

    static const SyncInfoNode* FromLink(const watcom::SkipLinks* link) {
        return link == nullptr ? nullptr
                               : reinterpret_cast<const SyncInfoNode*>(reinterpret_cast<const std::uint8_t*>(link) -
                                                                       offsetof(SyncInfoNode, links));
    }
    const SyncInfoNode* Next() const { return FromLink(links.next[0]); }
};
struct NetSession : framework::CGameNetSession {
    NetSession();                                 // 0x46f9c0
    ~NetSession() noexcept(false) override;       // slot 0: 0x46fab0; 0x46fad0
    framework::CPlayer* CreateRemotePlayer(std::uint32_t id, const framework::DirectPlayName* name) override;  // slot 2: 0x470d50
    std::uint32_t OnCreatePlayer(const framework::CreatePlayerMessage* message) override;  // slot 3: 0x470490
    void OnDestroyPlayer(const std::uint32_t* message) override;  // slot 4: 0x470980 (CNetSession_OnDeletePlayer)
    void OnSessionLost(const std::uint32_t* message) override;    // slot 7: 0x470b40 (CNetSession_BecomeHost)
    void OnSetPlayerData(const std::uint32_t* message) override;  // slot 9: 0x470aa0 (CNetSession_SetPlayerData)
    void OnHost(const std::uint32_t* message) override;           // slot 11: 0x470b10 (CNetSession_vf11)

    std::uint8_t unk0f5[3];
    s3re::game::framework::CLocalPlayer* local_player;  // +0xf8
    framework::CPlayer* remote_player;  // +0xfc a DirectX::CGameRemotePlayer: the host, 0 when we are the host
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
    // +0x928; bytes, since the original destroys it before the two names
    // (~NetSession).
    msvc6::ObjectBytes<SyncInfoDictionary> sync_list;

    // The player with this id, null when there is none (0x471590; a static
    // member: the session is passed but not used).
    framework::CPlayer* PlayerOfId(std::uint32_t id);
    // local_player (0x424580, folded with CListView::GetLineCount).
    framework::CLocalPlayer* LocalPlayer();

    // <generated methods: python tools/class_methods.py gen>
    void CloseJoining();
    void CloseSession();
    std::uint32_t CombinedSyncFlags();
    s3re::game::net::NetSession* Construct();
    s3re::game::framework::CLocalPlayer* CreateLocalPlayer(const s3re::msvc6::String* name, std::uint32_t clan, s3re::msvc6::String* text);
    void Destroy();
    s3re::watcom::VectorBase* GetUsableConnections(s3re::watcom::VectorBase* result);
    void KillPlayer(std::uint32_t target, std::uint32_t reason);
    std::uint32_t OpenGame(s3re::game::framework::CRunningSession* session, const s3re::msvc6::String* name, const s3re::msvc6::String* password, std::uint32_t isPrivate);
    std::uint32_t ReadConnectionSettings();
    std::uint32_t ReceiveSetupMessage();
    void RememberRemotePlayer(s3re::game::framework::CPlayer* player);
    s3re::game::framework::CPlayer* RemotePlayer();
    s3re::game::net::NetSession* ScalarDeletingDestructor(std::uint32_t flags);
    void SendAliveToPlayers();
    void SendKillPlayer(s3re::game::framework::CPlayer* to, std::uint32_t target, std::uint32_t reason);
    void SendPlayerSetups(std::uint32_t closed);
    void SendTypedKeys(const s3re::watcom::VectorBase* keys);
    void SetMaxPlayers(std::uint32_t count);
    void SyncPlayerList(const std::uint8_t* records);
    // </generated methods>
};
#pragma pack(pop)
static_assert(offsetof(NetSession, local_player) == 0xf8);
static_assert(offsetof(NetSession, closed) == 0x100);
static_assert(offsetof(NetSession, save_refused) == 0x107);
static_assert(offsetof(NetSession, long_name) == 0x108);
static_assert(offsetof(NetSession, short_name) == 0x118);
static_assert(offsetof(NetSession, sync_list) == 0x928);
static_assert(offsetof(NetSession, sync_list) + offsetof(SyncInfoDictionary, last) == 0x9a0);

}  // namespace s3re::game::net

#include "game/net/net_session_methods.h"

namespace s3re::game {

// Two queries of the game settings (the game calls them with the session in
// ECX, which they don't read): are we the host, is a player in the game.
// Typed aliases (S3RE_FOLDED; net_small.cpp). Only AL is defined.
std::uint32_t __fastcall CNetSession_IsTimeServer(net::NetSession* self, void*);                    // 0x470e00
std::uint32_t __fastcall CNetSession_IsNetPlayer(net::NetSession* self, void*, std::uint32_t id);  // 0x470440

// The player with a network id (NetPlayerOfId 0x471590, which doesn't read
// the session either) and our own player (the getter of +0xf8, folded with
// CListView::GetLineCount 0x424580).
framework::CPlayer* __fastcall CNetSession_PlayerOfId(net::NetSession* self, void*, std::uint32_t id);
framework::CLocalPlayer* __fastcall CNetSession_LocalPlayer(net::NetSession* self, void*);

// The game settings' "we are the host" = 1 (0x5b7160, folded with a flag
// setter of the drawers; the argument is ignored).
void __fastcall GameSettings_SetIsHost(GameSettings* self, void*, std::uint32_t unused);

inline framework::CPlayer* net::NetSession::PlayerOfId(std::uint32_t id) {
    return S3RE_CALL(0x00471590, CNetSession_PlayerOfId)(this, nullptr, id);
}
inline framework::CLocalPlayer* net::NetSession::LocalPlayer() {
    return S3RE_CALL(0x00424580, CNetSession_LocalPlayer)(this, nullptr);
}
}  // namespace s3re::game
