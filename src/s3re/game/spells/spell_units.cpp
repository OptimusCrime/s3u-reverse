// Spells on settlers: the spells 10..17, 24 and 25 that mark, convert, move or change soldiers and other units, and their two
// helpers. Each spell checks HasManaForSpell and pays with PayForSpell when it affected anything. The area are the first
// g_spellRingCounts[spell] offsets around a point; at most g_spellMaxObjects[spell] settlers are affected.
//
// The settler flags set by SpellMarkSoldiers (read by soldier.cpp): 1 halves the damage, 2 doubles it, 4 the strong hit, 8
// three quarters; a timed event takes them back.
//
// Spells 11, 13, 14, 15 loop over offsets 0..area inclusive and check the map bounds unsigned; SpellMarkSoldiers loops over
// 0..area-1, signed.

#include "game/environment/map_effects.h"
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
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using layout::MapEffect;
using layout::MapOffset;
using layout::Settler;
using layout::Tile;
using U = std::uint32_t;

// Timed event type 3: settler flags &= mask when due.
constexpr U kTimedEventSettlerFlags = 3;
// Map effects (kind, graphics) of the spells.
constexpr U kEffectKindSettler = 9;
constexpr U kEffectKindChange = 12;
constexpr U kEffectSettlerGraphics = 0xd0031;  // raw-ok: graphics (group << 16 | index), not an offset
constexpr U kEffectChangeGraphics = 0xd0030;   // raw-ok: graphics, not an offset
constexpr U kArrivalDelay = 5;                 // the effect at the new place starts 5 ticks later

constexpr std::int32_t kCampaignConvertMission = 67;  // counts converted Amazons
constexpr U kConvertCountMask = 0xfff;

// Tile::flags bit 2: a geologist's or pioneer's claimed tile.
constexpr std::uint8_t kTileClaimed = layout::kTileFlag02;
// Settler::saved_animation of geologists and pioneers: no work target.
constexpr std::uint32_t kNoWorkTarget = 0xffff;

constexpr std::int32_t kSoldierClassFirst = 1;
constexpr std::int32_t kSoldierClassLast = 9;

bool HasMana(CGameData* world, U player, U spell) { return (world->HasManaForSpell(player, spell) & 0xff) != 0; }

void Pay(CGameData* world, U player, U spell) { world->PayForSpell(player, spell); }

Tile& TileAt(CGameData* world, U x, U y) { return world->tiles[x][y]; }

std::int32_t TeamOf(CGameData* world, U player) { return world->players[player].team; }

// One map effect at the screen position of (x, y).
void SpawnEffect(CGameData* world, U kind, U x, U y, U graphics, U tick) {
    const U sy = world->TileScreenY(x, y);
    const U sx = world->TileScreenX(x, y);
    MapEffect effect;
    MapEffect_Make_543930(&effect, tick, kind, sx, sy, x, y, graphics);
    world->map_effects.Add(&effect);
}

bool IsSpellTargetType(SettlerType type) {
    using T = SettlerType;
    switch (type) {
    case T::Swordsman1:
    case T::Bowman1:
    case T::Pikeman1:
    case T::Swordsman3:
    case T::Bowman2:
    case T::Pikeman2:
    case T::Pikeman3:
    case T::Bowman3:
    case T::Swordsman2:
    case T::Geologist:
    case T::Pioneer:
    case T::Thief:
    case T::Mage: return true;
    default: return false;
    }
}

bool HasWorkTarget(SettlerType type) { return type == SettlerType::Pioneer || type == SettlerType::Geologist; }

bool IsGeologistWork(SettlerJob job) { return job == SettlerJob::GeologistWork || job == SettlerJob::GeologistDone; }

bool IsPioneerWork(SettlerJob job) { return job == SettlerJob::PioneerWork || job == SettlerJob::PioneerDone; }

// The jobs of units standing or walking around (not inside a building).
bool IsIdleUnitJob(SettlerJob job) {
    return job == SettlerJob::UnitIdle || job == SettlerJob::UnitWalk || job == SettlerJob::UnitWalkCountdown ||
           job == SettlerJob::UnitFighting;
}

}  // namespace

// 0x54af60: Tells whether a spell can change a settler: soldiers and special units that are standing, walking or at
// their own work outside buildings.
U CGameData::IsSpellTarget(U settler) {
    const Settler& s = settlers[settler];
    if (!IsSpellTargetType(s.art)) {
        return 0;
    }
    const SettlerJob job = s.job;
    return job == SettlerJob::GeologistWork || job == SettlerJob::GeologistDone || job == SettlerJob::PioneerWork ||
                   job == SettlerJob::PioneerDone || job == SettlerJob::New || job == SettlerJob::UnitIdle ||
                   job == SettlerJob::UnitWalk || job == SettlerJob::UnitFighting ||
                   job == SettlerJob::UnitWalkCountdown
               ? 1
               : 0;
}

