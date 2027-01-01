// The per-step world maintenance, CGameData::UpdateEnvironment, and its small helpers. In order:
// 1. every 64th pile from g_gameTick & 63: a dropped pile with units to spare in an area that collects its good gets a
//    carrier;
// 2. the timed events: the countdown runs down; at 0 by type: 1 the effects of a spell, 2 the spell itself, 3 settler flags
//    are cleared, 4 building request flags change, 5 a building is hit, 6 a catapult is hit, 7 a ship is hit;
// 3. Player::soldier_strength from the gold and, for the Egyptians, the gems on the piles of the player's areas;
// 4. the reveal points' countdowns;
// 5. the fog of war and the minimap (fog_of_war.cpp; both skipped while fast-forwarding);
// 6. size * size / 2000 tiles of the landscape: fields back to grass, the object life cycles (tree growth, seeding, burning
//    and fire spreading), DecayTraffic, fish moving to a neighbouring water tile;
// 7. every 220 ticks ShiftStatistics, then the map effects' expiry.

#include "game/environment/map_effects.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/goods.h"
#include "game/enums/objects.h"
#include "game/enums/races.h"
#include "game/enums/resources.h"
#include "game/enums/settler_types.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/records.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

using layout::Tile;

namespace {

// DecayTraffic: a path whose traffic falls to 7 grows back (a footprint
// tile keeps 8).
constexpr std::uint8_t kPathFades = 7;
constexpr std::uint8_t kFootprintTraffic = 8;

}  // namespace

// 0x503980: Lets the foot traffic on a tile fade, so that paths nobody walks any more grow back into grass.
void CGameData::DecayTraffic(std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAtOffset(this, TileOffset(x, y));
    const std::uint8_t traffic = tile.traffic;
    if (traffic == 0) {
        return;
    }
    // Loses an eighth, rounded up.
    const auto decayed = static_cast<std::uint8_t>(traffic - ((traffic + 7) >> 3));
    tile.traffic = decayed;
    if (decayed != kPathFades) {
        return;
    }
    if ((tile.flags & layout::kTileBuildingFootprint) != 0) {
        tile.traffic = kFootprintTraffic;
    } else if (tile.terrain == kTerrainWornPath) {
        tile.terrain = kTerrainGrass;
        tile.draw_flags |= layout::kTileDrawRedraw;
    }
}

S3RE_METHOD(0x00503980, CGameData::DecayTraffic);

// ---------------------------------------------------------------------------
// CGameData::UpdateEnvironment
// ---------------------------------------------------------------------------

