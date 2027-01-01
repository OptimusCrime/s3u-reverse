// What a spell costs. The spells of each race (8) are listed in a table; the player's record has the mana needed per slot of
// that list. A spell gets dearer each time it is cast: needed += (needed - 1) / 4 + 1.

#include "game/debug_log.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

using layout::Player;

constexpr std::uint32_t kSpellSlots = 8;
static_assert(sizeof(Player::spell_mana) == kSpellSlots * sizeof(std::int32_t));

// int32[race][8]: the spells of each race, in S3.EXE.

}  // namespace

namespace {

template <bool kSigned>
std::uint32_t HasManaFor(CGameData* world, std::uint32_t player, std::uint32_t spell) {
    Player& record = world->players[player];  // player is not checked
    const auto race = static_cast<std::uint32_t>(record.race);
    // The original walks from g_raceSpells[race] (32-bit address arithmetic).
    const auto* spells = g_raceSpells[race];
    std::uint32_t slot = 0;
    while (slot < kSpellSlots && spells[slot] != spell) {
        ++slot;
    }
    // Slot 8 (spell not in the list) reads the number after spell_mana (Player::promotion_cost), like the original.
    const auto needed = static_cast<std::uint32_t>(record.spell_mana[slot]);
    DebugLog(texts::kManaNeeded, needed, slot);
    const auto mana = static_cast<std::uint32_t>(record.mana);
    const bool enough = kSigned ? static_cast<std::int32_t>(mana) >= static_cast<std::int32_t>(needed) : mana >= needed;
    return (needed & 0xffffff00u) | (enough ? 1u : 0u);
}

}  // namespace

// 0x54b240: Whether a player has enough mana (collected through their temples) to cast a given spell ('god event').
// Used by the computer players before they cast.
std::uint32_t CGameData::HasManaForSpell(std::uint32_t player, std::uint32_t spell) {
    return HasManaFor<false>(this, player, spell);
}

// 0x54b2b0: Takes the mana for a cast spell from the player and makes the next cast of that spell dearer.
void CGameData::PayForSpell(std::uint32_t player, std::uint32_t spell) {
    Player& record = players[player];
    const auto* spells = g_raceSpells[static_cast<std::uint32_t>(record.race)];
    std::uint32_t slot = 0;
    while (slot < kSpellSlots && spells[slot] != spell) {
        ++slot;
    }
    std::int32_t& cost = slot < kSpellSlots ? record.spell_mana[slot] : record.promotion_cost;
    const auto needed = static_cast<std::uint32_t>(cost);
    record.mana = static_cast<std::int32_t>(static_cast<std::uint32_t>(record.mana) - needed);
    cost = static_cast<std::int32_t>(((needed - 1) >> 2) + 1 + needed);
}

S3RE_METHOD(0x0054b2b0, CGameData::PayForSpell);
S3RE_METHOD(0x0054b240, CGameData::HasManaForSpell);

}  // namespace s3re::game
