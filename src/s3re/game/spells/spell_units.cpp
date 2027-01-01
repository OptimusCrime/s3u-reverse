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
#include "game/records.h"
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

// Timed event type 3: settler flags &= mask when due.
// Map effects (kind, graphics) of the spells.
constexpr std::uint32_t kEffectSettlerTicks = 9;
constexpr std::uint32_t kEffectChangeTicks = 12;
constexpr std::uint32_t kEffectSettlerGraphics = 0xd0031;  // raw-ok: graphics (group << 16 | index), not an offset
constexpr std::uint32_t kEffectChangeGraphics = 0xd0030;   // raw-ok: graphics, not an offset
constexpr std::uint32_t kArrivalDelay = 5;                 // the effect at the new place starts 5 ticks later

constexpr std::int32_t kCampaignConvertMission = 67;  // counts converted Amazons
constexpr std::uint32_t kConvertCountMask = 0xfff;

// Tile::flags bit 2: a geologist's or pioneer's claimed tile.
using layout::kTileClaimed;
// Settler::saved_animation of geologists and pioneers: no work target.
constexpr std::uint32_t kNoWorkTarget = 0xffff;

constexpr std::int32_t kSoldierClassFirst = 1;
constexpr std::int32_t kSoldierClassLast = 9;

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
bool CGameData::IsSpellTarget(std::uint32_t settler) {
    const Settler& s = settlers[settler];
    if (!IsSpellTargetType(s.art)) {
        return false;
    }
    const SettlerJob job = s.job;
    return job == SettlerJob::GeologistWork || job == SettlerJob::GeologistDone || job == SettlerJob::PioneerWork ||
           job == SettlerJob::PioneerDone || job == SettlerJob::New || job == SettlerJob::UnitIdle ||
           job == SettlerJob::UnitWalk || job == SettlerJob::UnitFighting || job == SettlerJob::UnitWalkCountdown;
}

