// Spells on goods ("god events", Volker\GodlyEvents.cpp, package S2):
// converting, creating and moving goods (spells 18..23 and 26..29). Called
// by CGameData::ExecuteSpell (0x5480b0, spells.cpp) through their
// addresses. HasManaForSpell (0x54b240) / PayForSpell (0x54b2b0) as for the
// other spells; areas from the ring table world+0x110a588 (the first
// g_spellRingCounts[spell] + 1 offsets, or g_spellRingCounts[spell] for ConvertGoods);
// g_spellMaxObjects[spell] is the most units moved.
//
// CGameData::SpellConvertGoods (0x00549bd0): (player, x, y) spells 18, 19,
//   20, 27 ("EventConvertGoods"), one per race (players[player].race 0..3;
//   other races: assert "bloedkopf", GodlyEvents.cpp line 1110, which
//   throws). DebugLog(max). Over the area (signed index, < area): on each
//   map tile (IsOnMap) with a pile (no building, amount > 0) of the race's
//   g_convertGoodsFrom good (Amazons also gems 28): up to 9 times while
//   units are left and fewer than max were converted: StealGoodFromPile;
//   if that worked, DropGoodNear(g_convertGoodsTo[race], 1, tile) and
//   SubtractPlayerCounter(owner of the pile's tile, good, 1), else
//   DebugLog("cannot steal good"). Then DebugLog(count) and two effects at
//   the tile (Make_543f70 0x5f, Make_543930 kind 12 0xd0031), both
//   started at g_gameTick + rand() % 8 (the C runtime's rand 0x61f802, not
//   the simulation RNG). Paid if any pile matched. ret 0xc.
//   Original bug (kept): an area tile off the map doesn't advance the loop
//   (0x549cd2 jumps past the increment), so casting it within the ring's
//   radius of the map edge loops forever.
// CGameData::SpellGodlyGoods (0x005499b0): (player, x, y) spells 21, 22,
//   23, 26 ("EventGodlyGoods"), one per race (assert line 1041 otherwise).
//   One Random() is thrown away; then 4 times: k = the first of the race's
//   8 cumulative chances g_godlyGoodsChance above Random() & 0xffff; amount
//   = (Random() & 0xffff) % ((max + 1) / 2) + max / 2 (max =
//   g_godlyGoodsMaxAmount, signed int arithmetic), at most 8;
//   DropGoodNear(g_godlyGoods[k], amount, x, y); two effects (Make_543930
//   kind 12 0xd0030, Make_543f70 0x62) at (x + rand() % 4 - 2, y + rand()
//   % 4 - 2), started at g_gameTick + rand() % 8 (rand calls in that
//   order: delay, x, y). Always paid. ret 0xc.
// CGameData::SpellGoodsBan (0x0054aa40): (player, x, y, settler) spell 28
//   ("EventGoodsBan"): DebugLog(max) first; over the area around the
//   settler's position, every pile (no building, amount > 0) of any owner
//   gives up to 9 units (while fewer than max moved): StealGoodFromPile,
//   DropGoodNear(good, 1, x, y), SubtractPlayerCounter(owner of the pile's
//   tile, good, 1), effect kind 9 at (x, y); failure: DebugLog("cannot
//   steal good (GoodsBan)"). Then DebugLog("ported: %u"). Paid if any pile
//   was found. ret 0x10.
// CGameData::SpellGoodsSummon (0x0054acd0): (player, x, y, settler) spell
//   29 ("EventGoodsSummon"): the reverse: piles on the caster's own tiles
//   (tile owner == player) around (x, y) are moved to the settler's
//   position (re-read per unit); the effects are at (x, y). Same logs, no
//   DebugLog before. ret 0x10.
// thiscall (ECX = world). EAX is not used by the callers.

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
#include "hooks.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __cdecl Crt_rand();  // msvc6/crt_random.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// spells/godly_events.cpp
// spells/godly_events.cpp
// economy/pile_goods_moves.cpp
// world/players.cpp
// map/map.cpp
// map/map.cpp
// environment/map_effects.cpp
layout::MapEffect* __fastcall MapEffect_Make_543930(layout::MapEffect* self, std::uint32_t, std::uint32_t a0, std::uint32_t a1,
                                       std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
layout::MapEffect* __fastcall MapEffect_Make_543f70(layout::MapEffect* self, std::uint32_t, std::uint32_t a0, std::uint32_t a1,
                                       std::uint32_t a2);  // environment/map_effects.cpp
// environment/map_effects.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file,
                                            std::int32_t line);  // framework/win32_errors.cpp

