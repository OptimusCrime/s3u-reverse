#pragma once

// The game's network session.

#include "containers/dictionary.h"
#include "containers/vector.h"
#include "game/class_types.h"
#include "game/framework/netsession_layout.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game::ui {
struct CListView;
}

namespace s3re::game::framework {
struct CLocalPlayer;
struct CPlayer;
}  // namespace s3re::game::framework

namespace s3re::game::net {

// The player data carry a number that was the version of DirectPlay's interface (4); nobody reads it.
inline constexpr std::uint32_t kPlayerDataVersion = 4;

struct SyncInfo {
    std::uint32_t flags;
    std::uint32_t unk04;
};
struct NetSession : framework::CGameNetSession {
    NetSession();                            // 0x46f9c0
    ~NetSession() noexcept(false) override;  // 0x46fab0; 0x46fad0
    framework::CPlayer* CreateRemotePlayer(const host::Player& player) override;
    void OnCreatePlayer(const host::Player& player) override;  // 0x470490
    void OnDestroyPlayer(std::uint32_t id) override;           // 0x470980
    void OnSessionLost() override;                             // 0x470b40
    void OnSetPlayerData(std::uint32_t id) override;           // 0x470aa0
    void OnHost() override;                                    // 0x470b10

    s3re::game::framework::CLocalPlayer* local_player;
    framework::CPlayer* remote_player;  // a DirectX::CGameRemotePlayer: the host, 0 when we are the host
    std::uint8_t closed;                // joining closed (the game starts); SetPlayerData then ignores players
    std::uint8_t became_host;           // set by BecomeHost (once)
    std::uint8_t killed;                // KillPlayer received
    std::uint8_t killed_reason0;
    std::uint8_t killed_reason2;
    std::uint8_t complete;  // the final player list arrived
    std::uint8_t setup_refused;
    std::uint8_t save_refused;
    containers::Dictionary<std::uint32_t, SyncInfo> sync_list;  // by the player's id

    // The player with this id, null when there is none (0x471590).
    framework::CPlayer* PlayerOfId(std::uint32_t id);
    // 0x424580
    framework::CLocalPlayer* LocalPlayer();

    void CloseJoining();
    void CloseSession();
    std::uint32_t CombinedSyncFlags();
    framework::CLocalPlayer* CreateLocalPlayer(const std::string* name, std::uint32_t clan, std::string* text);
    void KillPlayer(std::uint32_t target, std::uint32_t reason);
    void CreateGame(const std::string& name, const std::string& password);
    void JoinGame(const framework::CRunningSession& session, const std::string& password);
    std::uint32_t ReceiveSetupMessage();
    void RememberRemotePlayer(framework::CPlayer* player);
    framework::CPlayer* RemotePlayer();
    void SendAliveToPlayers();
    void SendKillPlayer(framework::CPlayer* to, std::uint32_t target, std::uint32_t reason);
    void SendPlayerSetups(std::uint32_t closed);
    void SendTypedKeys(const containers::Vector<unsigned short>& keys);
    void SetMaxPlayers(std::uint32_t count);
    void SyncPlayerList(const std::uint8_t* records);

    std::uint32_t IsTimeServer();
};

}  // namespace s3re::game::net

namespace s3re::game {

// Is a player in the game?
std::uint32_t CNetSession_IsNetPlayer(net::NetSession* self, std::uint32_t id);  // 0x470440

// The game settings' "we are the host" = 1.
void GameSettings_SetIsHost(GameSettings* self, std::uint32_t unused);

}  // namespace s3re::game
