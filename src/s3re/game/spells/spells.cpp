// Spells ("god events", Volker\GodlyEvents.cpp): the dispatcher and the
// small spells. Each spell checks HasManaForSpell (0x54b240) and, when it
// had an effect, pays with PayForSpell (0x54b2b0); see godly_events.cpp.
// The ring table world+0x110a588 (MapOffset) gives the area: the first N
// offsets around (x, y), N = g_spellRingCounts[spell] (0x65a1d8; 127, 200,
// 100, 200 for spells 6..9 in the image; re-read every step of a loop), tiles checked
// signed against the map size. Spell numbers: the Spell enum (enums.h).
//
// CGameData::ExecuteSpell (0x005480b0): (player, x, y, a4, spell), the
//   timed event of type 2 (UpdateEnvironment). x, y clamped to the map
//   (signed); then by spell (jump table 0x5482bc): 0..3 0x548340(player, x,
//   y, spell); 4 0x548fb0; 5 RevealSpot; 6 BurnTrees; 7 AddFish; 8
//   HalveResources; 9 GrowCrops (player, x, y); 10, 12, 16, 17, 24, 25
//   0x549f40(player, x, y, spell); 11 0x54a370; 13 0x54a7c0 and 14 0x54a540
//   (player, x, y, a4); 15 0x54a1e0; 18..20, 27 0x549bd0 ("xxx about to
//   execute EventConvert..."); 21..23, 26 0x5499b0 ("EventGodlyG..."); 28
//   0x54aa40 and 29 0x54acd0 (player, x, y, a4; "EventGoodsB/S..."); 30
//   0x5492a0 ("EventTreeCut..."); 31 RevealMap(player) ("EventReveal...");
//   the DebugLog comes before the call. Other spells: nothing. ret 0x14.
//   EAX not used (the caller overwrites it).
// CGameData::SpellRevealSpot (0x00549530): (player, x, y) spell 5: for the
//   local player, the first free reveal point (active == 0, of 50) gets (x,
//   y), countdown 250 (0xfa) and active 1, the high-water mark raised (signed).
//   Paid also for other players and when all 50 are taken. ret 0xc.
// CGameData::SpellRevealMap (0x005495d0): (player) spell 31: for the local
//   player: if g_revealMap is not 1 yet: g_revealMap = 1, player +0x124 =
//   1, +0x128 = g_gameTick, DebugLog("xxx GE done: optionviewall SET");
//   else PushUiFeedback(54, 0x36). Always paid. ret 4.
// CGameData::SpellBurnTrees (0x00549650): (player, x, y) spell 6: trees
//   0x44..0x51 among the first 127 offsets catch fire (object 0xf3); paid
//   if any did. ret 0xc.
// CGameData::SpellAddFish (0x00549700): (player, x, y) spell 7: on water
//   tiles (terrain & 0xf0 == 0) among the first 200 offsets the resource
//   byte += 1 + (Random() & 0xffff) % 4 (byte arithmetic), at most 0xf
//   (results >= 0x10 become 0xf); paid if any tile was on the map and
//   water. ret 0xc.
// CGameData::SpellHalveResources (0x005497f0): (player, x, y) spell 8: the
//   resource amount (low nibble) of the first 100 offsets' tiles is halved
//   ((r >> 1) & 7 | r & 0xf0); paid if any tile was on the map. ret 0xc.
// CGameData::SpellGrowCrops (0x005498a0): (player, x, y) spell 9: growing
//   crops (grain, vines, rice) among the first 200 offsets advance three
//   stages within their kind (0x55..0x5d up to 0x5d, 0x5e..0x66 up to 0x66, 0x67..0x6f up to
//   0x6f, one after the other on the same tile); paid if any grew. ret 0xc.
// thiscall (ECX = world).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/objects.h"
#include "game/enums/spells.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/world.h"
#include "hooks.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// spells/godly_events.cpp
// spells/godly_events.cpp
// spells/spell_units.cpp
// spells/spell_units.cpp

