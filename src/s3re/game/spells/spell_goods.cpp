// Spells on goods: converting, creating and moving goods (spells 18..23 and 26..29). The area are the first
// g_spellRingCounts[spell] + 1 offsets around a tile (g_spellRingCounts[spell] for ConvertGoods); g_spellMaxObjects[spell]
// is the most units moved. Each pile gives up to 9 units; stealing one can fail (StealGoodFromPile).
//
// Random numbers: the effects' delays and places use the C runtime's rand, not the simulation's generator. GodlyGoods throws
// one Random() away first.
//
// Original bug, kept: in ConvertGoods an area tile off the map doesn't advance the loop, so casting it within the ring's
// radius of the map edge loops forever.

#include "game/environment/map_effects.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/races.h"
#include "game/enums/goods.h"
#include "game/enums/spells.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/world.h"
#include "msvc6/random.h"
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using layout::MapEffect;
using layout::MapOffset;
using layout::Pile;
using layout::Settler;
using layout::Tile;

constexpr std::uint32_t kEffectSettlerTicks = 9;
constexpr std::uint32_t kEffectChangeTicks = 12;
constexpr std::uint32_t kEffectSettlerGraphics = 0xd0031;  // raw-ok: graphics (group << 16 | index), not an offset
constexpr std::uint32_t kEffectChangeGraphics = 0xd0030;   // raw-ok: graphics, not an offset
constexpr std::uint32_t kConvertSound = 0x5f;              // ConvertGoods
constexpr std::uint32_t kGodlySound = 0x62;                // GodlyGoods
constexpr int kEffectDelays = 8;                           // rand() % 8 ticks
constexpr int kScatter = 4;                                // GodlyGoods effects at x + rand() % 4 - 2
constexpr int kScatterShift = 2;

constexpr std::uint32_t kUnitsPerPile = 9;  // a pile gives at most 9 units (k <= 8)
constexpr std::uint32_t kGodlyDrops = 4;
constexpr std::int32_t kGodlyKinds = 8;
constexpr std::int32_t kGodlyMaxAmount = 8;
constexpr std::int32_t kConvertAssertLine = 0x456;  // 1110
constexpr std::int32_t kGodlyAssertLine = 0x411;    // 1041

int CrtRand() { return static_cast<int>(msvc6::Rand()); }

// The race's spell of a per-race group. An unknown race is an exception, as in the original.
std::uint32_t SpellOfRace(std::int32_t race, const std::uint32_t (&spells)[4], std::int32_t assertLine) {
    if (race < 0 || race > 3) {
        Win32_ThrowAssertmentFailed(texts::kGodlyEventsAssert.c_str(), texts::kGodlyEventsFile.c_str(), assertLine);
    }
    return spells[race];
}

// The pile on a tile that a goods spell may take from: not a building's,
// with units. 0 if none.
std::uint32_t PileOn(CGameData* world, std::uint32_t x, std::uint32_t y) {
    const Tile& tile = world->tiles[x][y];
    const std::uint32_t pile = tile.object_number;
    if (pile == 0 || (tile.flags & layout::kTileHasBuilding) != 0) {
        return 0;
    }
    return world->piles[pile].amount != 0 ? pile : 0;
}

// Takes one unit from the pile (StealGoodFromPile); true if that worked,
// with the unit's good (read before the call) in `good`.
bool StealUnit(CGameData* world, std::uint32_t pile, std::uint32_t& good) {
    good = Value(world->piles[pile].good);
    return world->StealGoodFromPile(pile);
}

// The owner of the pile's tile loses the unit from its tallies.
void SubtractFromOwner(CGameData* world, std::uint32_t pile, std::uint32_t good) {
    const Pile& p = world->piles[pile];
    const std::uint32_t owner = world->tiles[p.x][p.y].owner;
    world->SubtractPlayerCounter(owner, good, 1);
}

}  // namespace

