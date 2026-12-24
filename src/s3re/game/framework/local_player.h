#pragma once

// DirectX::CLocalPlayer and the game's CGameLocalPlayer (0x48 bytes, one
// dword more): the player this computer creates in a DirectPlay session,
// with an event DirectPlay signals when a message for it arrives
// (directx_play_players.cpp, directx_netsession_game.cpp).

#include "game/framework/framework_layout.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

#pragma pack(push, 1)
// DirectX::CLocalPlayer: a player and, at +0x2c, the object a thread waits
// for until a message came (its handle is the message event's).
struct CLocalPlayer : CPlayer, CWin32Waitable {
    S3RE_GAME_HEAP_OPERATORS
    CLocalPlayer();                            // 0x5c1140
    ~CLocalPlayer() noexcept(false) override;  // 0x5c1220; slot 0: 0x5c1200 (the handle part's: 0x5c15b0)
    std::uint32_t Clear() override;            // slot 1: 0x5c1350
    virtual std::uint32_t Receive(void* data, std::uint32_t* size, std::uint32_t* from);  // slot 3: 0x5c1380
    // To one player, or to all of them (null).
    virtual std::uint32_t Send(const CPlayer* to, std::uint32_t flags, const void* data, std::uint32_t size);  // slot 4: 0x5c13f0
    virtual std::uint32_t GetMessageCount();   // slot 5: 0x5c1450
    virtual void Create(const DirectPlayName* name, const void* data, std::uint32_t size, std::uint32_t flags);  // slot 6: 0x5c12d0
    std::uint32_t Wait(std::uint32_t timeout, std::uint32_t throwOnTimeout) override;  // the CWin32Waitable part's slot 0: 0x5c1480
    // The handle part's slot 1 (0x5c15c0, CGameLocalPlayer's 0x5be170: jumps
    // to the class's Clear; probably one function in the original's source).
    std::uint32_t Close() override { return Clear(); }

    CEvent* messageEvent;  // +0x40 (lpMessageEvent)

    // The part the threads wait on (null without a player).
    static CWin32Waitable* WaitableOf(CLocalPlayer* player) { return player; }
};

// DirectX::CRemotePlayer (vtable 0x65ce90): another computer's player. Its
// destructor is CPlayer's (a jump, 0x5bd9e0).
struct CRemotePlayer : CPlayer {
    CRemotePlayer(std::uint32_t playerId, const DirectPlayName* name);  // 0x5c14d0
    ~CRemotePlayer() noexcept(false) override = default;                // slot 0: 0x5c14b0
    virtual std::uint32_t DestroyPlayer();                              // slot 3: 0x5c1560
};
static_assert(sizeof(CRemotePlayer) == sizeof(CPlayer));

// DirectX::CGameRemotePlayer (vtable 0x65cd58): the game's; its members log
// and report DirectPlay's errors instead of throwing them.
struct CGameRemotePlayer : CRemotePlayer {
    CGameRemotePlayer(std::uint32_t playerId, const DirectPlayName* name);  // 0x5bd960
    ~CGameRemotePlayer() noexcept(false) override;                          // slot 0: 0x5bd940; 0x5bd980
    std::uint32_t Clear() override;                                         // slot 1: 0x5bd9f0
    std::uint32_t GetPlayerData(void* data, std::uint32_t* size, std::uint32_t flags) override;  // slot 2: 0x5bdb10
    std::uint32_t DestroyPlayer() override;                                 // slot 3: 0x5bda80
};
static_assert(sizeof(CGameRemotePlayer) == sizeof(CPlayer));

// DirectX::CGameLocalPlayer (0x48 bytes).
struct CGameLocalPlayer : CLocalPlayer {
    CGameLocalPlayer();                            // 0x5bd270
    ~CGameLocalPlayer() noexcept(false) override;  // 0x5bd2c0; slot 0: 0x5bd2a0 (the handle part's: 0x5be160)
    std::uint32_t Clear() override;                // slot 1: 0x5bd330
    std::uint32_t GetPlayerData(void* data, std::uint32_t* size, std::uint32_t flags) override;  // slot 2: 0x5bd7f0
    std::uint32_t Send(const CPlayer* to, std::uint32_t flags, const void* data, std::uint32_t size) override;  // slot 4: 0x5bd5b0
    std::uint32_t GetMessageCount() override;      // slot 5: 0x5bd890
    void Create(const DirectPlayName* name, const void* data, std::uint32_t size, std::uint32_t flags) override;  // slot 6: 0x5bd680
    // True (AL) for a player's message; *from is its sender.
    virtual std::uint8_t ReceiveFrom(void* data, std::uint32_t* size, CPlayer** from);  // slot 7: 0x5bd490

    std::uint8_t sessionLost;  // +0x44 GetMessageCount failed: Clear doesn't ask DirectPlay to destroy the player
    std::uint8_t pad45[3];
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(CGameLocalPlayer) == 0x48);
static_assert(sizeof(void*) != 4 || offsetof(CLocalPlayer, handle) == 0x34);  // (the CWin32Waitable part is at +0x2c)
static_assert(sizeof(void*) != 4 || offsetof(CLocalPlayer, messageEvent) == 0x40);

}  // namespace s3re::game::framework