namespace {

using layout::Area;
using layout::Building;
using layout::Pile;
using layout::Player;
using layout::Settler;
using layout::Timer;
using layout::TimerType;

using S = SettlerType;

constexpr std::uint8_t kNobody = 0xff;  // Settler::owner of a free record, Area::player of a free area

// The timed events (Timer::type).

// QueuePendingEvent type 8: a tile (or a spell's area) changed and must be redrawn (probably).
constexpr std::uint32_t kPendingTileChanged = 8;

// NotifyLocalPlayer message types.
constexpr std::uint32_t kNoticeBuildingDestroyed = 9;
constexpr std::uint32_t kNoticeShipHit = 10;
constexpr std::uint32_t kNoticeShipSunk = 11;

// UpdateEnvironment's cycles.
constexpr std::uint32_t kPileStride = 64;    // every 64th pile per step
constexpr std::uint32_t kFogClearSteps = 8;  // ClearSightSlice 0..7
constexpr std::uint32_t kFogMarkSteps = 16;  // MarkBuildingSight / MarkSettlerSight 0..15 each
constexpr std::uint32_t kFogBuildingStep = kFogClearSteps;
constexpr std::uint32_t kFogSettlerStep = kFogBuildingStep + kFogMarkSteps;  // 24
constexpr std::uint32_t kFogUpdateStep = kFogSettlerStep + kFogMarkSteps;    // 40
constexpr std::uint32_t kFogCycle = kFogUpdateStep + 16;                     // 56 (0x38)
constexpr std::uint32_t kMinimapCycle = 64;
constexpr std::int32_t kTilesPerLandscapeStep = 2000;  // map tiles / 2000 per step
constexpr std::uint32_t kStatisticsInterval = 220;     // 0xdc ticks
std::uint32_t Tick() { return g_gameTick; }

// Removes a settler from its owner's list of its type (prev/next links;
// the head is players[owner].settler_lists[type]).
void UnlinkSettler(CGameData* world, Settler& s, std::uint32_t type) {
    if (s.prev != 0) {
        world->settlers[s.prev].next = s.next;
    } else {
        world->players[s.owner].settler_lists[type] = s.next;
    }
    if (s.next != 0) {
        world->settlers[s.next].prev = s.prev;
    }
}

// Event type 5: a building hit (by a catapult stone, probably).
void BuildingHit(CGameData* world, const Timer& e) {
    const std::uint32_t number = e.params[0];
    Building& b = world->buildings[number];
    const std::uint32_t damage = e.params[1];
    if (b.hit_points >= damage) {
        b.hit_points = static_cast<std::uint16_t>(b.hit_points - damage);
    } else {
        world->NotifyLocalPlayer(b.owner, kNoticeBuildingDestroyed, b.x, b.y);
        world->CrushBuilding(number);
    }
    DebugLog(texts::kBuildingHit, e.params[1]);
}

// Event type 6: a catapult (the seven-tile unit, settler type 41) hit.
void CatapultHit(CGameData* world, const Timer& e) {
    Settler& s = world->settlers[e.params[0]];
    if (s.art == S::Catapult) {
        const std::uint32_t damage = e.params[1];
        if (s.health >= damage) {
            s.health = static_cast<std::uint8_t>(s.health - damage);
        } else {
            UnlinkSettler(world, s, Value(S::Catapult));
            // The seven tiles of the unit: centre, (+1, 0), (0, +1), (+1, +1),
            // (-1, 0), (0, -1), (-1, -1). Their settlers are freed, then the
            // tiles' settler words cleared.
            static constexpr std::int32_t kTiles[7][2] = {{0, 0}, {1, 0}, {0, 1}, {1, 1}, {-1, 0}, {0, -1}, {-1, -1}};
            for (const auto& d : kTiles) {
                const Tile& t =
                    TileAt(world, s.x + static_cast<std::uint32_t>(d[0]), s.y + static_cast<std::uint32_t>(d[1]));
                world->settlers[t.settler].owner = kNobody;
            }
            for (const auto& d : kTiles) {
                TileAt(world, s.x + static_cast<std::uint32_t>(d[0]), s.y + static_cast<std::uint32_t>(d[1])).settler =
                    0;
            }
            world->map_effects.SpawnCatapultDestroyed(Tick(), EffectPlaceOf(world, s.x, s.y));
        }
    }
    DebugLog(texts::kCatapultHit, e.params[1]);
}

// Event type 7: a ship (a trade ship, or a ferry, which carries settlers) hit.
void ShipHit(CGameData* world, const Timer& e) {
    const std::uint32_t number = e.params[0];
    Settler& s = world->settlers[number];
    if ((s.art == S::TradeShip || s.art == S::Ferry) && s.owner != kNobody) {
        const std::uint32_t damage = e.params[1];
        if (s.health >= damage) {
            s.health = static_cast<std::uint8_t>(s.health - damage);
            world->NotifyLocalPlayer(s.owner, kNoticeShipHit, s.x, s.y);
        } else {
            DebugLog(texts::kShipSinks);
            // A ferry is not unlinked: its next link chains its passengers.
            if (s.art != S::Ferry) {
                UnlinkSettler(world, s, Value(s.art));
            }
            if (s.art == S::Ferry) {
                // The passengers' chain (next links) goes down with the ship.
                std::uint32_t current = s.next;
                while (current != 0) {
                    Settler& p = world->settlers[current];
                    p.owner = kNobody;
                    p.prev = 0;
                    const std::uint32_t next = p.next;
                    world->settlers[world->settlers[next].prev].next = 0;
                    current = next;
                }
                s.passengers = 0;
            }
            if (s.art == S::TradeShip) {
                // Cargo: up to four (good, count) pairs, counts in nibbles
                // of +0x17 / +0x18, goods in the low bytes of +0x1c / +0x20.
                if ((s.cargo_amounts01 & 0x0f) != 0) {
                    world->SubtractPlayerCounter(s.owner, s.saved_animation & 0xff, s.cargo_amounts01 & 0x0fu);
                }
                if ((s.cargo_amounts01 & 0xf0) != 0) {
                    world->SubtractPlayerCounter(s.owner, (s.saved_animation >> 8) & 0xff,
                                                 static_cast<std::uint32_t>(s.cargo_amounts01) >> 4);
                }
                if ((s.cargo_amounts23 & 0x0f) != 0) {
                    world->SubtractPlayerCounter(s.owner, s.saved_counter & 0xffu, s.cargo_amounts23 & 0x0fu);
                }
                if ((s.cargo_amounts23 & 0xf0) != 0) {
                    world->SubtractPlayerCounter(s.owner, static_cast<std::uint32_t>(s.saved_counter) >> 8,
                                                 static_cast<std::uint32_t>(s.cargo_amounts23) >> 4);
                }
            }
            world->NotifyLocalPlayer(s.owner, kNoticeShipSunk, s.x, s.y);
            world->map_effects.SpawnShipSunk(Tick(), EffectPlaceOf(world, s.x, s.y));
            TileAt(world, s.x, s.y).settler = 0;
            s.owner = kNobody;
        }
    }
    DebugLog(texts::kShipHit, e.params[1]);
}

void RunTimedEvents(CGameData* world) {
    for (std::uint32_t i = 1; i <= world->timer_high_water; ++i) {
        Timer& e = world->timers[i];
        if (e.type == TimerType::Free) {
            continue;
        }
        if (e.countdown != 0) {
            --e.countdown;
        }
        if (e.countdown != 0) {
            continue;
        }
        switch (e.type) {
        case TimerType::SpellEffects:
            world->SpawnSpellEffects(e.params[0], e.params[1], e.params[2], e.params[3], e.params[4]);
            break;
        case TimerType::Spell:
            world->ExecuteSpell(e.params[0], e.params[1], e.params[2], e.params[3], e.params[4]);
            world->QueuePendingEvent(kPendingTileChanged, e.params[1], e.params[2]);
            break;
        case TimerType::SettlerFlags:
            world->settlers[e.params[0]].flags &= static_cast<std::uint8_t>(e.params[1]);
            break;
        case TimerType::BuildingRequests: {
            std::uint8_t& flags = world->buildings[e.params[0]].request_flags;
            flags = static_cast<std::uint8_t>((e.params[2] & flags) | e.params[1]);
            break;
        }
        case TimerType::BuildingHit: BuildingHit(world, e); break;
        case TimerType::CatapultHit: CatapultHit(world, e); break;
        case TimerType::ShipHit: ShipHit(world, e); break;
        default: break;
        }
        e.type = TimerType::Free;
    }
}

// Player::soldier_strength: base 1536 / (divisor + 4), plus 4 per unit of
// gold (Egyptians: 2 per gold and 8 per gem) on the piles of the player's
// areas; above 256 every further 64 count half (four times); halved, and
// with objectives enabled halved once more (* 50 / 100).
constexpr std::uint32_t kStrengthBase = 0x600;  // 1536
constexpr std::uint32_t kStrengthDivisorOffset = 4;
constexpr std::uint32_t kStrengthDampingSteps[] = {256, 320, 384, 448};  // 0x100, 0x140, 0x180, 0x1c0
constexpr std::uint32_t kObjectivesStrengthPercent = 50;

void UpdateSoldierStrength(CGameData* world) {
    // One per possible player byte (not range-checked).
    std::uint32_t sums[256] = {};
    std::uint32_t extra[256] = {};
    const std::uint32_t areas = world->area_high_water;
    for (std::uint32_t n = 1; n <= areas; ++n) {
        const Area& a = world->areas[n];
        const std::uint8_t player = a.player;
        if (player == kNobody) {
            continue;
        }
        for (std::uint32_t pile = a.piles_by_goods[Value(Good::Gold)]; pile != 0; pile = world->piles[pile].next) {
            sums[player] += world->piles[pile].amount;
        }
        for (std::uint32_t pile = a.piles_by_goods[Value(Good::Gems)]; pile != 0; pile = world->piles[pile].next) {
            extra[player] += world->piles[pile].amount;
        }
    }
    for (std::uint32_t p = 0; p < layout::kPlayers; ++p) {
        Player& player = world->players[p];
        const std::uint32_t base = kStrengthBase / (g_activePlayerCount + kStrengthDivisorOffset);
        std::uint32_t value = player.race == Race::Egyptian ? base + (sums[p] + extra[p] * 4) * 2 : base + sums[p] * 4;
        for (const std::uint32_t limit : kStrengthDampingSteps) {
            if (value > limit) {
                value = ((value - limit) >> 1) + limit;
            }
        }
        if (world->objectives_enabled == 0) {
            player.soldier_strength = value >> 1;
        } else {
            player.soldier_strength = ((value >> 1) * kObjectivesStrengthPercent) / 100u;
        }
    }
}

// The three crops, planted to done (0x55..0x6f).
bool IsCrop(std::uint8_t object) { return object >= kObjectGrainSown && object <= kObjectRiceDone; }

// One tile of the landscape pass (the cursor was just advanced).
void UpdateLandscapeTile(CGameData* world) {
    auto x = [world] { return world->landscape_x; };
    auto y = [world] { return world->landscape_y; };
    auto object = [&]() -> std::uint8_t& { return TileAt(world, x(), y()).object; };

    // A field (terrain 0x16) without crops (0x55..0x6f) around turns back into grass.
    if (TileAt(world, x(), y()).terrain == kTerrainField && world->IsOnMap(x(), y())) {
        const std::uint32_t cx = x();
        const std::uint32_t cy = y();
        static constexpr std::int32_t kAround[7][2] = {{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, 1}};
        bool clear = true;
        for (const auto& d : kAround) {
            if (IsCrop(TileAt(world, cx + static_cast<std::uint32_t>(d[0]), cy + static_cast<std::uint32_t>(d[1]))
                           .object)) {
                clear = false;
                break;
            }
        }
        if (clear) {
            Tile& t = TileAt(world, cx, cy);
            t.terrain = kTerrainGrass;
            TileAt(world, x(), y()).draw_flags |= layout::kTileDrawRedraw;
        }
    }
    // A felled tree rots away (0xd0..0xd7 is gone, 0xb8..0xcf rots on).
    if (object() >= kObjectFirstFelledTreeGone && object() <= kObjectLastFelledTreeGone) {
        object() = kObjectNone;
    }
    if (object() == kObjectGrainDone || object() == kObjectVineDone || object() == kObjectRiceDone) {
        object() = kObjectNone;
    }
    if (object() >= kObjectFirstRottingTree && object() <= kObjectLastRottingTree) {
        object() = static_cast<std::uint8_t>(object() + 8);
    }
    // A young tree old enough becomes a tree: (stage + 0x4a) * 2 + a random
    // bit wraps into 0x44..0x53.
    if (object() >= g_ruleNumbers.get().object_age_start && object() <= kObjectLastGrowingTree) {
        std::uint8_t& o = object();
        const std::uint32_t r = world->Random();
        o = static_cast<std::uint8_t>((r & 1) + ((o + 0x4a) << 1));
    }
    if (object() >= kObjectFirstYoungTree && object() <= kObjectLastYoungTree) {
        object() = static_cast<std::uint8_t>(object() - 8);
    }
    // A sapling becomes a young tree of a random stage (0xe0..0xe4, 0xe6).
    if (object() == kObjectSapling) {
        std::uint32_t stage = (world->Random() & 0xffff) % 6;
        if (stage == 5) {
            stage = 6;
        }
        object() = static_cast<std::uint8_t>(stage - 0x20);
    }
    if (object() >= kObjectHive && object() <= kObjectHiveFull) {
        // Trees (0x44..0x52) among the first 201 ring offsets; one within
        // the first 19 is needed to go on.
        bool treeNear = false;
        std::uint32_t trees = 0;
        for (std::uint32_t i = 0; i <= 200; ++i) {
            const std::uint32_t tx = static_cast<std::uint32_t>(world->offsets[i].dx) + x();
            const std::uint32_t ty = static_cast<std::uint32_t>(world->offsets[i].dy) + y();
            if (world->IsOnMap(tx, ty)) {
                const std::uint8_t o = TileAt(world, tx, ty).object;
                if (o >= kObjectFirstTree && o <= kObjectLastCuttableTree) {
                    if (!treeNear && i <= 18) {
                        treeNear = true;
                    }
                    ++trees;
                }
            }
        }
        if (!treeNear) {
            std::uint8_t& o = object();
            if (o > kObjectHive) {
                --o;
            } else {
                o = kObjectNone;
                world->UnblockTile(x(), y());
            }
        } else if (object() < kObjectHiveFull) {
            const std::uint32_t chance = trees < 10 ? trees * 10 : 100;
            const std::uint32_t roll = (world->Random() & 0xffff) % 0x63;
            if (chance >= roll) {
                ++object();
            }
        }
    }
    // The crops grow one stage (up to done).
    if (object() >= kObjectGrainSown && object() < kObjectGrainDone) {
        ++object();
    }
    if (object() >= kObjectVinePlanted && object() < kObjectVineDone) {
        ++object();
    }
    if (object() >= kObjectRicePlanted && object() < kObjectRiceDone) {
        ++object();
    }
    if (object() == kObjectFireOut) {
        object() = kObjectNone;
        world->UnblockTile(x(), y());
        world->QueuePendingEvent(kPendingTileChanged, x(), y());
    }
    if (object() >= kObjectFireStart && object() <= kObjectFireLast) {
        ++object();
        if (object() == kObjectFireBurning) {
            world->TransformTerrainAround(0x20, x(), y());
        }
        // Fire spreads to trees (0x44..0x53) at ring offsets 19..60.
        for (std::uint32_t i = 19; i < 19 + 0x2a; ++i) {
            if ((world->Random() & 0xffff) <= 40000) {
                continue;
            }
            const std::uint32_t tx = static_cast<std::uint32_t>(world->offsets[i].dx) + x();
            const std::uint32_t ty = static_cast<std::uint32_t>(world->offsets[i].dy) + y();
            if (tx >= world->map_size || ty >= world->map_size) {
                continue;
            }
            Tile& t = TileAt(world, tx, ty);
            if (t.object >= kObjectFirstTree && t.object <= kObjectLastTree &&
                TileAt(world, tx + 1, ty + 1).settler == 0) {
                t.object = kObjectFireStart;
                world->QueuePendingEvent(kPendingTileChanged, tx, ty);
            }
        }
    }
    world->DecayTraffic(x(), y());
    // Fish (resources of kind 0, amount 1..15) move to a random neighbour in
    // the water.
    const std::uint8_t fish = TileAt(world, x(), y()).resources;
    if (fish <= kResourceMaxAmount && fish != 0) {
        const std::uint32_t direction = world->RandomBelow6();
        const std::uint32_t nx = NeighbourX(x(), direction);
        const std::uint32_t ny = NeighbourY(y(), direction);
        if (nx < world->map_size && ny < world->map_size) {
            Tile& to = TileAt(world, nx, ny);
            if ((to.terrain & kTerrainClassMask) == kTerrainClassWater && to.resources != kResourceMaxAmount) {
                ++to.resources;
                --TileAt(world, x(), y()).resources;
            }
        }
    }
    if ((world->Random() & 0xffff) > 50000) {
        if (object() >= kObjectSignNothing && object() <= kObjectLastSign) {
            object() = kObjectNone;
        }
    }
}

}  // namespace