namespace {

using layout::MapEffect;
using layout::MapEffectTable;
using layout::MapOffset;
using layout::Pile;
using layout::Settler;
using layout::Tile;
using U = std::uint32_t;

constexpr std::uintptr_t kStealGoodFromPile = 0x00505c20;
constexpr std::uintptr_t kDropGoodNear = 0x005046b0;
constexpr std::uintptr_t kMakeMoving = 0x00543930;      // MapEffect::Make_543930
constexpr std::uintptr_t kMakeStationary = 0x00543f70;  // MapEffect::Make_543f70
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;
constexpr std::uintptr_t kCrtRand = 0x0061f802;  // the C runtime's rand(), not CGameData::Random
constexpr std::uintptr_t kCrtSrand = 0x0061f7f5;

using SrandFn = void(__cdecl*)(unsigned);

constexpr U kEffectKindSettler = 9;
constexpr U kEffectKindChange = 12;
constexpr U kEffectSettlerGraphics = 0xd0031;  // raw-ok: graphics (group << 16 | index), not an offset
constexpr U kEffectChangeGraphics = 0xd0030;   // raw-ok: graphics, not an offset
constexpr U kConvertSparkle = 0x5f;  // Make_543f70 graphics of ConvertGoods
constexpr U kGodlySparkle = 0x62;    // Make_543f70 graphics of GodlyGoods
constexpr int kEffectDelays = 8;     // rand() % 8 ticks
constexpr int kScatter = 4;          // GodlyGoods effects at x + rand() % 4 - 2
constexpr int kScatterShift = 2;

constexpr U kUnitsPerPile = 9;       // a pile gives at most 9 units (k <= 8)
constexpr U kGodlyDrops = 4;
constexpr std::int32_t kGodlyKinds = 8;
constexpr std::int32_t kGodlyMaxAmount = 8;
constexpr std::int32_t kConvertAssertLine = 0x456;  // 1110
constexpr std::int32_t kGodlyAssertLine = 0x411;    // 1041

bool HasMana(CGameData* world, U player, U spell) {
    return (world->HasManaForSpell(player, spell) & 0xff) != 0;
}

void Pay(CGameData* world, U player, U spell) {
    world->PayForSpell(player, spell);
}

U Random(CGameData* world) {
    return world->Random();
}

int CrtRand() {
    return static_cast<int>(S3RE_CALL(kCrtRand, msvc6::Crt_rand)());
}

void AddEffect(CGameData* world, const MapEffect& effect) {
    world->map_effects.Add(&effect);
}

// A moving map effect (Make_543930) at the screen position of (x, y);
// TileScreenY is called first, as in the original.
void SpawnMovingEffect(CGameData* world, U kind, U x, U y, U graphics, U tick) {
    const U sy = world->TileScreenY(x, y);
    const U sx = world->TileScreenX(x, y);
    MapEffect effect;
    S3RE_CALL(kMakeMoving, MapEffect_Make_543930)(&effect, tick, kind, sx, sy, x, y, graphics);
    AddEffect(world, effect);
}

void SpawnStationaryEffect(CGameData* world, U x, U y, U graphics, U tick) {
    const U sy = world->TileScreenY(x, y);
    const U sx = world->TileScreenX(x, y);
    MapEffect effect;
    S3RE_CALL(kMakeStationary, MapEffect_Make_543f70)(&effect, tick, sx, sy, graphics);
    AddEffect(world, effect);
}

// The race's spell of a per-race group, or asserts like the original
// (Win32::ThrowAssertmentFailed throws a C++ exception; it never returns).
bool SpellOfRace(std::int32_t race, const U (&spells)[4], std::int32_t assertLine, U& spell) {
    if (race < 0 || race > 3) {  // the original compares unsigned (ja)
        S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(texts::kGodlyEventsAssert.c_str(),
                                                                       texts::kGodlyEventsFile.c_str(), assertLine);
        return false;
    }
    spell = spells[race];
    return true;
}

// The pile on a tile that a goods spell may take from: not a building's,
// with units. 0 if none.
U PileOn(CGameData* world, U x, U y) {
    const Tile& tile = world->tiles[x][y];
    const U pile = tile.object_number;
    if (pile == 0 || (tile.flags & layout::kTileHasBuilding) != 0) {
        return 0;
    }
    return world->piles[pile].amount != 0 ? pile : 0;
}

// Takes one unit from the pile (StealGoodFromPile); true if that worked,
// with the unit's good (read before the call) in `good`.
bool StealUnit(CGameData* world, U pile, U& good) {
    good = Value(world->piles[pile].good);
    return (world->StealGoodFromPile(pile) & 0xff) != 0;
}

// The owner of the pile's tile loses the unit from its tallies.
void SubtractFromOwner(CGameData* world, U pile, U good) {
    const Pile& p = world->piles[pile];
    const U owner = world->tiles[p.x][p.y].owner;
    world->SubtractPlayerCounter(owner, good, 1);
}

}  // namespace

