// Per-player data in the world object.
//
// Player records: 20 records of 0x148 bytes at world+0x11943dc (world.h).
// At record+0xdc (world+0x11944b8) is an array of 16-bit counters, indexed
// by a small number (goods or settler types; not settled yet).
//
// CGameData::AddPlayerCounter (0x004ffb00): (player, index,
// amount) adds the low 16 bits of `amount` to counter[index] of `player`.
// Does nothing for player 0xFF ("nobody") or while the byte flag at
// world+0x2d250 is set.
// CGameData::SubtractPlayerCounter (0x004ffb40): same arguments and
// conditions; subtracts `amount`, but stores 0 if `amount` (compared as an
// unsigned 32-bit value) is larger than the counter.
// Both: thiscall, three stack arguments, ret 0xc. Some callers only overwrite
// AL after the call, so EAX is reproduced exactly (see the functions).
//
// CGameData::ClearPlayerListLengths (0x0050c9c0): zeroes 200 int32 at
// world+0x11940bc: the lengths of 20 players x 10 lists whose entries
// (uint16, up to 100 each) are at world+0x118a47c; ExecuteCommands sets them
// (command 3). thiscall, no arguments, plain ret; EAX ends up 0.

#include "game/world.h"
#include "hooks.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using layout::Player;

constexpr std::uint32_t kNoPlayer = 0xff;

// The original's index arithmetic: index + player * 164 (164 words = 0x148
// bytes per record), 32-bit. The low 16 bits of the result show up in
// SubtractPlayerCounter's EAX.
std::uint32_t CounterIndex(std::uint32_t player, std::uint32_t index) {
    return index + player * static_cast<std::uint32_t>(sizeof(Player) / 2);
}

// Player::goods[index] of `player`: the same 32-bit address as the original's
// world + 0x11944b8 + CounterIndex(player, index) * 2 (index is not checked).
std::uint16_t* Counter(CGameData* world, std::uint32_t player, std::uint32_t index) {
    return &world->players[player].goods[index];
}

bool CountersFrozen(CGameData* world, std::uint32_t player) {
    return player == kNoPlayer || world->counters_disabled != 0;
}

}  // namespace

using ClearFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx);

// EAX: `player` when nothing is done, else the counter's address.
// Purpose: Adds to one of a player's per-goods counters (how much of each kind of goods the player has).
// Used when goods are produced or picked up.
void __fastcall CGameData_AddPlayerCounter(CGameData* world, void* /*edx*/,
                                                    std::uint32_t player, std::uint32_t index,
                                                    std::uint32_t amount) {
    if (CountersFrozen(world, player)) {
        return;
    }
    std::uint16_t* counter = Counter(world, player, index);
    *counter = static_cast<std::uint16_t>(*counter + amount);
}

// EAX: `player` when nothing is done; otherwise the original has the slot
// number in EAX with its low 16 bits replaced by the old counter value, minus
// `amount` if that was subtracted.
// Purpose: Takes away from one of a player's per-goods counters, never going below zero. Used when goods
// are used up.
std::uint32_t __fastcall CGameData_SubtractPlayerCounter(CGameData* world, void* /*edx*/,
                                                         std::uint32_t player,
                                                         std::uint32_t index,
                                                         std::uint32_t amount) {
    if (CountersFrozen(world, player)) {
        return player;
    }
    const std::uint32_t slot = CounterIndex(player, index);
    std::uint16_t* counter = Counter(world, player, index);
    const std::uint32_t eax = (slot & 0xffff0000u) | *counter;
    if (amount > *counter) {
        *counter = 0;
        return eax;
    }
    *counter = static_cast<std::uint16_t>(*counter - amount);
    return eax - amount;
}

// Purpose: Empties the ten per-player lists of settlers (probably lists of settlers assigned to tasks) for
// all players, at the start of a game.
void __fastcall CGameData_ClearPlayerListLengths(CGameData* world, void* /*edx*/) {
    std::memset(world->active_settler_counts, 0, sizeof(world->active_settler_counts));
}

S3RE_HOOK(0x004ffb00, CGameData_AddPlayerCounter, decltype(&CGameData_AddPlayerCounter),
          Original_CGameData_AddPlayerCounter, CGameData_AddPlayerCounter);
using PlayerCounterFn = decltype(&CGameData_SubtractPlayerCounter);
S3RE_HOOK(0x004ffb40, CGameData_SubtractPlayerCounter, PlayerCounterFn,
          Original_CGameData_SubtractPlayerCounter, CGameData_SubtractPlayerCounter);
S3RE_HOOK(0x0050c9c0, CGameData_ClearPlayerListLengths, decltype(&CGameData_ClearPlayerListLengths),
          Original_CGameData_ClearPlayerListLengths, CGameData_ClearPlayerListLengths);

}  // namespace s3re::game
