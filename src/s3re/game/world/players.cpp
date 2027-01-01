// The players' goods counters, and the lengths of their command lists.

#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using layout::Player;

constexpr std::uint32_t kNoPlayer = 0xff;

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
void CGameData::SubtractPlayerCounter(std::uint32_t player, std::uint32_t index, std::uint32_t amount) {
    if (CountersFrozen(this, player)) {
        return;
    }
    std::uint16_t* counter = Counter(this, player, index);
    *counter = static_cast<std::uint16_t>(amount > *counter ? 0 : *counter - amount);
}

// 0x50c9c0: Empties the ten per-player lists of settlers (probably lists of settlers assigned to tasks) for all
// players, at the start of a game.
void CGameData::ClearPlayerListLengths() { std::memset(active_settler_counts, 0, sizeof(active_settler_counts)); }

S3RE_METHOD(0x004ffb00, CGameData::AddPlayerCounter);
S3RE_METHOD(0x004ffb40, CGameData::SubtractPlayerCounter);
S3RE_METHOD(0x0050c9c0, CGameData::ClearPlayerListLengths);

}  // namespace s3re::game