// 0x549bd0: Spells 18, 19, 20 and 27 (one per race): turns the goods of one kind around a spot into a more valuable
// kind (e.g. Roman iron into gold).
void CGameData::SpellConvertGoods(std::uint32_t player, std::uint32_t x, std::uint32_t y) {
    static constexpr std::uint32_t kSpells[4] = {Value(Spell::ConvertGoodsRoman), Value(Spell::ConvertGoodsEgyptian),
                                                 Value(Spell::ConvertGoodsAsian), Value(Spell::ConvertGoodsAmazon)};
    const std::int32_t race = Value(players[player].race);
    const std::uint32_t spell = SpellOfRace(race, kSpells, kConvertAssertLine);
    if (!HasManaForSpell(player, spell)) {
        return;
    }
    DebugLog(texts::kConvertGoodsMax, g_spellMaxObjects[spell]);
    bool done = false;
    std::uint32_t count = 0;
    std::int32_t i = 0;
    while (i < g_spellRingCounts[spell]) {
        if (count >= static_cast<std::uint32_t>(g_spellMaxObjects[spell])) {
            break;
        }
        const MapOffset& o = offsets[i];
        const std::uint32_t tx = o.dx + x;
        const std::uint32_t ty = o.dy + y;
        if (!IsOnMap(tx, ty)) {
            // Original bug: i is not advanced, so this repeats forever; kept for identical behaviour.
            continue;
        }
        const std::uint32_t pile = PileOn(this, tx, ty);
        const std::uint32_t kind = pile != 0 ? Value(piles[pile].good) : 0;
        const bool convertible = pile != 0 && (kind == static_cast<std::uint32_t>(g_convertGoodsFrom[race]) ||
                                               (static_cast<Race>(race) == Race::Amazon && kind == Value(Good::Gems)));
        if (convertible) {
            done = true;
            for (std::uint32_t k = 0; count < static_cast<std::uint32_t>(g_spellMaxObjects[spell]);) {
                if (piles[pile].amount == 0 || k >= kUnitsPerPile) {
                    break;
                }
                ++k;
                std::uint32_t good = 0;
                if (StealUnit(this, pile, good)) {
                    DropGoodNear(static_cast<std::uint32_t>(g_convertGoodsTo[race]), 1, tx, ty);
                    SubtractFromOwner(this, pile, good);
                    ++count;
                } else {
                    DebugLog(texts::kCannotStealGood);
                }
            }
            DebugLog(texts::kGoodStolenAndAdded, count);
            const std::uint32_t tick = g_gameTick + static_cast<std::uint32_t>(CrtRand() % kEffectDelays);
            PlaySoundAt(this, tick, tx, ty, kConvertSound);
            ShowPicture(this, tick, kEffectChangeTicks, tx, ty, kEffectSettlerGraphics);
        }
        ++i;
    }
    if (done) {
        this->PayForSpell(player, spell);
    }
}

// 0x5499b0: Spells 21, 22, 23 and 26 (one per race): the gods drop four random heaps of goods at a spot.
void CGameData::SpellGodlyGoods(std::uint32_t player, std::uint32_t x, std::uint32_t y) {
    static constexpr std::uint32_t kSpells[4] = {Value(Spell::GodlyGoodsRoman), Value(Spell::GodlyGoodsEgyptian),
                                                 Value(Spell::GodlyGoodsAsian), Value(Spell::GodlyGoodsAmazon)};
    const std::int32_t race = Value(players[player].race);
    const std::uint32_t spell = SpellOfRace(race, kSpells, kGodlyAssertLine);
    if (!HasManaForSpell(player, spell)) {
        return;
    }
    Random();  // 0x549a33: the first number is thrown away
    for (std::uint32_t n = 0; n < kGodlyDrops; ++n) {
        const auto chance = static_cast<std::int32_t>(Random() & 0xffff);
        std::int32_t k = 0;
        while (k < kGodlyKinds && chance >= g_godlyGoodsChance[race * kGodlyKinds + k]) {
            ++k;
        }
        // k stays below 8: the last chance of every race is 65536.
        const std::int32_t good = g_godlyGoods[race * kGodlyKinds + k];
        const std::int32_t most = g_godlyGoodsMaxAmount[race * kGodlyKinds + k];
        const auto roll = static_cast<std::int32_t>(Random() & 0xffff);
        std::int32_t amount = roll % ((most + 1) / 2) + most / 2;
        if (amount > kGodlyMaxAmount) {
            amount = kGodlyMaxAmount;
        }
        DropGoodNear(static_cast<std::uint32_t>(good), static_cast<std::uint32_t>(amount), x, y);
        const int delay = CrtRand() % kEffectDelays;
        const std::uint32_t ex = x + static_cast<std::uint32_t>(CrtRand() % kScatter - kScatterShift);
        const std::uint32_t ey = y + static_cast<std::uint32_t>(CrtRand() % kScatter - kScatterShift);
        const std::uint32_t tick = g_gameTick + static_cast<std::uint32_t>(delay);
        ShowPicture(this, tick, kEffectChangeTicks, ex, ey, kEffectChangeGraphics);
        PlaySoundAt(this, tick, ex, ey, kGodlySound);
    }
    this->PayForSpell(player, spell);
}

