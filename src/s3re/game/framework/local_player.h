#pragma once

// DirectX::CLocalPlayer and the game's CGameLocalPlayer (0x48 bytes, one
// dword more): the player this computer creates in a DirectPlay session,
// with an event DirectPlay signals when a message for it arrives
// (directx_play_players.cpp, directx_netsession_game.cpp).

#include "game/framework/framework_layout.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

// The virtual functions, in vtable order.
struct LocalPlayerVirtuals {
    virtual std::uint32_t DeletingDestructor(std::uint32_t flags) = 0;                                 // +0x00
    virtual std::uint32_t Clear() = 0;                                                                 // +0x04
    virtual std::uint32_t GetPlayerData(void* data, std::uint32_t* size, std::uint32_t flags) = 0;     // +0x08
    virtual std::uint32_t ReceiveFromId(void* data, std::uint32_t* size, std::uint32_t* from) = 0;     // +0x0c
    virtual std::uint32_t Send(CPlayer* to, std::uint32_t flags, const void* data, std::uint32_t size) = 0;  // +0x10
    virtual std::uint32_t GetMessageCount() = 0;                                                       // +0x14
    virtual std::uint32_t Create(const DirectPlayName* name, const void* data, std::uint32_t size, std::uint32_t flags) = 0;  // +0x18
    // CGameLocalPlayer only: true (AL) for a player's message; *from is its sender.
    virtual std::uint32_t Receive(void* data, std::uint32_t* size, CPlayer** from) = 0;                // +0x1c
};

#pragma pack(push, 1)
struct CLocalPlayer : CPlayer {
    CWaitable waitable;  // +0x2c signalled when a message came
    CEvent* messageEvent;  // +0x40 (lpMessageEvent)

    LocalPlayerVirtuals& Virtual() { return *reinterpret_cast<LocalPlayerVirtuals*>(this); }
    // To one player, or to all of them (null).
    std::uint32_t Send(CPlayer* to, std::uint32_t flags, const void* data, std::uint32_t size) {
        return Virtual().Send(to, flags, data, size);
    }
    // The part the threads wait on (null without a player).
    static CWaitable* WaitableOf(CLocalPlayer* player) { return player != nullptr ? &player->waitable : nullptr; }
};
#pragma pack(pop)
static_assert(offsetof(CLocalPlayer, waitable) == 0x2c);
static_assert(offsetof(CLocalPlayer, messageEvent) == 0x40);

}  // namespace s3re::game::framework
