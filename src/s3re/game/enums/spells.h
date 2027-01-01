#pragma once

// Spells (god events).
// Part of game/enums.h (the umbrella; see its header comment for the
// conventions of all enums). Evidence: re/enums.md.

#include <cstdint>

#include "game/enums/value.h"

namespace s3re::game {

// ---------------------------------------------------------------- Spell
// The spells ("god events", Volker\GodlyEvents.cpp): the spell argument of
// ExecuteSpell (0x5480b0, a dword), HasManaForSpell and PayForSpell. Each
// race has eight (table 0x658d64): Romans 5, 3, 9, 10, 21, 18, 8, 11;
// Egyptians 2, 0, 19, 6, 22, 12, 13, 15; Asians 1, 4, 7, 23, 20, 16, 17, 14;
// Amazons 31, 30, 29, 28, 26, 27, 24, 25. Names from ExecuteSpell's
// handlers and its DebugLog texts ("xxx about to execute EventConvertGoods",
// ...); evidence in re/enums.md.
enum class Spell : std::uint32_t {
    // The land around turns into another kind, step by step (SpellTransformLand 0x548340).
    DrainSwamp = 0,      // Egyptian
    MeltSnow = 1,        // Asian
    MakeDesert = 2,      // Egyptian
    GreenDesert = 3,     // Roman
    CreateStones = 4,    // Asian: stones on free land
    RevealSpot = 5,      // Roman: a reveal point for a while
    BurnTrees = 6,       // Egyptian: trees nearby catch fire
    AddFish = 7,         // Asian: fish in the waters nearby
    HalveResources = 8,  // Roman: halves the resources nearby
    GrowCrops = 9,       // Roman: crops (grain, vines, rice) grow three stages; was GrowTrees
    // The battle spells. 10, 12, 16, 17, 24 and 25 mark soldiers with a flag for a while (SpellMarkSoldiers 0x549f40).
    HalfDamage = 10,          // Roman: enemy soldiers deal half damage
    ConvertEnemies = 11,      // Roman: enemy units change sides
    DoubleDamage = 12,        // Egyptian: own soldiers deal double damage
    TeleportEnemies = 13,     // Egyptian: enemy units near a settler move to a spot
    GatherUnits = 14,         // Asian: own units near a spot gather at a settler
    DisarmBowmen = 15,        // Egyptian: enemy bowmen become pioneers
    ThreeQuarterDamage = 16,  // Asian: own soldiers deal three quarters of their damage (as the original has it)
    StrongHit = 17,           // Asian: own soldiers get the strong hit
    ConvertGoodsRoman = 18,   // "EventConvertGoods" (handler 0x549bd0)
    ConvertGoodsEgyptian = 19,
    ConvertGoodsAsian = 20,
    GodlyGoodsRoman = 21,  // "EventGodlyGoods" (handler 0x5499b0)
    GodlyGoodsEgyptian = 22,
    GodlyGoodsAsian = 23,
    Spell24 = 24,  // Amazon: enemy soldiers get flag 0x80 (meaning unknown)
    Spell25 = 25,  // Amazon: own soldiers get flag 0x10 (meaning for soldiers unknown)
    GodlyGoodsAmazon = 26,
    ConvertGoodsAmazon = 27,
    GoodsBan = 28,     // Amazon: "EventGoodsBan" (handler 0x54aa40)
    GoodsSummon = 29,  // Amazon: "EventGoodsSummon" (handler 0x54acd0)
    TreeCurse = 30,    // Amazon: "EventTreeCurse" (handler 0x5492a0)
    RevealMap = 31,    // Amazon: "EventRevealMap", the whole map for the local player
};
constexpr std::uint32_t kSpellCount = 32;

}  // namespace s3re::game
