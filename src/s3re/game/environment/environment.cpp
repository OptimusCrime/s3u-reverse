// The per-step world maintenance CGameData::UpdateEnvironment (0x4e7810) and
// its small helpers.
//
// CGameData::DecayTraffic (0x00503980): (x, y): foot traffic (Tile +0x12)
//   decays: t -= (t + 7) >> 3 (byte arithmetic). On a building footprint
//   (flags & 8) a result of 7 becomes 8; elsewhere a result of 7 on a worn
//   path (terrain 0x1c) turns the tile back into grass (0x10) and marks it
//   for redrawing (draw_flags | 0x80). UpdateEnvironment calls it for one
//   tile per step (cursor world+0x2d2f4 / +0x2d2f8). ret 8, EAX not used.
// CGameData::UpdateEnvironment (0x004e7810): () the first world update of
//   every logic step (CLogicThread::Step). Nothing while
//   g_worldUpdateDisabled (0x7deb55). In order:
//   1. every 64th pile from g_gameTick & 63: a building pile (art 0xfe)
//      whose area's settings5 for its good is 1 and whose amount exceeds
//      its leaving count gets DispatchPileCarrier;
//   2. the timed events (the "timer" table world+0x36700, 1..high-water): the
//      countdown runs down; at 0 by type: 1 SpawnSpellEffects(p0..p4), 2
//      the spell itself (0x5480b0, p0..p4) and QueuePendingEvent(8, p1,
//      p2), 3 settler flags &= p1, 4 building request_flags = (p2 & flags)
//      | p1, 5 a building hit (hit points +0x38 -= p1, or
//      NotifyLocalPlayer 9 + CrushBuilding), 6 a catapult hit (settler
//      type 41, 0x29: health -= p1, or the unit and its seven tiles are
//      freed, map effects 0x544f80), 7 a ship hit (trade ship 43 / ferry
//      44, 0x2b / 0x2c: health or it sinks: list unlink, passengers freed
//      (ferry), cargo subtracted from the owner's tallies (trade ship),
//      notifications 10 / 11, map effects 0x545070); then the type is
//      cleared;
//   3. Player::soldier_strength from the gold (good 10) and, for the
//      Egyptians, the gems (28) on the piles of the player's areas,
//      g_activePlayerCount and damping;
//   4. the reveal points' countdowns;
//   5. the fog of war cycle and the minimap cycle (fog_of_war.cpp; both
//      skipped while g_fastForwarding, the fog counter then reset);
//   6. size * size / 2000 tiles of the landscape (cursor +0x2d2f4/+0x2d2f8
//      advanced by +0x2d2fc): fields back to grass, the object
//      life cycles (tree growth, seeding, burning and fire spreading with
//      Random), DecayTraffic, fish moving to a random water neighbour;
//   7. every 220 ticks ShiftStatistics, then MapEffects::ExpireSome.
//   The comments in the code give the details. Tile::object values (trees,
//   stones, fire, ...) stay hex: their ranges follow the sprite tables and
//   are not named yet. ret, EAX not used.
//   Known difference: the original sums the goods into two int32[20] on
//   its stack indexed by the area's player byte unchecked (a byte >= 20
//   overwrites its stack); ours uses 256 entries.
// thiscall (ECX = world).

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
#include "game/typed_fields.h"
#include "game/world.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/world_buffer.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CGameData_ClearSightSlice(CGameData* world, void*, std::uint32_t first);  // map/map_marks.cpp
// buildings/building_crush.cpp
std::uint32_t __fastcall CGameData_CrushBuilding(CGameData* world, void*, std::uint32_t number);
void __fastcall CGameData_DispatchPileCarrier(CGameData* world, void*, std::uint32_t number);  // economy/economy.cpp
// spells/spells.cpp
std::uint32_t __fastcall CGameData_ExecuteSpell(CGameData* world, void*, std::uint32_t player, std::int32_t x,
                                                std::int32_t y, std::uint32_t a4, std::uint32_t spell);
void __fastcall CGameData_MarkBuildingSight(CGameData* world, void*, std::uint32_t first);  // map/fog_of_war.cpp
void __fastcall CGameData_MarkRevealPointsSight(CGameData* world, void*);                   // map/fog_of_war.cpp
void __fastcall CGameData_MarkSettlerSight(CGameData* world, void*, std::uint32_t first);   // map/fog_of_war.cpp
std::uint32_t __fastcall CGameData_NotifyLocalPlayer(CGameData* world, void*, std::uint32_t player, std::uint32_t type,
                                                     std::uint32_t x, std::uint32_t y);  // world/notifications.cpp
void __fastcall CGameData_ShiftStatistics(CGameData* world, void*);                      // world/statistics.cpp
void __fastcall CGameData_SpawnSpellEffects(CGameData* world, void*, std::uint32_t, std::int32_t x, std::int32_t y,
                                            std::uint32_t, std::uint32_t spell);  // spells/spell_effects.cpp
// world/players.cpp
std::uint32_t __fastcall CGameData_SubtractPlayerCounter(CGameData* world, void*, std::uint32_t player,
                                                         std::uint32_t index, std::uint32_t amount);
// map/map.cpp
std::uint32_t __fastcall CGameData_TileScreenX(CGameData* world, void*, std::uint32_t x, std::uint32_t y);
// map/map.cpp
std::uint32_t __fastcall CGameData_TileScreenY(CGameData* world, void*, std::uint32_t x, std::uint32_t y);
std::uint32_t __fastcall CGameData_TransformTerrainAround(CGameData* world, void*, std::uint32_t kind, std::int32_t x,
                                                          std::int32_t y);                   // spells/spells_land.cpp