using Spell3Fn = U(__fastcall*)(CGameData* world, void* edx, U player, U x, U y);
using Spell4Fn = U(__fastcall*)(CGameData* world, void* edx, U player, U x, U y, U a4);

// Purpose: Spells 18, 19, 20 and 27 (one per race): turns the goods of one kind around a spot into a
// more valuable kind (e.g. Roman iron into gold).
void __fastcall CGameData_SpellConvertGoods(CGameData* world, void*, U player, U x, U y) {
    static constexpr U kSpells[4] = {Value(Spell::ConvertGoodsRoman), Value(Spell::ConvertGoodsEgyptian),
                                     Value(Spell::ConvertGoodsAsian), Value(Spell::ConvertGoodsAmazon)};
    const std::int32_t race = Value(world->players[player].race);
    U spell = 0;
    if (!SpellOfRace(race, kSpells, kConvertAssertLine, spell)) {
        return;
    }
    if (!HasMana(world, player, spell)) {
        return;
    }
    GameDebugLog(texts::kConvertGoodsMax, g_spellMaxObjects[spell]);
    bool done = false;
    U count = 0;
    std::int32_t i = 0;
    while (i < g_spellRingCounts[spell]) {
        if (count >= static_cast<U>(g_spellMaxObjects[spell])) {
            break;
        }
        const MapOffset& o = world->offsets[i];
        const U tx = o.dx + x;
        const U ty = o.dy + y;
        if (world->IsOnMap(tx, ty) == 0) {
            // Original bug (0x549cd2): i is not advanced, so this repeats
            // forever; kept for identical behaviour.
            continue;
        }
        const U pile = PileOn(world, tx, ty);
        const U kind = pile != 0 ? Value(world->piles[pile].good) : 0;
        const bool convertible =
            pile != 0 && (kind == static_cast<U>(g_convertGoodsFrom[race]) ||
                          (static_cast<Race>(race) == Race::Amazon && kind == Value(Good::Gems)));
        if (convertible) {
            done = true;
            for (U k = 0; count < static_cast<U>(g_spellMaxObjects[spell]); ) {
                if (world->piles[pile].amount == 0 || k >= kUnitsPerPile) {
                    break;
                }
                ++k;
                U good = 0;
                if (StealUnit(world, pile, good)) {
                    world->DropGoodNear(static_cast<U>(g_convertGoodsTo[race]), 1, tx, ty);
                    SubtractFromOwner(world, pile, good);
                    ++count;
                } else {
                    GameDebugLog(texts::kCannotStealGood);
                }
            }
            GameDebugLog(texts::kGoodStolenAndAdded, count);
            const U tick = g_gameTick + static_cast<U>(CrtRand() % kEffectDelays);
            SpawnStationaryEffect(world, tx, ty, kConvertSparkle, tick);
            SpawnMovingEffect(world, kEffectKindChange, tx, ty, kEffectSettlerGraphics, tick);
        }
        ++i;
    }
    if (done) {
        Pay(world, player, spell);
    }
}

