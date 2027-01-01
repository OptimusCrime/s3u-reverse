#pragma once

// DirectX::CLocalPlayer and the game's CGameLocalPlayer: the player this computer creates in a session, with an event
// that is signalled when a message for it arrives; and the records of the others' players (directx_play_players.cpp,
// directx_netsession_game.cpp).

#include "game/framework/framework_layout.h"
#include "host/network_session.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace s3re::game::framework {

// DirectX::CLocalPlayer: a player and the object a thread waits
// for until a message came (its handle is the message event's).
struct CLocalPlayer : CPlayer, CWin32Waitable {
    CLocalPlayer();                                                  // 0x5c1140
    ~CLocalPlayer() noexcept(false) override;                        // 0x5c1220
    void Clear() override;                                           // slot 1: 0x5c1350
    virtual std::optional<host::Message> Receive(std::size_t room);  // slot 3: 0x5c1380
    // To one player, or to all of them (null).
    virtual void Send(const CPlayer* to, std::span<const std::uint8_t> data);  // slot 4: 0x5c13f0
    virtual std::uint32_t GetMessageCount();                                   // slot 5: 0x5c1450
    virtual void Create(const std::string& shortName, const std::string& longName,
                        std::span<const std::uint8_t> data);  // slot 6: 0x5c12d0
    // the CWin32Waitable part's slot 0: 0x5c1480
    std::uint32_t Wait(std::uint32_t timeout, std::uint32_t throwOnTimeout) override;
    // The handle part's slot 1 (0x5c15c0, CGameLocalPlayer's 0x5be170: jumps
    // to the class's Clear; probably one function in the original's source).
    std::uint32_t Close() override {
        Clear();
        return 0;
    }
    bool HasMessages() { return GetMessageCount() != 0; }  // 0x5c1440

    CEvent* messageEvent;

    // The part the threads wait on (null without a player).
    static CWin32Waitable* WaitableOf(CLocalPlayer* player) { return player; }
};

// DirectX::CRemotePlayer: another computer's player.
struct CRemotePlayer : CPlayer {
    explicit CRemotePlayer(const host::Player& player) : CPlayer(player.id, player.short_name, player.long_name) {}
    virtual void DestroyPlayer();  // slot 3: 0x5c1560
};

// DirectX::CGameRemotePlayer: the game's; its members log
// and report the network's errors instead of throwing them.
struct CGameRemotePlayer : CRemotePlayer {
    explicit CGameRemotePlayer(const host::Player& player) : CRemotePlayer(player) {}  // 0x5bd960
    std::vector<std::uint8_t> GetPlayerData() override;                                // slot 2: 0x5bdb10
    void DestroyPlayer() override;                                                     // slot 3: 0x5bda80
};

// DirectX::CGameLocalPlayer.
struct CGameLocalPlayer : CLocalPlayer {
    CGameLocalPlayer() = default;                                               // 0x5bd270
    ~CGameLocalPlayer() noexcept(false) override;                               // 0x5bd2c0
    void Clear() override;                                                      // slot 1: 0x5bd330
    std::vector<std::uint8_t> GetPlayerData() override;                         // slot 2: 0x5bd7f0
    void Send(const CPlayer* to, std::span<const std::uint8_t> data) override;  // slot 4: 0x5bd5b0
    std::uint32_t GetMessageCount() override;                                   // slot 5: 0x5bd890
    void Create(const std::string& shortName, const std::string& longName,
                std::span<const std::uint8_t> data) override;  // slot 6: 0x5bd680
    // The sender of the next message, which is written to `room`; null when there was none or it was for the session
    // (which has handled it).
    CPlayer* ReceiveFrom(std::span<std::uint8_t> room, std::uint32_t* size);  // slot 7: 0x5bd490

    bool sessionLost = false;  // GetMessageCount failed: Clear doesn't ask the session to destroy the player
};

}  // namespace s3re::game::framework