// 0x54b000: Makes a settler drop what it was doing (claimed tiles, its place in the idle list) before a spell takes it
// over or changes it.
void CGameData::ReleaseSpellTarget(U settler) {
    Settler& s = settlers[settler];
    // 0x54b00f: a geologist's or pioneer's claimed tile.
    if (HasWorkTarget(s.art) && s.saved_animation != kNoWorkTarget) {
        if (s.job == SettlerJob::UnitWalk) {
            TileAt(this, s.target_x, s.target_y).flags &= static_cast<std::uint8_t>(~kTileClaimed);
        }
        if (IsPioneerWork(s.job)) {
            TileAt(this, s.x, s.y).flags &= static_cast<std::uint8_t>(~kTileClaimed);
        }
        if (IsGeologistWork(s.job)) {
            TileAt(this, s.x, s.y).flags &= static_cast<std::uint8_t>(~kTileClaimed);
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
            settlers[s.prev].next = s.next;
        } else {
            players[s.owner].settler_lists[Value(s.art)] = s.next;
        }
        if (s.next != 0) {
            settlers[s.next].prev = s.prev;
        }
    }
}

// 0x549f40: Spells 10, 12, 16, 17, 24 and 25: for a while, strengthens the caster's soldiers or weakens the enemy's
// around a spot (a settler flag that the fight code reads).
void CGameData::SpellMarkSoldiers(U player, std::int32_t x, std::int32_t y, U spell) {
    DebugLog(texts::kChangeSettler, player, x, y, spell);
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
        // Never reached (ExecuteSpell passes only these six).
        return;
    }
    if (!HasMana(this, player, spell)) {
        return;
    }
    bool done = false;
    std::int32_t count = 0;
    for (std::int32_t i = 0; i < g_spellRingCounts[spell]; ++i) {
        if (count >= g_spellMaxObjects[spell]) {
            break;
        }
        const MapOffset& o = offsets[i];
        const std::int32_t tx = o.dx + x;
        const std::int32_t ty = o.dy + y;
        const auto size = static_cast<std::int32_t>(map_size);
        if (tx < 0 || tx >= size || ty < 0 || ty >= size) {
            continue;
        }
        const U number = tiles[tx][ty].settler;
        if (number == 0) {
            continue;
        }
        Settler& s = settlers[number];
        const std::int32_t typeClass = g_settlerTypeClass[Value(s.art)];
        if (typeClass < kSoldierClassFirst || typeClass > kSoldierClassLast) {
            continue;
        }
        const bool sameTeam = TeamOf(this, s.owner) == TeamOf(this, player);
        if (sameTeam != mark.ownTeam) {
            continue;
        }
        s.flags |= mark.bit;
        done = true;
        const auto ticks = static_cast<U>(g_soldierSpellTicks[mark.ticksIndex]);
        AddTimer(kTimedEventSettlerFlags, ticks, number, ~U{mark.bit}, 0, 0, 0, 0, 0, 0);
        ++count;
    }
    if (done) {
        Pay(this, player, spell);
    }
}

// 0x54a370: Spell 11 (Roman): converts enemy soldiers and units around a spot to the caster's side.
void CGameData::SpellConvertSettlers(U player, U x, U y) {
    constexpr U kSpell = Value(Spell::Spell11);
    if (!HasMana(this, player, kSpell)) {
        return;
    }
    bool done = false;
    std::int32_t count = 0;
    // Offsets 0..area inclusive.
    for (U i = 0; i <= static_cast<U>(g_spellRingCounts[kSpell]); ++i) {
        if (count >= g_spellMaxObjects[kSpell]) {
            break;
        }
        const MapOffset& o = offsets[i];
        const U tx = o.dx + x;
        const U ty = o.dy + y;
        if (tx >= map_size || ty >= map_size) {
            continue;
        }
        const U number = tiles[tx][ty].settler;
        if (number == 0 || IsSpellTarget(number) == 0) {
            continue;
        }
        Settler& s = settlers[number];
        layout::Player& caster = players[player];
        if (caster.team == TeamOf(this, s.owner)) {
            continue;
        }
        ReleaseSpellTarget(number);
        s.owner = static_cast<std::uint8_t>(player);
        if (g_campaignMission == kCampaignConvertMission && s.race == Race::Amazon) {
            // mission_state (+0x134, read by CheckGameEnd), 32-bit wrapping add.
            const U added = (static_cast<U>(count) + 1) & kConvertCountMask;
            caster.mission_state = static_cast<std::int32_t>(static_cast<U>(caster.mission_state) + added);
        }
        s.race = caster.race;
        ClearSettlerJob(number);
        done = true;
        SpawnEffect(this, kEffectKindSettler, tx, ty, kEffectSettlerGraphics, g_gameTick);
        ++count;
    }
    if (done) {
        Pay(this, player, kSpell);
    }
}

