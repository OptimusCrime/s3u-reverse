// Spells: the dispatcher and the small spells. Each spell checks HasManaForSpell and, when it had an effect, pays with
// PayForSpell (godly_events.cpp). The area are the first g_spellRingCounts[spell] offsets around (x, y).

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
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using layout::MapOffset;
using layout::Tile;
using U = std::uint32_t;

constexpr std::int32_t kRevealPoints = 50;
constexpr std::int32_t kRevealSpotTicks = 250;  // 0xfa
constexpr U kFeedbackMapAlreadyRevealed = 54;   // PushUiFeedback 0x36 (probably "not possible")

// BurnTrees sets the trees 0x44..0x51 on fire, not the whole tree range (0x44..0x53).
constexpr std::uint8_t kLastBurningTree = 0x51;
constexpr std::int32_t kGrowStages = 3;

// Tile::resources: fish in the low nibble, up to 15.
constexpr std::uint8_t kMaxFish = 15;
constexpr U kFishVariants = 4;  // AddFish adds 1..4

bool HasMana(CGameData* world, U player, U spell) { return (world->HasManaForSpell(player, spell) & 0xff) != 0; }

void Pay(CGameData* world, U player, U spell) { world->PayForSpell(player, spell); }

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

// 0x549530: Spell 5: lets the casting (local) player see a spot of the map for a while.
void CGameData::SpellRevealSpot(U player, std::int32_t x, std::int32_t y) {
    constexpr U kSpell = Value(Spell::RevealSpot);
    if (!HasMana(this, player, kSpell)) {
        return;
    }
    if (player == static_cast<U>(local_player)) {
        std::int32_t i = 0;
        while (reveal_points[i].active != 0) {
            if (++i >= kRevealPoints) {
                Pay(this, player, kSpell);  // all taken: paid all the same
                return;
            }
        }
        layout::RevealPoint& point = reveal_points[i];
        point.x = x;
        point.y = y;
        point.countdown = kRevealSpotTicks;
        point.active = 1;
        if (i > reveal_point_high_water) {
            reveal_point_high_water = i;
        }
    }
    Pay(this, player, kSpell);
}

// 0x5495d0: Spell 31: shows the local player the whole map.
void CGameData::SpellRevealMap(U player) {
    constexpr U kSpell = Value(Spell::RevealMap);
    if (!HasMana(this, player, kSpell)) {
        return;
    }
    if (player == static_cast<U>(local_player)) {
        std::int32_t& reveal = g_revealMap;
        if (reveal != 1) {
            reveal = 1;
            layout::Player& p = players[player];
            p.map_revealed = 1;
            p.map_revealed_tick = static_cast<std::int32_t>(g_gameTick.get());
            DebugLog(texts::kRevealMapDone);
            Pay(this, player, kSpell);
            return;
        }
        PushUiFeedback(kFeedbackMapAlreadyRevealed);
    }
    Pay(this, player, kSpell);
}

// 0x549650: Spell 6: sets the trees around a spot on fire.
void CGameData::SpellBurnTrees(U player, std::int32_t x, std::int32_t y) {
    constexpr U kSpell = Value(Spell::BurnTrees);
    if (!HasMana(this, player, kSpell)) {
        return;
    }
    bool done = false;
    ForArea(this, Spell::BurnTrees, x, y, [&](Tile& t) {
        if (t.object >= kObjectFirstTree && t.object <= kLastBurningTree) {
            t.object = kObjectFireStart;
            done = true;
        }
    });
    if (done) {
        Pay(this, player, kSpell);
    }
}

// 0x549700: Spell 7: fills the waters around a spot with fish.
void CGameData::SpellAddFish(U player, std::int32_t x, std::int32_t y) {
    constexpr U kSpell = Value(Spell::AddFish);
    if (!HasMana(this, player, kSpell)) {
        return;
    }
    bool done = false;
    ForArea(this, Spell::AddFish, x, y, [&](Tile& t) {
        if ((t.terrain & kTerrainClassMask) != kTerrainClassWater) {
            return;
        }
        done = true;
        const U r = Random() & 0xffff;
        // Byte arithmetic: the store comes first, then the cap.
        const auto fish = static_cast<std::uint8_t>(t.resources + static_cast<std::uint8_t>(r % kFishVariants + 1));
        t.resources = fish;
        if (fish > kMaxFish) {
            t.resources = kMaxFish;
        }
    });
    if (done) {
        Pay(this, player, kSpell);
    }
}

