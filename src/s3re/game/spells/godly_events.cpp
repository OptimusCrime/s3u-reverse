// God events (spells), from the original source file
// Volker\GodlyEvents.cpp (see re/source_files.md).
//
// Player records: 0x148 bytes at world+0x11943dc; +0x4 race, +0x8c mana,
// +0x94 int32[8] mana needed per spell slot (Player::race / mana /
// spell_mana). The spells of each race are
// listed in the table at 0x00658d64 in S3.EXE (8 int32 per race, 32-byte
// stride), e.g. the Romans: 5, 3, 9, 10, 21, 18, 8, 11 (RevealSpot,
// Spell3, GrowCrops, ...; all four lists and the names: Spell in enums.h).
//
// CGameData::HasManaForSpell (0x0054b240): (player, spell): slot = the
//   index of `spell` in the race's list (8 if it isn't there, which reads
//   the dword after the list); DebugLog("xxx Godevent mana needed: %u at
//   slot: %u", needed, slot); returns mana >= needed (unsigned) in AL. The
//   other bits of EAX are those of `needed` (setae only writes AL),
//   reproduced. 18 call sites in the AI code around 0x548340. ret 8.
// CGameData::PayForSpell (0x0054b2b0): (player, spell): the same slot
//   lookup (no DebugLog); mana -= needed, then the spell gets dearer:
//   needed += (needed - 1) / 4 + 1 (unsigned). Called by every spell after it
//   was cast (0x548340 and the GodlyEvents handlers). ret 8; EAX not used.
// thiscall (ECX = world).

#include "game/debug_log.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/world.h"
#include "hooks.h"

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
std::uint32_t HasManaForSpell(CGameData* world, std::uint32_t player, std::uint32_t spell) {
    Player& record = world->players[player];  // player is not checked
    const auto race = static_cast<std::uint32_t>(record.race);
    // The original walks from g_raceSpells[race] (32-bit address arithmetic).
    const auto* spells = g_raceSpells[race];
    std::uint32_t slot = 0;
    while (slot < kSpellSlots && spells[slot] != spell) {
        ++slot;
    }
    // Slot 8 (spell not in the list) reads the dword after spell_mana
    // (Player::promotion_cost), like the original.
    const auto needed = static_cast<std::uint32_t>(record.spell_mana[slot]);
    GameDebugLog(texts::kManaNeeded, needed, slot);
    const auto mana = static_cast<std::uint32_t>(record.mana);
    const bool enough = kSigned ? static_cast<std::int32_t>(mana) >= static_cast<std::int32_t>(needed) : mana >= needed;
    return (needed & 0xffffff00u) | (enough ? 1u : 0u);
}

}  // namespace

// Purpose: Whether a player has enough mana (collected through their temples) to cast a given spell ('god
// event'). Used by the computer players before they cast.
std::uint32_t __fastcall CGameData_HasManaForSpell(CGameData* world, void*, std::uint32_t player,
                                                   std::uint32_t spell) {
    return HasManaForSpell<false>(world, player, spell);
}

// Purpose: Takes the mana for a cast spell from the player and makes the next cast of that spell dearer.
void __fastcall CGameData_PayForSpell(CGameData* world, void*, std::uint32_t player, std::uint32_t spell) {
    Player& record = world->players[player];
    const auto* spells = g_raceSpells[static_cast<std::uint32_t>(record.race)];
    std::uint32_t slot = 0;
    while (slot < kSpellSlots && spells[slot] != spell) {
        ++slot;
    }
    // Slot 8 is the dword after spell_mana (Player::promotion_cost), as in the original.
    std::int32_t& cost = slot < kSpellSlots ? record.spell_mana[slot] : record.promotion_cost;
    const auto needed = static_cast<std::uint32_t>(cost);
    record.mana = static_cast<std::int32_t>(static_cast<std::uint32_t>(record.mana) - needed);
    cost = static_cast<std::int32_t>(((needed - 1) >> 2) + 1 + needed);
}

using PayFn = decltype(&CGameData_PayForSpell);
S3RE_HOOK(0x0054b2b0, CGameData_PayForSpell, PayFn, Original_CGameData_PayForSpell, CGameData_PayForSpell);
using HasManaFn = decltype(&CGameData_HasManaForSpell);
S3RE_HOOK(0x0054b240, CGameData_HasManaForSpell, HasManaFn, Original_CGameData_HasManaForSpell,
          CGameData_HasManaForSpell);

}  // namespace s3re::game