namespace {

using layout::MapOffset;
using layout::Tile;
using U = std::uint32_t;

constexpr std::uintptr_t kPushUiFeedback = 0x004febe0;

constexpr std::int32_t kRevealPoints = 50;
constexpr std::int32_t kRevealSpotTicks = 250;  // 0xfa
constexpr U kFeedbackMapAlreadyRevealed = 54;   // PushUiFeedback 0x36 (probably "not possible")

// BurnTrees sets the trees 0x44..0x51 on fire, not the whole tree range
// (0x44..0x53, game/enums/objects.h), as the original.
constexpr std::uint8_t kLastBurningTree = 0x51;
constexpr std::int32_t kGrowStages = 3;

// Tile::resources: fish in the low nibble, up to 15.
constexpr std::uint8_t kMaxFish = 15;
constexpr U kFishVariants = 4;  // AddFish adds 1..4

// The handlers, by address.
constexpr std::uintptr_t kSpellArea = 0x00548340;      // spells 0..3
constexpr std::uintptr_t kSpell4 = 0x00548fb0;
constexpr std::uintptr_t kRevealSpot = 0x00549530;
constexpr std::uintptr_t kBurnTrees = 0x00549650;
constexpr std::uintptr_t kAddFish = 0x00549700;
constexpr std::uintptr_t kHalveResources = 0x005497f0;
constexpr std::uintptr_t kGrowCrops = 0x005498a0;
constexpr std::uintptr_t kSpell549f40 = 0x00549f40;
constexpr std::uintptr_t kSpell11 = 0x0054a370;
constexpr std::uintptr_t kSpell13 = 0x0054a7c0;
constexpr std::uintptr_t kSpell14 = 0x0054a540;
constexpr std::uintptr_t kSpell15 = 0x0054a1e0;
constexpr std::uintptr_t kConvert = 0x00549bd0;
constexpr std::uintptr_t kGodly = 0x005499b0;
constexpr std::uintptr_t kGoodsB = 0x0054aa40;
constexpr std::uintptr_t kGoodsS = 0x0054acd0;
constexpr std::uintptr_t kTreeCut = 0x005492a0;
constexpr std::uintptr_t kRevealMapSpell = 0x005495d0;

void DebugLog(const GameText& format) {
    GameDebugLog(format);
}

bool HasMana(CGameData* world, U player, U spell) {
    return (world->HasManaForSpell(player, spell) & 0xff) != 0;
}

void Pay(CGameData* world, U player, U spell) {
    world->PayForSpell(player, spell);
}

// Calls visit(tile) for the map tiles among the first g_spellRingCounts[spell]
// offsets around (x, y).
template <typename Visit>
void ForArea(CGameData* world, Spell spell, std::int32_t x, std::int32_t y, Visit visit) {
    for (std::int32_t i = 0; i < g_spellRingCounts[Value(spell)]; ++i) {
        const MapOffset& o = world->offsets[i];
        const std::int32_t tx = o.dx + x;
        const std::int32_t ty = o.dy + y;
        const auto size = static_cast<std::int32_t>(world->map_size);
        if (tx >= 0 && tx < size && ty >= 0 && ty < size) {
            visit(world->tiles[tx][ty]);
        }
    }
}

}  // namespace

using SpellFn = U(__fastcall*)(CGameData* world, void* edx, U player, std::int32_t x, std::int32_t y);
using RevealMapFn = U(__fastcall*)(CGameData* world, void* edx, U player);
using ExecuteFn = U(__fastcall*)(CGameData* world, void* edx, U player, std::int32_t x, std::int32_t y, U a4, U spell);

// Purpose: Spell 5: lets the casting (local) player see a spot of the map for a while.
void __fastcall CGameData_SpellRevealSpot(CGameData* world, void*, U player, std::int32_t x, std::int32_t y) {
    constexpr U kSpell = Value(Spell::RevealSpot);
    if (!HasMana(world, player, kSpell)) {
        return;
    }
    if (player == static_cast<U>(world->local_player)) {
        std::int32_t i = 0;
        while (world->reveal_points[i].active != 0) {
            if (++i >= kRevealPoints) {
                Pay(world, player, kSpell);  // all taken: paid all the same
                return;
            }
        }
        layout::RevealPoint& point = world->reveal_points[i];
        point.x = x;
        point.y = y;
        point.countdown = kRevealSpotTicks;
        point.active = 1;
        if (i > world->reveal_point_high_water) {
            world->reveal_point_high_water = i;
        }
    }
    Pay(world, player, kSpell);
}

// Purpose: Spell 31: shows the local player the whole map.
void __fastcall CGameData_SpellRevealMap(CGameData* world, void*, U player) {
    constexpr U kSpell = Value(Spell::RevealMap);
    if (!HasMana(world, player, kSpell)) {
        return;
    }
    if (player == static_cast<U>(world->local_player)) {
        std::int32_t& reveal = g_revealMap;
        if (reveal != 1) {
            reveal = 1;
            layout::Player& p = world->players[player];
            p.map_revealed = 1;
            p.map_revealed_tick = static_cast<std::int32_t>(g_gameTick.get());
            DebugLog(texts::kRevealMapDone);
            Pay(world, player, kSpell);
            return;
        }
        world->PushUiFeedback(kFeedbackMapAlreadyRevealed);
    }
    Pay(world, player, kSpell);
}