// Purpose: Spells 21, 22, 23 and 26 (one per race): the gods drop four random heaps of goods at a spot.
void __fastcall CGameData_SpellGodlyGoods(CGameData* world, void*, U player, U x, U y) {
    static constexpr U kSpells[4] = {Value(Spell::GodlyGoodsRoman), Value(Spell::GodlyGoodsEgyptian),
                                     Value(Spell::GodlyGoodsAsian), Value(Spell::GodlyGoodsAmazon)};
    const std::int32_t race = Value(world->players[player].race);
    U spell = 0;
    if (!SpellOfRace(race, kSpells, kGodlyAssertLine, spell)) {
        return;
    }
    if (!HasMana(world, player, spell)) {
        return;
    }
    Random(world);  // 0x549a33: the first number is thrown away
    for (U n = 0; n < kGodlyDrops; ++n) {
        const auto chance = static_cast<std::int32_t>(Random(world) & 0xffff);
        std::int32_t k = 0;
        while (k < kGodlyKinds && chance >= g_godlyGoodsChance[race * kGodlyKinds + k]) {
            ++k;
        }
        // k stays below 8: the last chance of every race is 65536.
        const std::int32_t good = g_godlyGoods[race * kGodlyKinds + k];
        const std::int32_t most = g_godlyGoodsMaxAmount[race * kGodlyKinds + k];
        const auto roll = static_cast<std::int32_t>(Random(world) & 0xffff);
        std::int32_t amount = roll % ((most + 1) / 2) + most / 2;
        if (amount > kGodlyMaxAmount) {
            amount = kGodlyMaxAmount;
        }
        world->DropGoodNear(static_cast<U>(good), static_cast<U>(amount), x, y);
        const int delay = CrtRand() % kEffectDelays;
        const U ex = x + static_cast<U>(CrtRand() % kScatter - kScatterShift);
        const U ey = y + static_cast<U>(CrtRand() % kScatter - kScatterShift);
        const U tick = g_gameTick + static_cast<U>(delay);
        SpawnMovingEffect(world, kEffectKindChange, ex, ey, kEffectChangeGraphics, tick);
        SpawnStationaryEffect(world, ex, ey, kGodlySparkle, tick);
    }
    Pay(world, player, spell);
}

namespace {

// Spells 28 and 29 (0x54ab44..0x54ac6f / 0x54adb3..0x54aefc): moves up to 9
// units of the pile, each dropped where `drop` says (read per unit), with an
// effect at (x, y). Stops at the spell's limit.
template <typename Drop>
void MovePileUnits(CGameData* world, U pile, U spell, U& count, U x, U y, Drop drop) {
    if (count >= static_cast<U>(g_spellMaxObjects[spell])) {
        return;
    }
    U k = 0;
    do {
        if (world->piles[pile].amount == 0 || k >= kUnitsPerPile) {
            return;
        }
        ++k;
        U good = 0;
        if (StealUnit(world, pile, good)) {
            U toX = 0;
            U toY = 0;
            drop(toX, toY);
            world->DropGoodNear(good, 1, toX, toY);
            SubtractFromOwner(world, pile, good);
            ++count;
            SpawnMovingEffect(world, kEffectKindSettler, x, y, kEffectSettlerGraphics, g_gameTick);
        } else {
            GameDebugLog(texts::kCannotStealGoodBan);
        }
    } while (count < static_cast<U>(g_spellMaxObjects[spell]));
}

}  // namespace

