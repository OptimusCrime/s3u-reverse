// Spells on settlers ("god events", Volker\GodlyEvents.cpp, package S2):
// the spells 10..17, 24 and 25 that mark, convert, move or change soldiers
// and other units, and their two helpers. Called by CGameData::ExecuteSpell
// (0x5480b0, spells.cpp) through their addresses. Each spell checks
// HasManaForSpell (0x54b240) and pays with PayForSpell (0x54b2b0) when it
// affected anything. The area is the first g_spellRingCounts[spell] offsets of
// the ring table world+0x110a588 around a point; at most
// g_spellMaxObjects[spell] settlers are affected. The visual effect per
// settler is a map effect (Make_543930 kind 9 or 12 + MapEffects::Add)
// at the tile's screen position (TileScreenX/Y), started at g_gameTick
// (EDX of the make function).
//
// CGameData::IsSpellTarget (0x0054af60): (settler) -> EAX 1 if the
//   settler's type is a soldier (5, 8, 15, 30..35), geologist (22), thief
//   (23), mage (36) or pioneer (40) and its job is one of 0 (new), 0x35
//   (walking), 0x37 (idle), 0x8e, 0xb0, 0xd4/0xd5 (geologist work),
//   0x12e/0x12f (pioneer work); else 0. ret 4.
// CGameData::ReleaseSpellTarget (0x0054b000): (settler) lets go of what the
//   settler was doing before a spell changes it: geologists and pioneers
//   (types 22, 40) with a work target (+0x1c != 0xffff) unclaim their tile
//   (flag 2: the target tile for job 0x35, their own tile for jobs
//   0xd4/0xd5/0x12e/0x12f); jobs 0, 0x37, 0x8e, 0xd4, 0xd5, 0x12e, 0x12f get
//   counter 1; geologists and pioneers get +0x1c = 0xffff (dword) and +0x20
//   = 0xffff; a walking or idle unit (jobs 0x35, 0x37, 0x8e, 0xb0) of the
//   IsSpellTarget types leaves its player's idle list (prev/next +0x12/
//   +0x10, list head players[owner].settler_lists[type]). EAX = world +
//   settler * 64 (unused). ret 4.
// CGameData::SpellMarkSoldiers (0x00549f40): (player, x, y, spell) spells
//   10, 12, 16, 17, 24, 25: DebugLog("GOD: EventChangeSettler ..."); per
//   spell (jump table 0x54a1ac/0x54a1c8) a settler flag bit, enemy or own
//   team and a duration index: 10 bit 1 enemies, 12 bit 2 own, 17 bit 4 own,
//   16 bit 8 own, 24 bit 0x80 enemies, 25 bit 0x10 own (soldier.cpp: 1
//   halves the damage, 2 doubles it, 4 the strong hit, 8 three quarters).
//   Soldiers (class 1..9) on the area tiles (signed bounds checks) of the
//   chosen side get the bit, and a timed event (AddTimer type
//   3: settler, mask ~bit) takes it back after g_soldierSpellTicks[index]
//   ticks. Other spells: never passed (only caller ExecuteSpell). ret 0x10.
// CGameData::SpellConvertSettlers (0x0054a370): (player, x, y) spell 11:
//   spell targets of other teams around (x, y) are released, change owner
//   to the player and race to the player's race, lose their job
//   (ClearSettlerJob). In campaign mission 67, every converted Amazon
//   (race 3) adds (count + 1) & 0xfff to the player's +0x134. ret 0xc.
// CGameData::SpellTeleportEnemies (0x0054a7c0): (player, x, y, settler)
//   spell 13: spell targets around the given settler whose team differs
//   from that settler's owner's are moved to (x, y) (PlaceSettlerNear;
//   effects at the old and the new place, the second 5 ticks later). ret 0x10.
// CGameData::SpellGatherUnits (0x0054a540): (player, x, y, settler) spell
//   14: spell targets around (x, y) of the same team as the given
//   settler's owner are moved to that settler (as spell 13). ret 0x10.
// CGameData::SpellDisarmBowmen (0x0054a1e0): (player, x, y) spell 15:
//   enemy bowmen (types 8, 30, 33) that are spell targets around (x, y)
//   become type 40 (pioneers, effect kind 12). ret 0xc.
// Spells 11, 13, 14, 15 loop over offsets 0..area inclusive (unsigned) and
// check the map bounds unsigned; spell 10's group loops 0..area-1, signed.
// thiscall (ECX = world). The handlers' EAX is not used (ExecuteSpell's
// caller overwrites it).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/races.h"
#include "game/enums/settler_types.h"
#include "game/enums/spells.h"
#include "game/enums/job_ids.h"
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
// settlers/settler_records.cpp
// spells/godly_events.cpp
// spells/godly_events.cpp
// map/map.cpp
// map/map.cpp
// environment/map_effects.cpp
layout::MapEffect* __fastcall MapEffect_Make_543930(layout::MapEffect* self, std::uint32_t, std::uint32_t a0, std::uint32_t a1,
                                       std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
// environment/map_effects.cpp

namespace {

using layout::MapEffect;
using layout::MapEffectTable;
using layout::MapOffset;
using layout::Settler;
using layout::Tile;
using U = std::uint32_t;

constexpr std::uintptr_t kMakeEffect = 0x00543930;  // MapEffect::Make_543930

// Timed event type 3 (UpdateEnvironment): settler flags &= mask when due.
constexpr U kTimedEventSettlerFlags = 3;
// Map effects (kind, graphics) of the spells.
constexpr U kEffectKindSettler = 9;
constexpr U kEffectKindChange = 12;
constexpr U kEffectSettlerGraphics = 0xd0031;  // raw-ok: graphics (group << 16 | index), not an offset
constexpr U kEffectChangeGraphics = 0xd0030;   // raw-ok: graphics, not an offset
constexpr U kArrivalDelay = 5;  // the effect at the new place starts 5 ticks later

constexpr std::int32_t kCampaignConvertMission = 67;  // counts converted Amazons
constexpr U kConvertCountMask = 0xfff;

// Tile::flags bit 2: a geologist's or pioneer's claimed tile.
constexpr std::uint8_t kTileClaimed = layout::kTileFlag02;
// Settler::saved_animation of geologists and pioneers: no work target.
constexpr std::uint32_t kNoWorkTarget = 0xffff;

constexpr std::int32_t kSoldierClassFirst = 1;
constexpr std::int32_t kSoldierClassLast = 9;

bool HasMana(CGameData* world, U player, U spell) {
    return (world->HasManaForSpell(player, spell) & 0xff) != 0;
}

void Pay(CGameData* world, U player, U spell) {
    world->PayForSpell(player, spell);
}

Tile& TileAt(CGameData* world, U x, U y) {
    return world->tiles[x][y];
}

std::int32_t TeamOf(CGameData* world, U player) {
    return world->players[player].team;
}

// One map effect (Make_543930 + Add) at the screen position of (x, y);
// TileScreenY is called first, as in the original.
void SpawnEffect(CGameData* world, U kind, U x, U y, U graphics, U tick) {
    const U sy = world->TileScreenY(x, y);
    const U sx = world->TileScreenX(x, y);
    MapEffect effect;
    S3RE_CALL(kMakeEffect, MapEffect_Make_543930)(&effect, tick, kind, sx, sy, x, y, graphics);
    world->map_effects.Add(&effect);
}

bool IsSpellTargetType(SettlerType type) {
    using T = SettlerType;
    switch (type) {
    case T::Swordsman1: case T::Bowman1: case T::Pikeman1: case T::Swordsman3: case T::Bowman2:
    case T::Pikeman2: case T::Pikeman3: case T::Bowman3: case T::Swordsman2: case T::Geologist:
    case T::Pioneer: case T::Thief: case T::Mage:
        return true;
    default:
        return false;
    }
}

bool HasWorkTarget(SettlerType type) {
    return type == SettlerType::Pioneer || type == SettlerType::Geologist;
}

bool IsGeologistWork(SettlerJob job) {
    return job == SettlerJob::GeologistWork || job == SettlerJob::GeologistDone;
}

bool IsPioneerWork(SettlerJob job) {
    return job == SettlerJob::PioneerWork || job == SettlerJob::PioneerDone;
}

// The jobs of units standing or walking around (not inside a building).
bool IsIdleUnitJob(SettlerJob job) {
    return job == SettlerJob::UnitIdle || job == SettlerJob::UnitWalk ||
           job == SettlerJob::UnitWalkCountdown || job == SettlerJob::UnitFighting;
}

}  // namespace

using Spell3Fn = U(__fastcall*)(CGameData* world, void* edx, U player, U x, U y);
using Spell4Fn = U(__fastcall*)(CGameData* world, void* edx, U player, U x, U y, U a4);

// Purpose: Tells whether a spell can change a settler: soldiers and special units that are standing,
// walking or at their own work outside buildings.
U __fastcall CGameData_IsSpellTarget(CGameData* world, void*, U settler) {
    const Settler& s = world->settlers[settler];
    if (!IsSpellTargetType(s.art)) {
        return 0;
    }
    const SettlerJob job = s.job;
    return job == SettlerJob::GeologistWork || job == SettlerJob::GeologistDone ||
                   job == SettlerJob::PioneerWork || job == SettlerJob::PioneerDone ||
                   job == SettlerJob::New || job == SettlerJob::UnitIdle || job == SettlerJob::UnitWalk ||
                   job == SettlerJob::UnitFighting || job == SettlerJob::UnitWalkCountdown
               ? 1
               : 0;
}

// Purpose: Makes a settler drop what it was doing (claimed tiles, its place in the idle list) before a
// spell takes it over or changes it.
void __fastcall CGameData_ReleaseSpellTarget(CGameData* world, void*, U settler) {
    Settler& s = world->settlers[settler];
    // 0x54b00f: a geologist's or pioneer's claimed tile.
    if (HasWorkTarget(s.art) && s.saved_animation != kNoWorkTarget) {
        if (s.job == SettlerJob::UnitWalk) {
            TileAt(world, s.target_x, s.target_y).flags &= static_cast<std::uint8_t>(~kTileClaimed);
        }
        if (IsPioneerWork(s.job)) {
            TileAt(world, s.x, s.y).flags &= static_cast<std::uint8_t>(~kTileClaimed);
        }
        if (IsGeologistWork(s.job)) {
            TileAt(world, s.x, s.y).flags &= static_cast<std::uint8_t>(~kTileClaimed);
        }
    }
    // 0x54b0f7: the job continues at once.
    const SettlerJob job = s.job;
    if (IsGeologistWork(job) || IsPioneerWork(job) || job == SettlerJob::New || job == SettlerJob::UnitIdle ||
        job == SettlerJob::UnitFighting) {
        s.counter = 1;
    }
    if (HasWorkTarget(s.art)) {
        s.saved_animation = kNoWorkTarget;
        s.saved_counter = 0xffff;
    }
    // 0x54b15e: out of the player's list of units of its type.
    if (IsIdleUnitJob(s.job) && IsSpellTargetType(s.art)) {
        if (s.prev != 0) {
            world->settlers[s.prev].next = s.next;
        } else {
            world->players[s.owner].settler_lists[Value(s.art)] = s.next;
        }
        if (s.next != 0) {
            world->settlers[s.next].prev = s.prev;
        }
    }
}

// Purpose: Spells 10, 12, 16, 17, 24 and 25: for a while, strengthens the caster's soldiers or weakens
// the enemy's around a spot (a settler flag that the fight code reads).
void __fastcall CGameData_SpellMarkSoldiers(CGameData* world, void*, U player, std::int32_t x, std::int32_t y,
                                         U spell) {
    GameDebugLog(texts::kChangeSettler, player, x, y, spell);
    struct Mark {
        std::uint8_t bit;
        bool ownTeam;
        U ticksIndex;  // into g_soldierSpellTicks
    };
    Mark mark{};
    switch (static_cast<Spell>(spell)) {
    case Spell::Spell10: mark = {layout::kSettlerHalfDamage, false, 0}; break;
    case Spell::Spell12: mark = {layout::kSettlerDoubleDamage, true, 1}; break;
    case Spell::Spell17: mark = {layout::kSettlerStrongHit, true, 2}; break;
    case Spell::Spell16: mark = {layout::kSettlerThreeQuarters, true, 3}; break;
    case Spell::Spell24: mark = {layout::kSettlerSpell24, false, 4}; break;
    case Spell::Spell25: mark = {layout::kSettlerSpotted, true, 5}; break;
    default:
        // 0x54a00a: never reached (ExecuteSpell passes only these six);
        // the original would go on with an uninitialized duration index.
        return;
    }
    if (!HasMana(world, player, spell)) {
        return;
    }
    bool done = false;
    std::int32_t count = 0;
    for (std::int32_t i = 0; i < g_spellRingCounts[spell]; ++i) {
        if (count >= g_spellMaxObjects[spell]) {
            break;
        }
        const MapOffset& o = world->offsets[i];
        const std::int32_t tx = o.dx + x;
        const std::int32_t ty = o.dy + y;
        const auto size = static_cast<std::int32_t>(world->map_size);
        if (tx < 0 || tx >= size || ty < 0 || ty >= size) {
            continue;
        }
        const U number = world->tiles[tx][ty].settler;
        if (number == 0) {
            continue;
        }
        Settler& s = world->settlers[number];
        const std::int32_t typeClass = g_settlerTypeClass[Value(s.art)];
        if (typeClass < kSoldierClassFirst || typeClass > kSoldierClassLast) {
            continue;
        }
        const bool sameTeam = TeamOf(world, s.owner) == TeamOf(world, player);
        if (sameTeam != mark.ownTeam) {
            continue;
        }
        s.flags |= mark.bit;
        done = true;
        const auto ticks = static_cast<U>(g_soldierSpellTicks[mark.ticksIndex]);
        world->AddTimer(kTimedEventSettlerFlags, ticks, number, ~U{mark.bit}, 0, 0, 0, 0, 0, 0);
        ++count;
    }
    if (done) {
        Pay(world, player, spell);
    }
}

// Purpose: Spell 11 (Roman): converts enemy soldiers and units around a spot to the caster's side.
void __fastcall CGameData_SpellConvertSettlers(CGameData* world, void*, U player, U x, U y) {
    constexpr U kSpell = Value(Spell::Spell11);
    if (!HasMana(world, player, kSpell)) {
        return;
    }
    bool done = false;
    std::int32_t count = 0;
    // Offsets 0..area inclusive, as the original (unsigned jbe at 0x54a511).
    for (U i = 0; i <= static_cast<U>(g_spellRingCounts[kSpell]); ++i) {
        if (count >= g_spellMaxObjects[kSpell]) {
            break;
        }
        const MapOffset& o = world->offsets[i];
        const U tx = o.dx + x;
        const U ty = o.dy + y;
        if (tx >= world->map_size || ty >= world->map_size) {
            continue;
        }
        const U number = world->tiles[tx][ty].settler;
        if (number == 0 || world->IsSpellTarget(number) == 0) {
            continue;
        }
        Settler& s = world->settlers[number];
        layout::Player& caster = world->players[player];
        if (caster.team == TeamOf(world, s.owner)) {
            continue;
        }
        world->ReleaseSpellTarget(number);
        s.owner = static_cast<std::uint8_t>(player);
        if (g_campaignMission == kCampaignConvertMission && s.race == Race::Amazon) {
            // mission_state (+0x134, read by CheckGameEnd 0x511c50), 32-bit wrapping add.
            const U added = (static_cast<U>(count) + 1) & kConvertCountMask;
            caster.mission_state = static_cast<std::int32_t>(static_cast<U>(caster.mission_state) + added);
        }
        s.race = caster.race;
        world->ClearSettlerJob(number);
        done = true;
        SpawnEffect(world, kEffectKindSettler, tx, ty, kEffectSettlerGraphics, g_gameTick);
        ++count;
    }
    if (done) {
        Pay(world, player, kSpell);
    }
}

namespace {

// Spells 13 and 14 (0x54a8b8..0x54a9ef / 0x54a635..0x54a76c): moves the
// settler `number` to (toX, toY) read by `destination` after the first
// effect, with an effect where it leaves and one where it arrives.
template <typename Destination>
void MoveSpellTarget(CGameData* world, U number, Destination destination) {
    world->ReleaseSpellTarget(number);
    Settler& s = world->settlers[number];
    TileAt(world, s.x, s.y).settler = 0;
    SpawnEffect(world, kEffectKindSettler, s.x, s.y, kEffectSettlerGraphics, g_gameTick);
    U toX = 0;
    U toY = 0;
    destination(toX, toY);
    world->PlaceSettlerNear(number, toX, toY);
    TileAt(world, s.x, s.y).settler = static_cast<std::uint16_t>(number);
    SpawnEffect(world, kEffectKindSettler, s.x, s.y, kEffectSettlerGraphics, g_gameTick + kArrivalDelay);
    world->ClearSettlerJob(number);
}

}  // namespace

// Purpose: Spell 13 (Egyptian): pulls the enemy units standing around one of the caster's settlers
// over to a chosen spot.
void __fastcall CGameData_SpellTeleportEnemies(CGameData* world, void*, U player, U x, U y, U centreSettler) {
    constexpr U kSpell = Value(Spell::Spell13);
    if (!HasMana(world, player, kSpell)) {
        return;
    }
    bool done = false;
    std::int32_t count = 0;
    for (U i = 0; i <= static_cast<U>(g_spellRingCounts[kSpell]); ++i) {
        if (count >= g_spellMaxObjects[kSpell]) {
            break;
        }
        const MapOffset& o = world->offsets[i];
        const Settler& centre = world->settlers[centreSettler];  // re-read every step, as the original
        const U tx = centre.x + o.dx;
        const U ty = centre.y + o.dy;
        if (tx >= world->map_size || ty >= world->map_size) {
            continue;
        }
        const U number = world->tiles[tx][ty].settler;
        if (number == 0 || world->IsSpellTarget(number) == 0) {
            continue;
        }
        if (TeamOf(world, centre.owner) == TeamOf(world, world->settlers[number].owner)) {
            continue;
        }
        MoveSpellTarget(world, number, [&](U& toX, U& toY) {
            toX = x;
            toY = y;
        });
        done = true;
        ++count;
    }
    if (done) {
        Pay(world, player, kSpell);
    }
}

// Purpose: Spell 14 (Asian): gathers the own team's units around a spot at one of the caster's
// settlers.
void __fastcall CGameData_SpellGatherUnits(CGameData* world, void*, U player, U x, U y, U centreSettler) {
    constexpr U kSpell = Value(Spell::Spell14);
    if (!HasMana(world, player, kSpell)) {
        return;
    }
    bool done = false;
    std::int32_t count = 0;
    for (U i = 0; i <= static_cast<U>(g_spellRingCounts[kSpell]); ++i) {
        if (count >= g_spellMaxObjects[kSpell]) {
            break;
        }
        const MapOffset& o = world->offsets[i];
        const U tx = o.dx + x;
        const U ty = o.dy + y;
        if (tx >= world->map_size || ty >= world->map_size) {
            continue;
        }
        const U number = world->tiles[tx][ty].settler;
        if (number == 0 || world->IsSpellTarget(number) == 0) {
            continue;
        }
        const Settler& centre = world->settlers[centreSettler];
        if (TeamOf(world, centre.owner) != TeamOf(world, world->settlers[number].owner)) {
            continue;
        }
        // The destination is read after the first effect (0x54a6c2).
        MoveSpellTarget(world, number, [&](U& toX, U& toY) {
            toX = centre.x;
            toY = centre.y;
        });
        done = true;
        ++count;
    }
    if (done) {
        Pay(world, player, kSpell);
    }
}

// Purpose: Spell 15 (Egyptian): turns the enemy bowmen around a spot into unarmed pioneers.
void __fastcall CGameData_SpellDisarmBowmen(CGameData* world, void*, U player, U x, U y) {
    constexpr U kSpell = Value(Spell::Spell15);
    if (!HasMana(world, player, kSpell)) {
        return;
    }
    bool done = false;
    std::int32_t count = 0;
    for (U i = 0; i <= static_cast<U>(g_spellRingCounts[kSpell]); ++i) {
        if (count >= g_spellMaxObjects[kSpell]) {
            break;
        }
        const MapOffset& o = world->offsets[i];
        const U tx = o.dx + x;
        const U ty = o.dy + y;
        if (tx >= world->map_size || ty >= world->map_size) {
            continue;
        }
        const U number = world->tiles[tx][ty].settler;
        if (number == 0 || world->IsSpellTarget(number) == 0) {
            continue;
        }
        Settler& s = world->settlers[number];
        const SettlerType type = s.art;
        if (type != SettlerType::Bowman1 && type != SettlerType::Bowman2 && type != SettlerType::Bowman3) {
            continue;
        }
        if (TeamOf(world, player) == TeamOf(world, s.owner)) {
            continue;
        }
        world->ReleaseSpellTarget(number);
        s.art = SettlerType::Pioneer;
        world->ClearSettlerJob(number);
        ++count;
        done = true;
        SpawnEffect(world, kEffectKindChange, tx, ty, kEffectChangeGraphics, g_gameTick);
    }
    if (done) {
        Pay(world, player, kSpell);
    }
}

using MarkSoldiersFn = U(__fastcall*)(CGameData* world, void* edx, U player, std::int32_t x, std::int32_t y, U spell);

using SettlerFn = decltype(&CGameData_IsSpellTarget);
S3RE_HOOK(0x0054af60, CGameData_IsSpellTarget, SettlerFn, Original_CGameData_IsSpellTarget, CGameData_IsSpellTarget);
S3RE_HOOK(0x0054b000, CGameData_ReleaseSpellTarget, decltype(&CGameData_ReleaseSpellTarget), Original_CGameData_ReleaseSpellTarget,
          CGameData_ReleaseSpellTarget);
S3RE_HOOK(0x00549f40, CGameData_SpellMarkSoldiers, decltype(&CGameData_SpellMarkSoldiers), Original_CGameData_SpellMarkSoldiers,
          CGameData_SpellMarkSoldiers);
S3RE_HOOK(0x0054a370, CGameData_SpellConvertSettlers, decltype(&CGameData_SpellConvertSettlers), Original_CGameData_SpellConvertSettlers,
          CGameData_SpellConvertSettlers);
S3RE_HOOK(0x0054a7c0, CGameData_SpellTeleportEnemies, decltype(&CGameData_SpellTeleportEnemies), Original_CGameData_SpellTeleportEnemies,
          CGameData_SpellTeleportEnemies);
S3RE_HOOK(0x0054a540, CGameData_SpellGatherUnits, decltype(&CGameData_SpellGatherUnits), Original_CGameData_SpellGatherUnits,
          CGameData_SpellGatherUnits);
S3RE_HOOK(0x0054a1e0, CGameData_SpellDisarmBowmen, decltype(&CGameData_SpellDisarmBowmen), Original_CGameData_SpellDisarmBowmen,
          CGameData_SpellDisarmBowmen);

}  // namespace s3re::game