// Purpose: Spell 6: sets the trees around a spot on fire.
void __fastcall CGameData_SpellBurnTrees(CGameData* world, void*, U player, std::int32_t x, std::int32_t y) {
    constexpr U kSpell = Value(Spell::BurnTrees);
    if (!HasMana(world, player, kSpell)) {
        return;
    }
    bool done = false;
    ForArea(world, Spell::BurnTrees, x, y, [&](Tile& t) {
        if (t.object >= kObjectFirstTree && t.object <= kLastBurningTree) {
            t.object = kObjectFireStart;
            done = true;
        }
    });
    if (done) {
        Pay(world, player, kSpell);
    }
}

// Purpose: Spell 7: fills the waters around a spot with fish.
void __fastcall CGameData_SpellAddFish(CGameData* world, void*, U player, std::int32_t x, std::int32_t y) {
    constexpr U kSpell = Value(Spell::AddFish);
    if (!HasMana(world, player, kSpell)) {
        return;
    }
    bool done = false;
    ForArea(world, Spell::AddFish, x, y, [&](Tile& t) {
        if ((t.terrain & kTerrainClassMask) != kTerrainClassWater) {
            return;
        }
        done = true;
        const U r = world->Random() & 0xffff;
        // Byte arithmetic: the store comes first, then the cap.
        const auto fish = static_cast<std::uint8_t>(t.resources + static_cast<std::uint8_t>(r % kFishVariants + 1));
        t.resources = fish;
        if (fish > kMaxFish) {
            t.resources = kMaxFish;
        }
    });
    if (done) {
        Pay(world, player, kSpell);
    }
}

// Purpose: Spell 8: halves the resources (ore, fish) around a spot, probably to harm an enemy.
void __fastcall CGameData_SpellHalveResources(CGameData* world, void*, U player, std::int32_t x, std::int32_t y) {
    constexpr U kSpell = Value(Spell::HalveResources);
    if (!HasMana(world, player, kSpell)) {
        return;
    }
    bool done = false;
    ForArea(world, Spell::HalveResources, x, y, [&](Tile& t) {
        done = true;
        // The amount (low nibble) halves; the kind (high nibble) stays.
        const std::uint8_t r = t.resources;
        t.resources = static_cast<std::uint8_t>(((r >> 1) & 7) | (r & 0xf0));
    });
    if (done) {
        Pay(world, player, kSpell);
    }
}

// Purpose: Spell 9: makes the crops (grain, vines, rice) around a spot grow
// faster. (Was SpellGrowTrees, named before the objects were known; the
// ranges are the three crops of game/enums/objects.h, not trees.)
void __fastcall CGameData_SpellGrowCrops(CGameData* world, void*, U player, std::int32_t x, std::int32_t y) {
    constexpr U kSpell = Value(Spell::GrowCrops);
    if (!HasMana(world, player, kSpell)) {
        return;
    }
    bool done = false;
    ForArea(world, Spell::GrowCrops, x, y, [&](Tile& t) {
        // The three crops (planted .. done); one after the other on the
        // same tile, as in the original.
        static constexpr std::uint8_t kKinds[3][2] = {{kObjectGrainSown, kObjectGrainDone},
                                                      {kObjectVinePlanted, kObjectVineDone},
                                                      {kObjectRicePlanted, kObjectRiceDone}};
        for (const auto& kind : kKinds) {
            const std::uint8_t o = t.object;
            if (o >= kind[0] && o <= kind[1]) {
                done = true;
                const std::int32_t grown = o + kGrowStages;
                t.object = static_cast<std::uint8_t>(grown > kind[1] ? kind[1] : grown);
            }
        }
    });
    if (done) {
        Pay(world, player, kSpell);
    }
}