// Purpose: Spell 28 (Amazon): carries off the goods lying around a (probably enemy) settler to a spot.
void __fastcall CGameData_SpellGoodsBan(CGameData* world, void*, U player, U x, U y, U settler) {
    constexpr U kSpell = Value(Spell::GoodsBan);
    GameDebugLog(texts::kGoodsBanMax, g_spellMaxObjects[kSpell]);
    if (!HasMana(world, player, kSpell)) {
        return;
    }
    bool done = false;
    U count = 0;
    for (U i = 0; i <= static_cast<U>(g_spellRingCounts[kSpell]); ++i) {
        if (count >= static_cast<U>(g_spellMaxObjects[kSpell])) {
            break;
        }
        const MapOffset& o = world->offsets[i];
        const Settler& centre = world->settlers[settler];
        const U tx = centre.x + o.dx;
        const U ty = centre.y + o.dy;
        if (world->IsOnMap(tx, ty) == 0) {
            continue;
        }
        const U pile = PileOn(world, tx, ty);
        if (pile == 0) {
            continue;
        }
        done = true;
        MovePileUnits(world, pile, kSpell, count, x, y, [&](U& toX, U& toY) {
            toX = x;
            toY = y;
        });
    }
    GameDebugLog(texts::kGoodsPorted, count);
    if (done) {
        Pay(world, player, kSpell);
    }
}

// Purpose: Spell 29 (Amazon): fetches the caster's goods lying around a spot to one of its settlers.
void __fastcall CGameData_SpellGoodsSummon(CGameData* world, void*, U player, U x, U y, U settler) {
    constexpr U kSpell = Value(Spell::GoodsSummon);
    if (!HasMana(world, player, kSpell)) {
        return;
    }
    bool done = false;
    U count = 0;
    for (U i = 0; i <= static_cast<U>(g_spellRingCounts[kSpell]); ++i) {
        if (count >= static_cast<U>(g_spellMaxObjects[kSpell])) {
            break;
        }
        const MapOffset& o = world->offsets[i];
        const U tx = o.dx + x;
        const U ty = o.dy + y;
        if (world->IsOnMap(tx, ty) == 0) {
            continue;
        }
        const U pile = PileOn(world, tx, ty);
        if (pile == 0 || world->tiles[tx][ty].owner != player) {
            continue;
        }
        done = true;
        MovePileUnits(world, pile, kSpell, count, x, y, [&](U& toX, U& toY) {
            const Settler& target = world->settlers[settler];  // re-read per unit (0x54ae31)
            toX = target.x;
            toY = target.y;
        });
    }
    GameDebugLog(texts::kGoodsPorted, count);
    if (done) {
        Pay(world, player, kSpell);
    }
}

S3RE_HOOK(0x00549bd0, CGameData_SpellConvertGoods, decltype(&CGameData_SpellConvertGoods), Original_CGameData_SpellConvertGoods,
          CGameData_SpellConvertGoods);
S3RE_HOOK(0x005499b0, CGameData_SpellGodlyGoods, decltype(&CGameData_SpellGodlyGoods), Original_CGameData_SpellGodlyGoods,
          CGameData_SpellGodlyGoods);
S3RE_HOOK(0x0054aa40, CGameData_SpellGoodsBan, decltype(&CGameData_SpellGoodsBan), Original_CGameData_SpellGoodsBan, CGameData_SpellGoodsBan);
S3RE_HOOK(0x0054acd0, CGameData_SpellGoodsSummon, decltype(&CGameData_SpellGoodsSummon), Original_CGameData_SpellGoodsSummon,
          CGameData_SpellGoodsSummon);

}  // namespace s3re::game