namespace {

// Spells 13 and 14: moves the settler `number` to (toX, toY) read by `destination` after the first effect, with an
// effect where it leaves and one where it arrives.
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

// 0x54a7c0: Spell 13 (Egyptian): pulls the enemy units standing around one of the caster's settlers over to a chosen
// spot.
void CGameData::SpellTeleportEnemies(U player, U x, U y, U centreSettler) {
    constexpr U kSpell = Value(Spell::Spell13);
    if (!HasMana(this, player, kSpell)) {
        return;
    }
    bool done = false;
    std::int32_t count = 0;
    for (U i = 0; i <= static_cast<U>(g_spellRingCounts[kSpell]); ++i) {
        if (count >= g_spellMaxObjects[kSpell]) {
            break;
        }
        const MapOffset& o = offsets[i];
        const Settler& centre = settlers[centreSettler];
        const U tx = centre.x + o.dx;
        const U ty = centre.y + o.dy;
        if (tx >= map_size || ty >= map_size) {
            continue;
        }
        const U number = tiles[tx][ty].settler;
        if (number == 0 || IsSpellTarget(number) == 0) {
            continue;
        }
        if (TeamOf(this, centre.owner) == TeamOf(this, settlers[number].owner)) {
            continue;
        }
        MoveSpellTarget(this, number, [&](U& toX, U& toY) {
            toX = x;
            toY = y;
        });
        done = true;
        ++count;
    }
    if (done) {
        Pay(this, player, kSpell);
    }
}

// 0x54a540: Spell 14 (Asian): gathers the own team's units around a spot at one of the caster's settlers.
void CGameData::SpellGatherUnits(U player, U x, U y, U centreSettler) {
    constexpr U kSpell = Value(Spell::Spell14);
    if (!HasMana(this, player, kSpell)) {
        return;
    }
    bool done = false;
    std::int32_t count = 0;
    for (U i = 0; i <= static_cast<U>(g_spellRingCounts[kSpell]); ++i) {
        if (count >= g_spellMaxObjects[kSpell]) {
            break;
        }
        const MapOffset& o = offsets[i];
        const U tx = o.dx + x;
        const U ty = o.dy + y;
        if (tx >= map_size || ty >= map_size) {
            continue;
        }
        const U number = tiles[tx][ty].settler;
        if (number == 0 || IsSpellTarget(number) == 0) {
            continue;
        }
        const Settler& centre = settlers[centreSettler];
        if (TeamOf(this, centre.owner) != TeamOf(this, settlers[number].owner)) {
            continue;
        }
        // The destination is read after the first effect.
        MoveSpellTarget(this, number, [&](U& toX, U& toY) {
            toX = centre.x;
            toY = centre.y;
        });
        done = true;
        ++count;
    }
    if (done) {
        Pay(this, player, kSpell);
    }
}

// 0x54a1e0: Spell 15 (Egyptian): turns the enemy bowmen around a spot into unarmed pioneers.
void CGameData::SpellDisarmBowmen(U player, U x, U y) {
    constexpr U kSpell = Value(Spell::Spell15);
    if (!HasMana(this, player, kSpell)) {
        return;
    }
    bool done = false;
    std::int32_t count = 0;
    for (U i = 0; i <= static_cast<U>(g_spellRingCounts[kSpell]); ++i) {
        if (count >= g_spellMaxObjects[kSpell]) {
            break;
        }
        const MapOffset& o = offsets[i];
        const U tx = o.dx + x;
        const U ty = o.dy + y;
        if (tx >= map_size || ty >= map_size) {
            continue;
        }
        const U number = tiles[tx][ty].settler;
        if (number == 0 || IsSpellTarget(number) == 0) {
            continue;
        }
        Settler& s = settlers[number];
        const SettlerType type = s.art;
        if (type != SettlerType::Bowman1 && type != SettlerType::Bowman2 && type != SettlerType::Bowman3) {
            continue;
        }
        if (TeamOf(this, player) == TeamOf(this, s.owner)) {
            continue;
        }
        ReleaseSpellTarget(number);
        s.art = SettlerType::Pioneer;
        ClearSettlerJob(number);
        ++count;
        done = true;
        SpawnEffect(this, kEffectKindChange, tx, ty, kEffectChangeGraphics, g_gameTick);
    }
    if (done) {
        Pay(this, player, kSpell);
    }
}

S3RE_METHOD(0x0054af60, CGameData::IsSpellTarget);
S3RE_METHOD(0x0054b000, CGameData::ReleaseSpellTarget);
S3RE_METHOD(0x00549f40, CGameData::SpellMarkSoldiers);
S3RE_METHOD(0x0054a370, CGameData::SpellConvertSettlers);
S3RE_METHOD(0x0054a7c0, CGameData::SpellTeleportEnemies);
S3RE_METHOD(0x0054a540, CGameData::SpellGatherUnits);
S3RE_METHOD(0x0054a1e0, CGameData::SpellDisarmBowmen);

}  // namespace s3re::game