// Purpose: Carries out a spell when its cast time has come: picks the spell's effect by its number.
void __fastcall CGameData_ExecuteSpell(CGameData* world, void*, U player, std::int32_t x, std::int32_t y, U a4, U spell) {
    const auto size = static_cast<std::int32_t>(world->map_size);
    if (x < 0) {
        x = 0;
    }
    if (x >= size) {
        x = size - 1;
    }
    if (y < 0) {
        y = 0;
    }
    if (y >= size) {
        y = size - 1;
    }
    const U ux = static_cast<U>(x);
    const U uy = static_cast<U>(y);
    // The spell is a dword (same width as Spell); values past 31 do nothing.
    switch (static_cast<Spell>(spell)) {
    case Spell::Spell0: case Spell::Spell1: case Spell::Spell2: case Spell::Spell3:
        world->SpellTransformLand(player, ux, uy, spell);
        return;
    case Spell::Spell4: world->SpellCreateStones(player, ux, uy);
    return;
    case Spell::RevealSpot: world->SpellRevealSpot(player, ux, uy);
    return;
    case Spell::BurnTrees: world->SpellBurnTrees(player, ux, uy);
    return;
    case Spell::AddFish: world->SpellAddFish(player, ux, uy);
    return;
    case Spell::HalveResources:
        world->SpellHalveResources(player, ux, uy);
        return;
    case Spell::GrowCrops: world->SpellGrowCrops(player, ux, uy);
    return;
    case Spell::Spell10: case Spell::Spell12: case Spell::Spell16: case Spell::Spell17: case Spell::Spell24:
    case Spell::Spell25:
        world->SpellMarkSoldiers(player, ux, uy, spell);
        return;
    case Spell::Spell11: world->SpellConvertSettlers(player, ux, uy);
    return;
    case Spell::Spell13: world->SpellTeleportEnemies(player, ux, uy, a4);
    return;
    case Spell::Spell14: world->SpellGatherUnits(player, ux, uy, a4);
    return;
    case Spell::Spell15: world->SpellDisarmBowmen(player, ux, uy);
    return;
    case Spell::ConvertGoodsRoman: case Spell::ConvertGoodsEgyptian: case Spell::ConvertGoodsAsian:
    case Spell::ConvertGoodsAmazon:
        DebugLog(texts::kExecuteConvertGoods);
        world->SpellConvertGoods(player, ux, uy);
        return;
    case Spell::GodlyGoodsRoman: case Spell::GodlyGoodsEgyptian: case Spell::GodlyGoodsAsian:
    case Spell::GodlyGoodsAmazon:
        DebugLog(texts::kExecuteGodlyGoods);
        world->SpellGodlyGoods(player, ux, uy);
        return;
    case Spell::GoodsBan:
        DebugLog(texts::kExecuteGoodsBan);
        world->SpellGoodsBan(player, ux, uy, a4);
        return;
    case Spell::GoodsSummon:
        DebugLog(texts::kExecuteGoodsSummon);
        world->SpellGoodsSummon(player, ux, uy, a4);
        return;
    case Spell::TreeCurse:
        DebugLog(texts::kExecuteTreeCurse);
        world->SpellTreeCurse(player, ux, uy);
        return;
    case Spell::RevealMap:
        DebugLog(texts::kExecuteRevealMap);
        world->SpellRevealMap(player);
        return;
    default:
        return;
    }
}

S3RE_HOOK(0x005480b0, CGameData_ExecuteSpell, decltype(&CGameData_ExecuteSpell), Original_CGameData_ExecuteSpell, CGameData_ExecuteSpell);
S3RE_HOOK(0x00549530, CGameData_SpellRevealSpot, decltype(&CGameData_SpellRevealSpot), Original_CGameData_SpellRevealSpot,
          CGameData_SpellRevealSpot);
S3RE_HOOK(0x005495d0, CGameData_SpellRevealMap, decltype(&CGameData_SpellRevealMap), Original_CGameData_SpellRevealMap,
          CGameData_SpellRevealMap);
S3RE_HOOK(0x00549650, CGameData_SpellBurnTrees, decltype(&CGameData_SpellBurnTrees), Original_CGameData_SpellBurnTrees,
          CGameData_SpellBurnTrees);
S3RE_HOOK(0x00549700, CGameData_SpellAddFish, decltype(&CGameData_SpellAddFish), Original_CGameData_SpellAddFish, CGameData_SpellAddFish);
S3RE_HOOK(0x005497f0, CGameData_SpellHalveResources, decltype(&CGameData_SpellHalveResources), Original_CGameData_SpellHalveResources,
          CGameData_SpellHalveResources);
S3RE_HOOK(0x005498a0, CGameData_SpellGrowCrops, decltype(&CGameData_SpellGrowCrops), Original_CGameData_SpellGrowCrops,
          CGameData_SpellGrowCrops);

}  // namespace s3re::game