// 0x5497f0: Spell 8: halves the resources (ore, fish) around a spot, probably to harm an enemy.
void CGameData::SpellHalveResources(U player, std::int32_t x, std::int32_t y) {
    constexpr U kSpell = Value(Spell::HalveResources);
    if (!HasMana(this, player, kSpell)) {
        return;
    }
    bool done = false;
    ForArea(this, Spell::HalveResources, x, y, [&](Tile& t) {
        done = true;
        // The amount (low nibble) halves; the kind (high nibble) stays.
        const std::uint8_t r = t.resources;
        t.resources = static_cast<std::uint8_t>(((r >> 1) & 7) | (r & 0xf0));
    });
    if (done) {
        Pay(this, player, kSpell);
    }
}

// 0x5498a0: Spell 9: makes the crops (grain, vines, rice) around a spot grow faster. (Was SpellGrowTrees, named before
// the objects were known; the ranges are the three crops of game/enums/objects.h, not trees.)
void CGameData::SpellGrowCrops(U player, std::int32_t x, std::int32_t y) {
    constexpr U kSpell = Value(Spell::GrowCrops);
    if (!HasMana(this, player, kSpell)) {
        return;
    }
    bool done = false;
    ForArea(this, Spell::GrowCrops, x, y, [&](Tile& t) {
        // The three crops (planted .. done); one after the other on the same tile.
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
        Pay(this, player, kSpell);
    }
}

// 0x5480b0: Carries out a spell when its cast time has come: picks the spell's effect by its number.
void CGameData::ExecuteSpell(U player, std::int32_t x, std::int32_t y, U a4, U spell) {
    const auto size = static_cast<std::int32_t>(map_size);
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
    case Spell::Spell0:
    case Spell::Spell1:
    case Spell::Spell2:
    case Spell::Spell3: SpellTransformLand(player, ux, uy, spell); return;
    case Spell::Spell4: SpellCreateStones(player, ux, uy); return;
    case Spell::RevealSpot: SpellRevealSpot(player, ux, uy); return;
    case Spell::BurnTrees: SpellBurnTrees(player, ux, uy); return;
    case Spell::AddFish: SpellAddFish(player, ux, uy); return;
    case Spell::HalveResources: SpellHalveResources(player, ux, uy); return;
    case Spell::GrowCrops: SpellGrowCrops(player, ux, uy); return;
    case Spell::Spell10:
    case Spell::Spell12:
    case Spell::Spell16:
    case Spell::Spell17:
    case Spell::Spell24:
    case Spell::Spell25: SpellMarkSoldiers(player, ux, uy, spell); return;
    case Spell::Spell11: SpellConvertSettlers(player, ux, uy); return;
    case Spell::Spell13: SpellTeleportEnemies(player, ux, uy, a4); return;
    case Spell::Spell14: SpellGatherUnits(player, ux, uy, a4); return;
    case Spell::Spell15: SpellDisarmBowmen(player, ux, uy); return;
    case Spell::ConvertGoodsRoman:
    case Spell::ConvertGoodsEgyptian:
    case Spell::ConvertGoodsAsian:
    case Spell::ConvertGoodsAmazon:
        DebugLog(texts::kExecuteConvertGoods);
        SpellConvertGoods(player, ux, uy);
        return;
    case Spell::GodlyGoodsRoman:
    case Spell::GodlyGoodsEgyptian:
    case Spell::GodlyGoodsAsian:
    case Spell::GodlyGoodsAmazon:
        DebugLog(texts::kExecuteGodlyGoods);
        SpellGodlyGoods(player, ux, uy);
        return;
    case Spell::GoodsBan:
        DebugLog(texts::kExecuteGoodsBan);
        SpellGoodsBan(player, ux, uy, a4);
        return;
    case Spell::GoodsSummon:
        DebugLog(texts::kExecuteGoodsSummon);
        SpellGoodsSummon(player, ux, uy, a4);
        return;
    case Spell::TreeCurse:
        DebugLog(texts::kExecuteTreeCurse);
        SpellTreeCurse(player, ux, uy);
        return;
    case Spell::RevealMap:
        DebugLog(texts::kExecuteRevealMap);
        SpellRevealMap(player);
        return;
    default: return;
    }
}

S3RE_METHOD(0x005480b0, CGameData::ExecuteSpell);
S3RE_METHOD(0x00549530, CGameData::SpellRevealSpot);
S3RE_METHOD(0x005495d0, CGameData::SpellRevealMap);
S3RE_METHOD(0x00549650, CGameData::SpellBurnTrees);
S3RE_METHOD(0x00549700, CGameData::SpellAddFish);
S3RE_METHOD(0x005497f0, CGameData::SpellHalveResources);
S3RE_METHOD(0x005498a0, CGameData::SpellGrowCrops);

}  // namespace s3re::game
