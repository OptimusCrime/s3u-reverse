// The players' goods counters, and the lengths of their command lists.

#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using layout::Player;

constexpr std::uint32_t kNoPlayer = 0xff;

// The index of a goods counter in words, from the first player's: a player record is 164 words long. (Its low 16 bits show up
// in SubtractPlayerCounter's result.)
std::uint32_t CounterIndex(std::uint32_t player, std::uint32_t index) {
    return index + player * static_cast<std::uint32_t>(sizeof(Player) / 2);
}

// Player::goods[index] of `player` (not range-checked).
std::uint16_t* Counter(CGameData* world, std::uint32_t player, std::uint32_t index) {
    return &world->players[player].goods[index];
}

bool CountersFrozen(CGameData* world, std::uint32_t player) {
    return player == kNoPlayer || world->counters_disabled != 0;
}

}  // namespace

// 0x4ffb00: Adds to one of a player's per-goods counters (how much of each kind of goods the player has). Used when goods are
// produced or picked up. Nothing happens for player 0xff ("nobody").
void CGameData::AddPlayerCounter(std::uint32_t player, std::uint32_t index, std::uint32_t amount) {
    if (CountersFrozen(this, player)) {
        return;
    }
    std::uint16_t* counter = Counter(this, player, index);
    *counter = static_cast<std::uint16_t>(*counter + amount);
}

// 0x4ffb40: Takes away from one of a player's per-goods counters, never going below zero. Used when goods are used up.
std::uint32_t CGameData::SubtractPlayerCounter(std::uint32_t player, std::uint32_t index, std::uint32_t amount) {
    if (CountersFrozen(this, player)) {
        return player;
    }
    const std::uint32_t slot = CounterIndex(player, index);
    std::uint16_t* counter = Counter(this, player, index);
    const std::uint32_t eax = (slot & 0xffff0000u) | *counter;
    if (amount > *counter) {
        *counter = 0;
        return eax;
    }
    *counter = static_cast<std::uint16_t>(*counter - amount);
    return eax - amount;
}

// 0x50c9c0: Empties the ten per-player lists of settlers (probably lists of settlers assigned to tasks) for all
// players, at the start of a game.
void CGameData::ClearPlayerListLengths() { std::memset(active_settler_counts, 0, sizeof(active_settler_counts)); }

S3RE_METHOD(0x004ffb00, CGameData::AddPlayerCounter);
S3RE_METHOD(0x004ffb40, CGameData::SubtractPlayerCounter);
S3RE_METHOD(0x0050c9c0, CGameData::ClearPlayerListLengths);

}  // namespace s3re::game