// 0x4e7810: The first part of every simulation step: due timed events (spell effects, spells, catapult and ship
// hits,...), the soldiers' strength, the fog of war and minimap cycles, and the slow life of the landscape (trees
// growing, spreading and burning, fields returning to grass, fish moving).
void CGameData::UpdateEnvironment() {
    if (g_worldUpdateDisabled != 0) {
        return;
    }
    // Every 64th pile: goods lying on the ground whose area wants that good
    // carried away get a carrier.
    for (std::uint32_t n = Tick() & (kPileStride - 1); n <= pile_high_water; n += kPileStride) {
        const Pile& pile = piles[n];
        if (pile.art != PileKind::Dropped) {
            continue;
        }
        const Area& area = areas[TileAt(this, pile.x, pile.y).area];
        if (area.goods_stored[Value(pile.good)] == 1 && pile.amount > pile.leaving) {
            DispatchPileCarrier(n);
        }
    }
    RunTimedEvents(this);
    UpdateSoldierStrength(this);
    // Reveal points run out.
    std::uint32_t i = 0;
    do {
        layout::RevealPoint& point = reveal_points[i];
        if (point.countdown > 0 && --point.countdown == 0) {
            point.active = 0;
        }
        ++i;
    } while (i <= static_cast<std::uint32_t>(reveal_point_high_water));
    const auto fastForwarding = [] { return g_fastForwarding != 0; };
    // Fog of war, 56 steps.
    bool resetFog = true;
    if (!fastForwarding()) {
        const std::uint32_t step = fog_cycle;
        if (step < kFogClearSteps) {
            ClearSightSlice(step);
        } else if (step - kFogBuildingStep < kFogMarkSteps) {
            MarkBuildingSight(step - kFogBuildingStep);
            if (step - kFogBuildingStep == 0) {
                MarkRevealPointsSight();
            }
        } else if (step - kFogSettlerStep < kFogMarkSteps) {
            MarkSettlerSight(step - kFogSettlerStep);
        } else {
            UpdateFogSlice(step - kFogUpdateStep);
        }
        resetFog = ++fog_cycle == kFogCycle;
    }
    if (resetFog) {
        fog_cycle = 0;
    }
    // Minimap, 64 steps.
    if (!fastForwarding()) {
        if (++minimap_cycle >= kMinimapCycle) {
            minimap_cycle = 0;
        }
        UpdateMinimapSlice(minimap_cycle);
    }
    // Landscape: size * size / 2000 tiles per step.
    auto tilesPerStep = [this] {
        const auto cells = static_cast<std::int32_t>(map_size * map_size);
        return static_cast<std::uint32_t>(cells / kTilesPerLandscapeStep);
    };
    if (tilesPerStep() != 0) {
        std::uint32_t done = 0;
        do {
            const std::uint32_t size = map_size;
            landscape_x += landscape_step;
            if (landscape_x >= size) {
                landscape_x -= size;
                if (++landscape_y >= size) {
                    landscape_y -= size;
                }
            }
            UpdateLandscapeTile(this);
            ++done;
        } while (done < tilesPerStep());
    }
    if (Tick() % kStatisticsInterval == 0) {
        ShiftStatistics();
    }
    map_effects.ExpireSome(Tick());
}

S3RE_METHOD(0x004e7810, CGameData::UpdateEnvironment);

}  // namespace s3re::game