// 0x54b000: Makes a settler drop what it was doing (claimed tiles, its place in the idle list) before a spell takes it
// over or changes it.
void CGameData::ReleaseSpellTarget(std::uint32_t settler) {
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
void CGameData::SpellMarkSoldiers(std::uint32_t player, std::int32_t x, std::int32_t y, std::uint32_t spell) {
    DebugLog(texts::kChangeSettler, player, x, y, spell);
    struct Mark {
        std::uint8_t bit;
        bool ownTeam;
        std::uint32_t ticksIndex;  // into g_soldierSpellTicks
    };
    Mark mark{};
    switch (static_cast<Spell>(spell)) {
    case Spell::HalfDamage: mark = {layout::kSettlerHalfDamage, false, 0}; break;
    case Spell::DoubleDamage: mark = {layout::kSettlerDoubleDamage, true, 1}; break;
    case Spell::StrongHit: mark = {layout::kSettlerStrongHit, true, 2}; break;
    case Spell::ThreeQuarterDamage: mark = {layout::kSettlerThreeQuarters, true, 3}; break;
    case Spell::Spell24: mark = {layout::kSettlerSpell24, false, 4}; break;
    case Spell::Spell25: mark = {layout::kSettlerSpotted, true, 5}; break;
    default:
        // Never reached (ExecuteSpell passes only these six).
        return;
    }
    if (!HasManaForSpell(player, spell)) {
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
        const std::uint32_t number = tiles[tx][ty].settler;
        if (number == 0) {
            continue;
        }
        Settler& s = settlers[number];
        const std::int32_t typeClass = g_settlerTypeClass[Value(s.art)];
        if (typeClass < kSoldierClassFirst || typeClass > kSoldierClassLast) {
            continue;
        }
        const bool sameTeam = OnSameTeam(this, s.owner, player);
        if (sameTeam != mark.ownTeam) {
            continue;
        }
        s.flags |= mark.bit;
        done = true;
        const auto ticks = static_cast<std::uint32_t>(g_soldierSpellTicks[mark.ticksIndex]);
        AddTimer(layout::TimerType::SettlerFlags, ticks, {number, ~std::uint32_t{mark.bit}});
        ++count;
    }
    if (done) {
        this->PayForSpell(player, spell);
    }
}

namespace {

struct Spot {
    std::uint32_t x, y;
};

// A spell on the units around a spot: `affect` gets each unit the spell can change, the nearest first, and its tile, and
// says whether it was affected. It ends with the spell's highest number of units; the player pays if there was one.
// `centre` is asked again for every tile: it can be where a settler stands.
template <typename Centre, typename Affect>
void CastOnUnits(CGameData* world, std::uint32_t player, Spell spell, Centre centre, Affect affect) {
    const std::uint32_t kind = Value(spell);
    if (!world->HasManaForSpell(player, kind)) {
        return;
    }
    std::int32_t count = 0;
    // (One tile more than the ring has, in the original too.)
    for (std::uint32_t i = 0;
         i <= static_cast<std::uint32_t>(g_spellRingCounts[kind]) && count < g_spellMaxObjects[kind]; ++i) {
        const Spot middle = centre();
        const std::uint32_t x = middle.x + world->offsets[i].dx;
        const std::uint32_t y = middle.y + world->offsets[i].dy;
        if (x >= world->map_size || y >= world->map_size) {
            continue;
        }
        const std::uint32_t number = world->tiles[x][y].settler;
        if (number != 0 && world->IsSpellTarget(number) && affect(number, x, y)) {
            ++count;
        }
    }
    if (count != 0) {
        world->PayForSpell(player, kind);
    }
}

// Moves a unit to a spot, with an effect where it leaves and one where it arrives.
void MoveSpellTarget(CGameData* world, std::uint32_t number, Spot to) {
    world->ReleaseSpellTarget(number);
    Settler& s = world->settlers[number];
    TileAt(world, s.x, s.y).settler = 0;
    ShowPicture(world, g_gameTick, kEffectSettlerTicks, s.x, s.y, kEffectSettlerGraphics);
    world->PlaceSettlerNear(number, to.x, to.y);
    TileAt(world, s.x, s.y).settler = static_cast<std::uint16_t>(number);
    ShowPicture(world, g_gameTick + kArrivalDelay, kEffectSettlerTicks, s.x, s.y, kEffectSettlerGraphics);
    world->ClearSettlerJob(number);
}

}  // namespace

// 0x54a370: Spell 11 (Roman): converts enemy soldiers and units around a spot to the caster's side.
void CGameData::SpellConvertSettlers(std::uint32_t player, std::uint32_t x, std::uint32_t y) {
    std::uint32_t converted = 0;
    const auto convert = [&](std::uint32_t number, std::uint32_t tx, std::uint32_t ty) {
        Settler& s = settlers[number];
        layout::Player& caster = players[player];
        if (caster.team == TeamOf(this, s.owner)) {
            return false;
        }
        ReleaseSpellTarget(number);
        s.owner = static_cast<std::uint8_t>(player);
        ++converted;
        if (g_campaignMission == kCampaignConvertMission && s.race == Race::Amazon) {
            // CheckGameEnd reads mission_state. Original quirk: each one adds the number of units converted so far.
            caster.mission_state = static_cast<std::int32_t>(static_cast<std::uint32_t>(caster.mission_state) +
                                                             (converted & kConvertCountMask));
        }
        s.race = caster.race;
        ClearSettlerJob(number);
        ShowPicture(this, g_gameTick, kEffectSettlerTicks, tx, ty, kEffectSettlerGraphics);
        return true;
    };
    CastOnUnits(this, player, Spell::ConvertEnemies, [&] { return Spot{x, y}; }, convert);
}

// 0x54a7c0: Spell 13 (Egyptian): pulls the enemy units standing around one of the caster's settlers over to a chosen
// spot.
void CGameData::SpellTeleportEnemies(std::uint32_t player, std::uint32_t x, std::uint32_t y,
                                     std::uint32_t centreSettler) {
    const Settler& centre = settlers[centreSettler];
    const auto teleport = [&](std::uint32_t number, std::uint32_t, std::uint32_t) {
        if (OnSameTeam(this, centre.owner, settlers[number].owner)) {
            return false;
        }
        MoveSpellTarget(this, number, {x, y});
        return true;
    };
    CastOnUnits(this, player, Spell::TeleportEnemies, [&] { return Spot{centre.x, centre.y}; }, teleport);
}

// 0x54a540: Spell 14 (Asian): gathers the own team's units around a spot at one of the caster's settlers.
void CGameData::SpellGatherUnits(std::uint32_t player, std::uint32_t x, std::uint32_t y, std::uint32_t centreSettler) {
    const Settler& centre = settlers[centreSettler];
    const auto gather = [&](std::uint32_t number, std::uint32_t, std::uint32_t) {
        if (!OnSameTeam(this, centre.owner, settlers[number].owner)) {
            return false;
        }
        MoveSpellTarget(this, number, {centre.x, centre.y});
        return true;
    };
    CastOnUnits(this, player, Spell::GatherUnits, [&] { return Spot{x, y}; }, gather);
}

// 0x54a1e0: Spell 15 (Egyptian): turns the enemy bowmen around a spot into unarmed pioneers.
void CGameData::SpellDisarmBowmen(std::uint32_t player, std::uint32_t x, std::uint32_t y) {
    const auto disarm = [&](std::uint32_t number, std::uint32_t tx, std::uint32_t ty) {
        Settler& s = settlers[number];
        if (!IsOneOf(s.art, {SettlerType::Bowman1, SettlerType::Bowman2, SettlerType::Bowman3}) ||
            OnSameTeam(this, player, s.owner)) {
            return false;
        }
        ReleaseSpellTarget(number);
        s.art = SettlerType::Pioneer;
        ClearSettlerJob(number);
        ShowPicture(this, g_gameTick, kEffectChangeTicks, tx, ty, kEffectChangeGraphics);
        return true;
    };
    CastOnUnits(this, player, Spell::DisarmBowmen, [&] { return Spot{x, y}; }, disarm);
}

S3RE_METHOD(0x0054af60, CGameData::IsSpellTarget);
S3RE_METHOD(0x0054b000, CGameData::ReleaseSpellTarget);
S3RE_METHOD(0x00549f40, CGameData::SpellMarkSoldiers);
S3RE_METHOD(0x0054a370, CGameData::SpellConvertSettlers);
S3RE_METHOD(0x0054a7c0, CGameData::SpellTeleportEnemies);
S3RE_METHOD(0x0054a540, CGameData::SpellGatherUnits);
S3RE_METHOD(0x0054a1e0, CGameData::SpellDisarmBowmen);

}  // namespace s3re::game