namespace {

// Spells 28 and 29: moves up to 9 units of the pile, each dropped at (toX, toY), with an effect at (x, y). Stops at the spell's limit.
void MovePileUnits(CGameData* world, std::uint32_t pile, std::uint32_t spell, std::uint32_t& count, std::uint32_t x,
                   std::uint32_t y, std::uint32_t toX, std::uint32_t toY) {
    if (count >= static_cast<std::uint32_t>(g_spellMaxObjects[spell])) {
        return;
    }
    std::uint32_t k = 0;
    do {
        if (world->piles[pile].amount == 0 || k >= kUnitsPerPile) {
            return;
        }
        ++k;
        std::uint32_t good = 0;
        if (StealUnit(world, pile, good)) {
            world->DropGoodNear(good, 1, toX, toY);
            SubtractFromOwner(world, pile, good);
            ++count;
            ShowPicture(world, g_gameTick, kEffectSettlerTicks, x, y, kEffectSettlerGraphics);
        } else {
            DebugLog(texts::kCannotStealGoodBan);
        }
    } while (count < static_cast<std::uint32_t>(g_spellMaxObjects[spell]));
}

}  // namespace

// 0x54aa40: Spell 28 (Amazon): carries off the goods lying around a (probably enemy) settler to a spot.
void CGameData::SpellGoodsBan(std::uint32_t player, std::uint32_t x, std::uint32_t y, std::uint32_t settler) {
    constexpr std::uint32_t kSpell = Value(Spell::GoodsBan);
    DebugLog(texts::kGoodsBanMax, g_spellMaxObjects[kSpell]);
    if (!HasManaForSpell(player, kSpell)) {
        return;
    }
    bool done = false;
    std::uint32_t count = 0;
    for (std::uint32_t i = 0; i <= static_cast<std::uint32_t>(g_spellRingCounts[kSpell]); ++i) {
        if (count >= static_cast<std::uint32_t>(g_spellMaxObjects[kSpell])) {
            break;
        }
        const MapOffset& o = offsets[i];
        const Settler& centre = settlers[settler];
        const std::uint32_t tx = centre.x + o.dx;
        const std::uint32_t ty = centre.y + o.dy;
        if (!IsOnMap(tx, ty)) {
            continue;
        }
        const std::uint32_t pile = PileOn(this, tx, ty);
        if (pile == 0) {
            continue;
        }
        done = true;
        MovePileUnits(this, pile, kSpell, count, x, y, x, y);
    }
    DebugLog(texts::kGoodsPorted, count);
    if (done) {
        this->PayForSpell(player, kSpell);
    }
}

// 0x54acd0: Spell 29 (Amazon): fetches the caster's goods lying around a spot to one of its settlers.
void CGameData::SpellGoodsSummon(std::uint32_t player, std::uint32_t x, std::uint32_t y, std::uint32_t settler) {
    constexpr std::uint32_t kSpell = Value(Spell::GoodsSummon);
    if (!HasManaForSpell(player, kSpell)) {
        return;
    }
    bool done = false;
    std::uint32_t count = 0;
    for (std::uint32_t i = 0; i <= static_cast<std::uint32_t>(g_spellRingCounts[kSpell]); ++i) {
        if (count >= static_cast<std::uint32_t>(g_spellMaxObjects[kSpell])) {
            break;
        }
        const MapOffset& o = offsets[i];
        const std::uint32_t tx = o.dx + x;
        const std::uint32_t ty = o.dy + y;
        if (!IsOnMap(tx, ty)) {
            continue;
        }
        const std::uint32_t pile = PileOn(this, tx, ty);
        if (pile == 0 || tiles[tx][ty].owner != player) {
            continue;
        }
        done = true;
        MovePileUnits(this, pile, kSpell, count, x, y, settlers[settler].x, settlers[settler].y);
    }
    DebugLog(texts::kGoodsPorted, count);
    if (done) {
        this->PayForSpell(player, kSpell);
    }
}

S3RE_METHOD(0x00549bd0, CGameData::SpellConvertGoods);
S3RE_METHOD(0x005499b0, CGameData::SpellGodlyGoods);
S3RE_METHOD(0x0054aa40, CGameData::SpellGoodsBan);
S3RE_METHOD(0x0054acd0, CGameData::SpellGoodsSummon);

}  // namespace s3re::game