void __fastcall CGameData_UpdateFogSlice(CGameData* world, void*, std::uint32_t slice);      // map/fog_of_war.cpp
void __fastcall CGameData_UpdateMinimapSlice(CGameData* world, void*, std::uint32_t slice);  // map/minimap.cpp
// environment/map_effect_expiry.cpp
void __fastcall MapEffects_ExpireSome(layout::MapEffectTable* self, void*, std::uint32_t tick);
std::uint32_t __fastcall MapEffects_Spawn_544f80(layout::MapEffectTable* self, void*, std::uint32_t a1,
                                                 std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                                 std::uint32_t a5);  // environment/map_effects.cpp
std::uint32_t __fastcall MapEffects_Spawn_545070(layout::MapEffectTable* self, void*, std::uint32_t a1,
                                                 std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                                 std::uint32_t a5);  // environment/map_effects.cpp

using layout::Tile;

namespace {

// DecayTraffic: a path whose traffic falls to 7 grows back (a footprint
// tile keeps 8).
constexpr std::uint8_t kPathFades = 7;
constexpr std::uint8_t kFootprintTraffic = 8;

}  // namespace

using TileFn = void(__fastcall*)(CGameData* world, void* edx, std::uint32_t x, std::uint32_t y);

// Purpose: Lets the foot traffic on a tile fade, so that paths nobody walks any more grow back into grass.
void __fastcall CGameData_DecayTraffic(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAtOffset(world, TileOffset(x, y));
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

S3RE_HOOK(0x00503980, CGameData_DecayTraffic, TileFn, Original_CGameData_DecayTraffic, CGameData_DecayTraffic);

// ---------------------------------------------------------------------------
// CGameData::UpdateEnvironment
// ---------------------------------------------------------------------------

namespace {

using layout::Area;
using layout::Building;
using layout::Timer;
using layout::Pile;
using layout::Player;
using layout::Settler;
using U = std::uint32_t;

// Callees' S3.EXE addresses, called through S3RE_CALL (in the injected build
// Detours sends a call to our replacement; tests can stub them).
constexpr std::uintptr_t kDispatchPileCarrier = 0x005052c0;
constexpr std::uintptr_t kSpawnSpellEffects = 0x005474e0;
constexpr std::uintptr_t kExecuteSpell = 0x005480b0;
constexpr std::uintptr_t kQueuePendingEvent = 0x004e8ba0;
constexpr std::uintptr_t kNotifyLocalPlayer = 0x004fec10;
constexpr std::uintptr_t kCrushBuilding = 0x004d9250;
constexpr std::uintptr_t kTileScreenX = 0x00519610;
constexpr std::uintptr_t kTileScreenY = 0x00519640;
constexpr std::uintptr_t kSpawnCatapultHit = 0x00544f80;  // MapEffects::Spawn_544f80
constexpr std::uintptr_t kSpawnShipHit = 0x00545070;      // MapEffects::Spawn_545070
constexpr std::uintptr_t kSubtractPlayerCounter = 0x004ffb40;
constexpr std::uintptr_t kClearSightSlice = 0x00518ec0;
constexpr std::uintptr_t kMarkBuildingSight = 0x00519fa0;
constexpr std::uintptr_t kMarkRevealPointsSight = 0x00518f20;
constexpr std::uintptr_t kMarkSettlerSight = 0x0051a150;
constexpr std::uintptr_t kUpdateFogSlice = 0x00519010;
constexpr std::uintptr_t kUpdateMinimapSlice = 0x004fb520;
constexpr std::uintptr_t kIsOnMap = 0x005194e0;
constexpr std::uintptr_t kUnblockTile = 0x0051b770;
constexpr std::uintptr_t kRandom = 0x004feb70;
constexpr std::uintptr_t kSpellOnArea = 0x00548380;
constexpr std::uintptr_t kDecayTraffic = 0x00503980;
constexpr std::uintptr_t kRandomBelow6 = 0x00503880;
constexpr std::uintptr_t kNeighbourX = 0x00503700;
constexpr std::uintptr_t kNeighbourY = 0x00503730;
constexpr std::uintptr_t kShiftStatistics = 0x004ff470;
constexpr std::uintptr_t kExpireSome = 0x00545d40;
constexpr std::uintptr_t kDebugLogFn = 0x00428720;

using S = SettlerType;

constexpr std::uint8_t kNobody = 0xff;  // Settler::owner of a free record, Area::player of a free area

// The timed events (Timer::type).
constexpr std::uint8_t kEventSpellEffects = 1;
constexpr std::uint8_t kEventSpell = 2;
constexpr std::uint8_t kEventSettlerFlags = 3;
constexpr std::uint8_t kEventBuildingRequestFlags = 4;
constexpr std::uint8_t kEventBuildingHit = 5;
constexpr std::uint8_t kEventCatapultHit = 6;
constexpr std::uint8_t kEventShipHit = 7;

// QueuePendingEvent type 8: a tile (or a spell's area) changed and must be redrawn (probably).
constexpr U kPendingTileChanged = 8;

// NotifyLocalPlayer message types.
constexpr U kNoticeBuildingDestroyed = 9;
constexpr U kNoticeShipHit = 10;
constexpr U kNoticeShipSunk = 11;

// UpdateEnvironment's cycles.
constexpr U kPileStride = 64;              // every 64th pile per step
constexpr U kFogClearSteps = 8;            // ClearSightSlice 0..7
constexpr U kFogMarkSteps = 16;            // MarkBuildingSight / MarkSettlerSight 0..15 each
constexpr U kFogBuildingStep = kFogClearSteps;
constexpr U kFogSettlerStep = kFogBuildingStep + kFogMarkSteps;    // 24
constexpr U kFogUpdateStep = kFogSettlerStep + kFogMarkSteps;      // 40
constexpr U kFogCycle = kFogUpdateStep + 16;                       // 56 (0x38)
constexpr U kMinimapCycle = 64;
constexpr std::int32_t kTilesPerLandscapeStep = 2000;  // map tiles / 2000 per step
constexpr U kStatisticsInterval = 220;                 // 0xdc ticks
U Tick() {
    return g_gameTick;
}

Tile& TileAt(CGameData* world, U x, U y) {
    return TileAtOffset(world, TileOffset(x, y));
}

void DebugLog(const GameText& format) {
    S3RE_CALL(kDebugLogFn, Hooked_DebugLog)(format.c_str());
}

void DebugLog(const GameText& format, U value) {
    S3RE_CALL(kDebugLogFn, Hooked_DebugLog)(format.c_str(), value);
}

// Removes a settler from its owner's list of its type (prev/next links;
// the head is players[owner].settler_lists[type]).
void UnlinkSettler(CGameData* world, Settler& s, U type) {
    if (s.prev != 0) {
        world->settlers[s.prev].next = s.next;
    } else {
        world->players[s.owner].settler_lists[type] = s.next;
    }
    if (s.next != 0) {
        world->settlers[s.next].prev = s.prev;
    }
}

U ScreenX(CGameData* world, U x, U y) {
    return S3RE_CALL(kTileScreenX, CGameData_TileScreenX)(world, nullptr, x, y);
}

U ScreenY(CGameData* world, U x, U y) {
    return S3RE_CALL(kTileScreenY, CGameData_TileScreenY)(world, nullptr, x, y);
}

// Event type 5: a building hit (by a catapult stone, probably).
void BuildingHit(CGameData* world, const Timer& e) {
    const U number = e.params[0];
    Building& b = world->buildings[number];
    const U damage = e.params[1];
    if (b.hit_points >= damage) {
        b.hit_points = static_cast<std::uint16_t>(b.hit_points - damage);
    } else {
        S3RE_CALL(kNotifyLocalPlayer, CGameData_NotifyLocalPlayer)(world, nullptr, b.owner, kNoticeBuildingDestroyed,
                                                                   b.x, b.y);
        S3RE_CALL(kCrushBuilding, CGameData_CrushBuilding)(world, nullptr, number);
    }
    DebugLog(texts::kBuildingHit, e.params[1]);
}

// Event type 6: a catapult (the seven-tile unit, settler type 41) hit.
void CatapultHit(CGameData* world, const Timer& e) {
    Settler& s = world->settlers[e.params[0]];
    if (TypeOf(s) == S::Catapult) {
        const U damage = e.params[1];
        if (s.health >= damage) {
            s.health = static_cast<std::uint8_t>(s.health - damage);
        } else {
            UnlinkSettler(world, s, Value(S::Catapult));
            // The seven tiles of the unit: centre, (+1, 0), (0, +1), (+1, +1),
            // (-1, 0), (0, -1), (-1, -1). Their settlers are freed, then the
            // tiles' settler words cleared.
            static constexpr std::int32_t kTiles[7][2] = {{0, 0}, {1, 0}, {0, 1}, {1, 1}, {-1, 0}, {0, -1}, {-1, -1}};
            for (const auto& d : kTiles) {
                const Tile& t = TileAt(world, s.x + static_cast<U>(d[0]), s.y + static_cast<U>(d[1]));
                world->settlers[t.settler].owner = kNobody;
            }
            for (const auto& d : kTiles) {
                TileAt(world, s.x + static_cast<U>(d[0]), s.y + static_cast<U>(d[1])).settler = 0;
            }
            const U x = s.x;
            const U y = s.y;
            const U sy = ScreenY(world, x, y);
            const U sx = ScreenX(world, x, y);
            S3RE_CALL(kSpawnCatapultHit, MapEffects_Spawn_544f80)(&world->map_effects, nullptr, Tick(), sx, sy, x, y);
        }
    }
    DebugLog(texts::kCatapultHit, e.params[1]);
}

// Event type 7: a ship (a trade ship, or a ferry, which carries settlers) hit.
void ShipHit(CGameData* world, const Timer& e) {
    const U number = e.params[0];
    Settler& s = world->settlers[number];
    if ((TypeOf(s) == S::TradeShip || TypeOf(s) == S::Ferry) && s.owner != kNobody) {
        const U damage = e.params[1];
        if (s.health >= damage) {
            s.health = static_cast<std::uint8_t>(s.health - damage);
            S3RE_CALL(kNotifyLocalPlayer, CGameData_NotifyLocalPlayer)(world, nullptr, s.owner, kNoticeShipHit, s.x,
                                                                       s.y);
        } else {
            DebugLog(texts::kShipSinks);
            // A ferry is not unlinked: its next link chains its passengers.
            if (TypeOf(s) != S::Ferry) {
                UnlinkSettler(world, s, s.art);
            }
            if (TypeOf(s) == S::Ferry) {
                // The passengers' chain (next links) goes down with the ship.
                U current = s.next;
                while (current != 0) {
                    Settler& p = world->settlers[current];
                    p.owner = kNobody;
                    p.prev = 0;
                    const U next = p.next;
                    world->settlers[world->settlers[next].prev].next = 0;
                    current = next;
                }
                s.passengers = 0;
            }
            if (TypeOf(s) == S::TradeShip) {
                // Cargo: up to four (good, count) pairs, counts in nibbles
                // of +0x17 / +0x18, goods in the low bytes of +0x1c / +0x20.
                const auto subtract = S3RE_CALL(kSubtractPlayerCounter, CGameData_SubtractPlayerCounter);
                if ((s.cargo_amounts01 & 0x0f) != 0) {
                    subtract(world, nullptr, s.owner, s.saved_animation & 0xff, s.cargo_amounts01 & 0x0fu);
                }
                if ((s.cargo_amounts01 & 0xf0) != 0) {
                    subtract(world, nullptr, s.owner, (s.saved_animation >> 8) & 0xff, static_cast<U>(s.cargo_amounts01) >> 4);
                }
                if ((s.cargo_amounts23 & 0x0f) != 0) {
                    subtract(world, nullptr, s.owner, s.saved_counter & 0xffu, s.cargo_amounts23 & 0x0fu);
                }
                if ((s.cargo_amounts23 & 0xf0) != 0) {
                    subtract(world, nullptr, s.owner, static_cast<U>(s.saved_counter) >> 8, static_cast<U>(s.cargo_amounts23) >> 4);
                }
            }
            S3RE_CALL(kNotifyLocalPlayer, CGameData_NotifyLocalPlayer)(world, nullptr, s.owner, kNoticeShipSunk, s.x,
                                                                       s.y);
            const U x = s.x;
            const U y = s.y;
            const U sy = ScreenY(world, x, y);
            const U sx = ScreenX(world, x, y);
            S3RE_CALL(kSpawnShipHit, MapEffects_Spawn_545070)(&world->map_effects, nullptr, Tick(), sx, sy, x, y);
            TileAt(world, s.x, s.y).settler = 0;
            s.owner = kNobody;
        }
    }
    DebugLog(texts::kShipHit, e.params[1]);
}

void RunTimedEvents(CGameData* world) {
    for (U i = 1; i <= world->timer_high_water; ++i) {
        Timer& e = world->timers[i];
        if (e.type == 0) {
            continue;
        }
        if (e.countdown != 0) {
            --e.countdown;
        }
        if (e.countdown != 0) {
            continue;
        }
        switch (e.type) {
        case kEventSpellEffects:
            S3RE_CALL(kSpawnSpellEffects, CGameData_SpawnSpellEffects)(world, nullptr, e.params[0], e.params[1],
                                                                       e.params[2], e.params[3], e.params[4]);
            break;
        case kEventSpell:
            S3RE_CALL(kExecuteSpell, CGameData_ExecuteSpell)(world, nullptr, e.params[0], e.params[1], e.params[2],
                                                             e.params[3], e.params[4]);
            S3RE_CALL(kQueuePendingEvent, CGameData_QueuePendingEvent)(world, nullptr, kPendingTileChanged, e.params[1],
                                                                       e.params[2]);
            break;
        case kEventSettlerFlags:
            world->settlers[e.params[0]].flags &= static_cast<std::uint8_t>(e.params[1]);
            break;
        case kEventBuildingRequestFlags: {
            std::uint8_t& flags = world->buildings[e.params[0]].request_flags;
            flags = static_cast<std::uint8_t>((e.params[2] & flags) | e.params[1]);
            break;
        }
        case kEventBuildingHit:
            BuildingHit(world, e);
            break;
        case kEventCatapultHit:
            CatapultHit(world, e);
            break;
        case kEventShipHit:
            ShipHit(world, e);
            break;
        default:
            break;
        }
        e.type = 0;
    }
}

// Player::soldier_strength: base 1536 / (divisor + 4), plus 4 per unit of
// gold (Egyptians: 2 per gold and 8 per gem) on the piles of the player's
// areas; above 256 every further 64 count half (four times); halved, and
// with objectives enabled halved once more (* 50 / 100).
constexpr U kStrengthBase = 0x600;  // 1536
constexpr U kStrengthDivisorOffset = 4;
constexpr U kStrengthDampingSteps[] = {256, 320, 384, 448};  // 0x100, 0x140, 0x180, 0x1c0
constexpr U kObjectivesStrengthPercent = 50;

void UpdateSoldierStrength(CGameData* world) {
    // The original sums into two int32[20] on its stack, indexed by the
    // area's player byte unchecked; 256 entries here (the same for players
    // 0..19).
    U sums[256] = {};
    U extra[256] = {};
    const U areas = world->area_high_water;
    for (U n = 1; n <= areas; ++n) {
        const Area& a = world->areas[n];
        const std::uint8_t player = a.player;
        if (player == kNobody) {
            continue;
        }
        for (U pile = a.piles_by_goods[Value(Good::Gold)]; pile != 0; pile = world->piles[pile].next) {
            sums[player] += world->piles[pile].amount;
        }
        for (U pile = a.piles_by_goods[Value(Good::Gems)]; pile != 0; pile = world->piles[pile].next) {
            extra[player] += world->piles[pile].amount;
        }
    }
    for (U p = 0; p < layout::kPlayers; ++p) {
        Player& player = world->players[p];
        const U base = kStrengthBase / (g_activePlayerCount + kStrengthDivisorOffset);
        U value = RaceOf(player) == Race::Egyptian ? base + (sums[p] + extra[p] * 4) * 2 : base + sums[p] * 4;
        for (const U limit : kStrengthDampingSteps) {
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
bool IsCrop(std::uint8_t object) {
    return object >= kObjectGrainSown && object <= kObjectRiceDone;
}

// One tile of the landscape pass (the cursor was just advanced).
void UpdateLandscapeTile(CGameData* world) {
    auto x = [world] { return world->landscape_x; };
    auto y = [world] { return world->landscape_y; };
    auto object = [&]() -> std::uint8_t& { return TileAt(world, x(), y()).object; };
    const auto random = S3RE_CALL(kRandom, CGameData_Random);

    // A field (terrain 0x16) without crops (0x55..0x6f) around turns back into grass.
    if (TileAt(world, x(), y()).terrain == kTerrainField &&
        S3RE_CALL(kIsOnMap, CGameData_IsOnMap)(world, nullptr, x(), y()) != 0) {
        const U cx = x();
        const U cy = y();
        static constexpr std::int32_t kAround[7][2] = {{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, 1}};
        bool clear = true;
        for (const auto& d : kAround) {
            if (IsCrop(TileAt(world, cx + static_cast<U>(d[0]), cy + static_cast<U>(d[1])).object)) {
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
    if (object() >= g_objectAgeStart && object() <= kObjectLastGrowingTree) {
        std::uint8_t& o = object();
        const U r = random(world, nullptr);
        o = static_cast<std::uint8_t>((r & 1) + ((o + 0x4a) << 1));
    }
    if (object() >= kObjectFirstYoungTree && object() <= kObjectLastYoungTree) {
        object() = static_cast<std::uint8_t>(object() - 8);
    }
    // A sapling becomes a young tree of a random stage (0xe0..0xe4, 0xe6).
    if (object() == kObjectSapling) {
        U stage = (random(world, nullptr) & 0xffff) % 6;
        if (stage == 5) {
            stage = 6;
        }
        object() = static_cast<std::uint8_t>(stage - 0x20);
    }
    if (object() >= kObjectHive && object() <= kObjectHiveFull) {
        // Trees (0x44..0x52) among the first 201 ring offsets; one within
        // the first 19 is needed to go on.
        bool treeNear = false;
        U trees = 0;
        for (U i = 0; i <= 200; ++i) {
            const U tx = static_cast<U>(world->offsets[i].dx) + x();
            const U ty = static_cast<U>(world->offsets[i].dy) + y();
            if (S3RE_CALL(kIsOnMap, CGameData_IsOnMap)(world, nullptr, tx, ty) != 0) {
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
                S3RE_CALL(kUnblockTile, CGameData_UnblockTile)(world, nullptr, x(), y());
            }
        } else if (object() < kObjectHiveFull) {
            const U chance = trees < 10 ? trees * 10 : 100;
            const U roll = (random(world, nullptr) & 0xffff) % 0x63;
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
        S3RE_CALL(kUnblockTile, CGameData_UnblockTile)(world, nullptr, x(), y());
        S3RE_CALL(kQueuePendingEvent, CGameData_QueuePendingEvent)(world, nullptr, kPendingTileChanged, x(), y());
    }
    if (object() >= kObjectFireStart && object() <= kObjectFireLast) {
        ++object();
        if (object() == kObjectFireBurning) {
            S3RE_CALL(kSpellOnArea, CGameData_TransformTerrainAround)(world, nullptr, 0x20, x(), y());
        }
        // Fire spreads to trees (0x44..0x53) at ring offsets 19..60.
        for (U i = 19; i < 19 + 0x2a; ++i) {
            if ((random(world, nullptr) & 0xffff) <= 40000) {
                continue;
            }
            const U tx = static_cast<U>(world->offsets[i].dx) + x();
            const U ty = static_cast<U>(world->offsets[i].dy) + y();
            if (tx >= world->map_size || ty >= world->map_size) {
                continue;
            }
            Tile& t = TileAt(world, tx, ty);
            if (t.object >= kObjectFirstTree && t.object <= kObjectLastTree &&
                TileAt(world, tx + 1, ty + 1).settler == 0) {
                t.object = kObjectFireStart;
                S3RE_CALL(kQueuePendingEvent, CGameData_QueuePendingEvent)(world, nullptr, kPendingTileChanged, tx, ty);
            }
        }
    }
    S3RE_CALL(kDecayTraffic, CGameData_DecayTraffic)(world, nullptr, x(), y());
    // Fish (resources of kind 0, amount 1..15) move to a random neighbour in
    // the water.
    const std::uint8_t fish = TileAt(world, x(), y()).resources;
    if (fish <= kResourceMaxAmount && fish != 0) {
        const U direction = S3RE_CALL(kRandomBelow6, CGameData_RandomBelow6)(world, nullptr);
        const U nx = S3RE_CALL(kNeighbourX, NeighbourX)(x(), direction);
        const U ny = S3RE_CALL(kNeighbourY, NeighbourY)(y(), direction);
        if (nx < world->map_size && ny < world->map_size) {
            Tile& to = TileAt(world, nx, ny);
            if ((to.terrain & kTerrainClassMask) == kTerrainClassWater &&
                to.resources != kResourceMaxAmount) {
                ++to.resources;
                --TileAt(world, x(), y()).resources;
            }
        }
    }
    if ((random(world, nullptr) & 0xffff) > 50000) {
        if (object() >= kObjectSignNothing && object() <= kObjectLastSign) {
            object() = kObjectNone;
        }
    }
}

}  // namespace

using UpdateFn = void(__fastcall*)(CGameData* world, void* edx);

// Purpose: The first part of every simulation step: due timed events (spell effects, spells, catapult
// and ship hits, ...), the soldiers' strength, the fog of war and minimap cycles, and the slow life of the
// landscape (trees growing, spreading and burning, fields returning to grass, fish moving).
void __fastcall CGameData_UpdateEnvironment(CGameData* world, void*) {
    if (g_worldUpdateDisabled != 0) {
        return;
    }
    // Every 64th pile: goods lying on the ground whose area wants that good
    // carried away get a carrier.
    for (U n = Tick() & (kPileStride - 1); n <= world->pile_high_water; n += kPileStride) {
        const Pile& pile = world->piles[n];
        if (KindOf(pile) != PileKind::Dropped) {
            continue;
        }
        const Area& area = world->areas[TileAt(world, pile.x, pile.y).area];
        if ((&area.settings5[0])[pile.good] == 1 && pile.amount > pile.leaving) {
            S3RE_CALL(kDispatchPileCarrier, CGameData_DispatchPileCarrier)(world, nullptr, n);
        }
    }
    RunTimedEvents(world);
    UpdateSoldierStrength(world);
    // Reveal points run out.
    U i = 0;
    do {
        layout::RevealPoint& point = world->reveal_points[i];
        if (point.countdown > 0 && --point.countdown == 0) {
            point.active = 0;
        }
        ++i;
    } while (i <= static_cast<U>(world->reveal_point_high_water));
    const auto fastForwarding = [] { return g_fastForwarding != 0; };
    // Fog of war, 56 steps (unsigned compares: each range test is one compare).
    bool resetFog = true;
    if (!fastForwarding()) {
        const U step = world->fog_cycle;
        if (step < kFogClearSteps) {
            S3RE_CALL(kClearSightSlice, CGameData_ClearSightSlice)(world, nullptr, step);
        } else if (step - kFogBuildingStep < kFogMarkSteps) {
            S3RE_CALL(kMarkBuildingSight, CGameData_MarkBuildingSight)(world, nullptr, step - kFogBuildingStep);
            if (step - kFogBuildingStep == 0) {
                S3RE_CALL(kMarkRevealPointsSight, CGameData_MarkRevealPointsSight)(world, nullptr);
            }
        } else if (step - kFogSettlerStep < kFogMarkSteps) {
            S3RE_CALL(kMarkSettlerSight, CGameData_MarkSettlerSight)(world, nullptr, step - kFogSettlerStep);
        } else {
            S3RE_CALL(kUpdateFogSlice, CGameData_UpdateFogSlice)(world, nullptr, step - kFogUpdateStep);
        }
        resetFog = ++world->fog_cycle == kFogCycle;
    }
    if (resetFog) {
        world->fog_cycle = 0;
    }
    // Minimap, 64 steps.
    if (!fastForwarding()) {
        if (++world->minimap_cycle >= kMinimapCycle) {
            world->minimap_cycle = 0;
        }
        S3RE_CALL(kUpdateMinimapSlice, CGameData_UpdateMinimapSlice)(world, nullptr, world->minimap_cycle);
    }
    // Landscape: size * size / 2000 tiles per step.
    auto tilesPerStep = [world] {
        const auto cells = static_cast<std::int32_t>(world->map_size * world->map_size);
        return static_cast<U>(cells / kTilesPerLandscapeStep);
    };
    if (tilesPerStep() != 0) {
        U done = 0;
        do {
            const U size = world->map_size;
            world->landscape_x += world->landscape_step;
            if (world->landscape_x >= size) {
                world->landscape_x -= size;
                if (++world->landscape_y >= size) {
                    world->landscape_y -= size;
                }
            }
            UpdateLandscapeTile(world);
            ++done;
        } while (done < tilesPerStep());
    }
    if (Tick() % kStatisticsInterval == 0) {
        S3RE_CALL(kShiftStatistics, CGameData_ShiftStatistics)(world, nullptr);
    }
    S3RE_CALL(kExpireSome, MapEffects_ExpireSome)(&world->map_effects, nullptr, Tick());
}

S3RE_HOOK(0x004e7810, CGameData_UpdateEnvironment, UpdateFn, Original_CGameData_UpdateEnvironment,
          CGameData_UpdateEnvironment);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kTestWorld = offsetof(CGameData, tiles) + 0x40 * kTileRowBytes;

// Wrong: a footprint tile keeps 7.
void __fastcall WrongDecayTraffic(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    CGameData_DecayTraffic(world, nullptr, x, y);
    Tile& tile = world->tiles[x][y];
    if (tile.traffic == 8 && (tile.flags & layout::kTileBuildingFootprint) != 0) {
        tile.traffic = 7;
    }
}

void CompareDecay(test::Context& ctx, TileFn candidate, int cases) {
    test::WorldPair worlds(ctx, kTestWorld);
    for (int i = 0; i < cases; ++i) {
        const std::uint32_t x = ctx.rng().Below(0x40);
        const std::uint32_t y = ctx.rng().Below(0x300);
        const auto traffic = static_cast<std::uint8_t>(ctx.rng().Chance(1, 2) ? 7 + ctx.rng().Below(3) : ctx.rng().Below(256));
        const auto terrain = static_cast<std::uint8_t>(ctx.rng().Chance(1, 2) ? 0x1c : ctx.rng().Below(256));
        const auto flags = static_cast<std::uint8_t>(ctx.rng().Next32());
        worlds.Both([&](CGameData* w) {
            w->tiles[x][y].traffic = traffic;
            w->tiles[x][y].terrain = terrain;
            w->tiles[x][y].flags = flags;
        });
        Original_CGameData_DecayTraffic(worlds.original(), nullptr, x, y);
        candidate(worlds.ours(), nullptr, x, y);
        if (!worlds.Same(ctx, TileOffset(x, y), sizeof(Tile))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: (%u, %u) traffic %u", i, x, y, traffic);
            return;
        }
    }
    worlds.Checkpoint(ctx);
}

}  // namespace

S3RE_TEST(CGameData_DecayTraffic_MatchesOriginal) {
    CompareDecay(ctx, &CGameData_DecayTraffic, 50000);
}

S3RE_TEST(CGameData_DecayTraffic_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareDecay(probe, &WrongDecayTraffic, 5000);
    S3RE_EXPECT(probe.failures() > 0);
}

// ---------------------------------------------------------------------------
// UpdateEnvironment tests
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kFullWorld = sizeof(CGameData);

// Callees whose own tests cover them and which would need a consistent
// world: recorded instead of run (both versions must make the same calls).
void InstallEnvironmentStubs(test::CalleeStubs& stubs) {
    stubs.Install<1, kDispatchPileCarrier>();
    stubs.Install<5, kSpawnSpellEffects>();
    stubs.Install<5, kExecuteSpell>();
    stubs.Install<3, kQueuePendingEvent>();
    stubs.Install<4, kNotifyLocalPlayer>();
    stubs.Install<1, kCrushBuilding>();
    stubs.Install<5, kSpawnCatapultHit>();
    stubs.Install<5, kSpawnShipHit>();
    stubs.Install<3, kSubtractPlayerCounter>();
    stubs.Install<1, kClearSightSlice>();
    stubs.Install<1, kMarkBuildingSight>();
    stubs.Install<1, kMarkSettlerSight>();
    stubs.Install<1, kUpdateFogSlice>();
    stubs.Install<1, kUpdateMinimapSlice>();
    stubs.Install<2, kUnblockTile>();
    stubs.Install<3, kSpellOnArea>();
    stubs.Install<1, kExpireSome>();
}

struct Globals {
    U tick, fast, base;
    std::uint8_t disabled;
    static Globals Save() {
        return {g_gameTick, static_cast<U>(g_fastForwarding), g_activePlayerCount, g_worldUpdateDisabled};
    }
    void Restore() const {
        g_gameTick = tick;
        g_fastForwarding = static_cast<std::int32_t>(fast);
        g_activePlayerCount = base;
        g_worldUpdateDisabled = disabled;
    }
};

// A small consistent world: ring table, piles, timed events, areas with
// short pile lists, settlers for the hit events, reveal points, landscape.
void SetUpEnvironment(test::Context& ctx, test::WorldPair& worlds) {
    auto& rng = ctx.rng();
    CGameData* w = worlds.original();
    const U size = rng.Chance(1, 8) ? rng.Below(44) : 64 + rng.Below(321);
    w->map_size = size;
    // Ring table: every distance 0..64, offsets within the ring.
    U n = 0;
    for (std::int32_t d = 0; d <= 64; ++d) {
        const U count = d == 0 ? 1 : 1 + rng.Below(4 * static_cast<U>(d));
        for (U k = 0; k < count && n < 20000; ++k, ++n) {
            w->offsets[n].dx = d == 0 ? 0 : rng.Range(-d, d);
            w->offsets[n].dy = d == 0 ? 0 : rng.Range(-d, d);
            w->offsets[n].distance = d;
        }
    }
    // Landscape tiles: interesting objects, terrain and fish.
    const U span = size + 2 < layout::kMapRowTiles ? size + 2 : layout::kMapRowTiles;
    for (U x = 0; x < span; ++x) {
        for (U y = 0; y < span; ++y) {
            Tile& t = w->tiles[x][y];
            static constexpr std::uint8_t kObjects[] = {0, 0, 0x44, 0x4a, 0x52, 0x53, 0x54, 0x55, 0x5c, 0x5d, 0x5e,
                                                       0x66, 0x6e, 0x6f, 0xb8, 0xcf, 0xd0, 0xd7, 0xd8, 0xdf, 0xe0,
                                                       0xe7, 0xe8, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xfc, 0xfd,
                                                       0xfe};
            t.object = rng.Chance(1, 4) ? static_cast<std::uint8_t>(rng.Next32())
                                        : kObjects[rng.Below(sizeof(kObjects))];
            t.terrain = rng.Chance(1, 3) ? 0x16 : static_cast<std::uint8_t>(rng.Chance(1, 2) ? rng.Below(16) : rng.Next32());
            t.resources = static_cast<std::uint8_t>(rng.Chance(1, 2) ? rng.Below(17) : rng.Next32());
            t.settler = static_cast<std::uint16_t>(rng.Chance(1, 2) ? 0 : 1 + rng.Below(31999));
            t.area = static_cast<std::uint16_t>(rng.Below(300));
        }
    }
    w->landscape_x = size != 0 ? rng.Below(size) : 0;
    w->landscape_y = size != 0 ? rng.Below(size) : 0;
    w->landscape_step = 1 + rng.Below(size + 1);  // (the game uses a step below the map size)
    // Piles (building piles, art 0xfe, on the map).
    w->pile_high_water = rng.Below(1500);
    for (U p = 0; p <= w->pile_high_water; ++p) {
        Pile& pile = w->piles[p];
        pile.art = rng.Chance(1, 2) ? 0xfe : static_cast<std::uint8_t>(rng.Next32());
        pile.good = static_cast<std::uint8_t>(rng.Below(36));
        pile.x = static_cast<std::uint16_t>(rng.Below(span));
        pile.y = static_cast<std::uint16_t>(rng.Below(span));
        pile.next = 0;
    }
    // Areas: settings5 values 0..2, short pile lists of gold and gems.
    w->area_high_water = rng.Below(300);
    U nextListPile = 2000;  // distinct piles, so that no list loops
    for (U a = 0; a < 300; ++a) {
        Area& area = w->areas[a];
        area.player = static_cast<std::uint8_t>(rng.Chance(1, 4) ? 0xff : rng.Below(20));
        for (auto& s : area.settings5) {
            s = static_cast<std::uint8_t>(rng.Below(3));
        }
        for (U good : {U{Value(Good::Gold)}, U{Value(Good::Gems)}}) {
            U head = 0;
            for (U k = rng.Below(4); k > 0; --k) {
                const U pile = nextListPile++;
                w->piles[pile].next = static_cast<std::uint16_t>(head);
                head = pile;
            }
            area.piles_by_goods[good] = static_cast<std::uint16_t>(head);
        }
    }
    for (U p = 0; p < layout::kPlayers; ++p) {
        w->players[p].race = static_cast<std::int32_t>(rng.Below(5));
    }
    w->objectives_enabled = static_cast<std::uint8_t>(rng.Chance(1, 3) ? 1 : 0);
    // Settler links stay inside the record array (the hit events follow them).
    for (Settler& s : w->settlers) {
        s.prev = static_cast<std::uint16_t>(rng.Below(32000));
        s.next = static_cast<std::uint16_t>(rng.Below(32000));
    }
    // Timed events.
    w->timer_high_water = rng.Below(300);
    U nextPassenger = 30000;  // passengers come from their own range, so that no chain loops
    for (U e = 1; e <= w->timer_high_water; ++e) {
        Timer& effect = w->timers[e];
        effect.type = static_cast<std::uint16_t>(rng.Below(9));
        effect.countdown = static_cast<std::uint16_t>(rng.Below(3));
        effect.params[0] = static_cast<std::uint16_t>(effect.type == 4 || effect.type == 5 ? rng.Below(4000)
                                                                                           : 1 + rng.Below(29999));
        effect.params[1] = static_cast<std::uint16_t>(rng.Chance(1, 2) ? rng.Below(300) : rng.Next32());
        effect.params[2] = static_cast<std::uint16_t>(rng.Next32());
        for (U k = 3; k < 8; ++k) {
            effect.params[k] = static_cast<std::uint16_t>(rng.Next32());
        }
        if (effect.type == 6 || effect.type == 7) {
            // A unit on the map; ferries carry a chain of passengers.
            Settler& s = w->settlers[effect.params[0]];
            static constexpr std::uint8_t kArts[] = {Value(S::Catapult), Value(S::TradeShip), Value(S::Ferry),
                                                     Value(S::Digger)};
            s.art = kArts[rng.Below(4)];
            s.owner = static_cast<std::uint8_t>(rng.Chance(1, 6) ? 0xff : rng.Below(20));
            s.x = static_cast<std::uint16_t>(1 + rng.Below(span > 3 ? span - 2 : 1));
            s.y = static_cast<std::uint16_t>(1 + rng.Below(span > 3 ? span - 2 : 1));
            s.health = static_cast<std::uint8_t>(rng.Next32());
            U chain = 0;
            for (U k = rng.Below(4); k > 0; --k) {
                const U p = nextPassenger < 32000 ? nextPassenger++ : 0;
                if (p == 0) {
                    break;
                }
                w->settlers[p].next = static_cast<std::uint16_t>(chain);
                chain = p;
            }
            s.next = static_cast<std::uint16_t>(s.art == Value(S::Ferry) ? chain : rng.Below(32000));
        }
    }
    // Reveal points.
    w->reveal_point_high_water = static_cast<std::int32_t>(rng.Below(50));
    for (auto& point : w->reveal_points) {
        point.countdown = rng.Range(-2, 3);
        point.x = static_cast<std::int32_t>(rng.Below(span));
        point.y = static_cast<std::int32_t>(rng.Below(span));
    }
    w->fog_cycle = rng.Below(0x38);
    w->minimap_cycle = rng.Chance(1, 8) ? rng.Next32() : rng.Below(0x40);
    std::memcpy(worlds.oursBytes(), worlds.originalBytes(), kFullWorld);
    g_gameTick = rng.Chance(1, 4) ? 220 * rng.Below(1000) : rng.Next32();
    g_fastForwarding = rng.Chance(1, 5) ? 1 : 0;
    g_activePlayerCount = rng.Below(20);
    g_worldUpdateDisabled = static_cast<std::uint8_t>(rng.Chance(1, 20) ? 1 : 0);
}

void CompareEnvironment(test::Context& ctx, UpdateFn candidate, int cases) {
    const Globals saved = Globals::Save();
    test::WorldPair worlds(ctx, kFullWorld);
    test::CalleeStubs stubs;
    InstallEnvironmentStubs(stubs);
    DebugLogRecorder logs;
    for (int i = 0; i < cases; ++i) {
        SetUpEnvironment(ctx, worlds);
        logs.Take();
        stubs.SetWorld(worlds.original());
        Original_CGameData_UpdateEnvironment(worlds.original(), nullptr);
        const std::vector<test::StubCall> expectedCalls = stubs.Take();
        const std::vector<DebugLogCall> expectedLogs = logs.Take();
        stubs.SetWorld(worlds.ours());
        candidate(worlds.ours(), nullptr);
        const std::vector<test::StubCall> actualCalls = stubs.Take();
        const std::vector<DebugLogCall> actualLogs = logs.Take();
        if (!S3RE_EXPECT(expectedCalls == actualCalls) || !S3RE_EXPECT(expectedLogs == actualLogs) ||
            !worlds.Checkpoint(ctx)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: size %u, calls %u/%u, logs %u/%u", i,
                     worlds.original()->map_size, static_cast<U>(expectedCalls.size()),
                     static_cast<U>(actualCalls.size()), static_cast<U>(expectedLogs.size()),
                     static_cast<U>(actualLogs.size()));
            break;
        }
    }
    saved.Restore();
}

// Wrong: the Egyptians' soldiers ignore the gems.
void __fastcall WrongUpdateEnvironment(CGameData* world, void*) {
    std::int32_t races[layout::kPlayers];
    for (U p = 0; p < layout::kPlayers; ++p) {
        races[p] = world->players[p].race;
        if (races[p] == Value(Race::Egyptian)) {
            world->players[p].race = Value(Race::Roman);
        }
    }
    CGameData_UpdateEnvironment(world, nullptr);
    for (U p = 0; p < layout::kPlayers; ++p) {
        world->players[p].race = races[p];
    }
}

}  // namespace

S3RE_TEST(CGameData_UpdateEnvironment_MatchesOriginal) {
    CompareEnvironment(ctx, &CGameData_UpdateEnvironment, 150);
}

S3RE_TEST(CGameData_UpdateEnvironment_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareEnvironment(probe, &WrongUpdateEnvironment, 60);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
