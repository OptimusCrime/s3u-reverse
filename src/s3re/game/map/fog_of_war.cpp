// Fog of war of the local player's team.
//
// Tile::sight (+0xd) says how well the local team sees a tile right now
// (0 = not at all). UpdateEnvironment runs a 56-step cycle over the map
// (counter world+0x110a580, only while 0x7dfd30, the fast-forward flag, is
// clear): steps 0..7 clear one eighth of the rows (ClearSightSlice
// 0x518ec0, map_marks.cpp), steps 8..23 mark the sight around every 16th
// building (MarkBuildingSight; step 8 also the reveal points), steps
// 24..39 around every 16th settler (MarkSettlerSight), steps 40..55 turn
// the sight of a sixteenth of the map into the drawn fog level
// (UpdateFogSlice). Sight around a centre: for the offsets of the world's
// ring table (world+0x110a588, MapOffset, sorted by distance) up to the
// first entry with distance == radius, tile (x + dx, y + dy) gets
// max(sight, radius - distance + 1) (reveal points: 0x24 - distance).
// Teams: Player::team (+0xc) of the owner must equal the local
// player's.
//
// CGameData::MarkRevealPointsSight (0x00518f20): () for every active reveal
//   point 0..reveal_point_high_water (signed) whose own tile has sight <
//   35: radius 35 (0x23) around (x, y) with value 36 - distance, coordinates
//   checked signed against the map size, value compared signed. ret.
// CGameData::MarkBuildingSight (0x00519fa0): (first) buildings first,
//   first+16, ... <= building_high_water (unsigned) that are used, finished
//   (buildup == 0) and of the local team: radius 15; the lookout tower
//   (type 6) 55, the small tower / large tower / castle (15, 16, 18) with a
//   garrison 37 / 40 / 43. Only if the building's own tile has sight <
//   radius. Coordinates unsigned. ret 4.
// CGameData::MarkSettlerSight (0x0051a150): (first) the same for settlers
//   (step 16 too): radius 20; a thief (type 23) 30 for the local player's
//   own, skipped for others of the team (thieves stay unseen by allies);
//   donkeys (39) 10; catapults, trade ships and ferries (41, 43, 44) 30;
//   types 37 and 42 (a building's guard, the parts of a seven-tile unit)
//   never. Only if the own tile has sight < radius - 3. ret 4.
// CGameData::UpdateFogSlice (0x00519010): (slice 0..15) for every x and y
//   in [slice * s, (slice + 1) * s), s = map size / 16 (signed division,
//   re-read every step): level = min(sight, 7), or 2 for sight 0/1 when
//   draw_flags & 0x36; with 0x7dfd84 (whole map revealed) always 7. For
//   sight <= 2 and a previous level (draw_flags bits 3..5) >= 3, seen_object
//   (+0xe) = SeenObjectAt(x, y) (what the team saw last). draw_flags:
//   bits 3..5 = level; if it changed, bits 0..2 = the old level and 0x80
//   (redraw), else bits 0..2 = level. ret 4. EAX not used.
// CGameData::SeenObjectAt (0x0051d5f0): (x, y) -> AX: a building (flag 0x20,
//   object_number): (race + 0x20) << 6 + type, with bits 0x100/0x200/0x300
//   for construction progress ((buildup + 50 * b+0x20) * 249 / (50 * b+0x1f
//   + 4): < 60 -> 0, < 120 -> 0x100, 121..179 -> 0x200, 181..250 -> 0x300,
//   otherwise none); a pile: 0 if empty, else (amount + 0x40) << 6 + good;
//   no number: object + 0x1800 or 0; | 0x400 on terrain 0x1c (a worn
//   path). Only AX is
//   defined (both callers store AX). ret 8.
// All thiscall (ECX = world).

#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/settler_types.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/world.h"
#include "hooks.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).

namespace {

using layout::Building;
using layout::MapOffset;
using layout::Pile;
using layout::Settler;
using layout::Tile;

constexpr std::uintptr_t kSeenObjectAt = 0x0051d5f0;

using B = BuildingType;
using S = SettlerType;

constexpr std::uint8_t kNobody = 0xff;  // Building::owner / Settler::owner of a free record

// Sight radii (in rings of the offset table).
constexpr std::int32_t kRevealPointRadius = 35;  // 0x23; value 36 - distance
constexpr std::uint32_t kBuildingSight = 15;
constexpr std::uint32_t kLookoutTowerSight = 55;
constexpr std::uint32_t kSmallTowerSight = 37;
constexpr std::uint32_t kLargeTowerSight = 40;
constexpr std::uint32_t kCastleSight = 43;
constexpr std::uint32_t kSettlerSight = 20;
constexpr std::uint32_t kFarSight = 30;     // own thieves, catapults, ships
constexpr std::uint32_t kDonkeySight = 10;
constexpr std::uint32_t kSettlerSightSlack = 3;  // marked again only below radius - 3

// MarkBuildingSight / MarkSettlerSight handle every 16th record per call.
constexpr std::uint32_t kRecordStride = 16;

// UpdateFogSlice: the map is done in 16 slices; fog levels 0..7.
constexpr std::int32_t kFogSlices = 16;
constexpr std::uint32_t kMaxFogLevel = 7;
constexpr std::uint32_t kDimFogLevel = 2;  // at most this: the remembered picture is drawn

// SeenObjectAt: construction stage of a building, from its progress 0..249.
constexpr std::uint16_t kStageFirst = 60;
constexpr std::uint16_t kStageSecond = 120;
constexpr std::uint16_t kStageThird = 180;
constexpr std::uint16_t kStageLast = 250;

Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

std::int32_t LocalTeam(CGameData* world) {
    return (world->players + world->local_player)->team;
}

std::int32_t TeamOf(CGameData* world, std::uint8_t owner) {
    return (world->players + owner)->team;
}

// Building/settler variant: unsigned coordinates and values.
void MarkSightAround(CGameData* world, std::uint32_t x, std::uint32_t y, std::uint32_t radius) {
    for (const MapOffset* o = world->offsets; static_cast<std::uint32_t>(o->distance) != radius; ++o) {
        const std::uint32_t value = radius - static_cast<std::uint32_t>(o->distance) + 1;
        const std::uint32_t tx = static_cast<std::uint32_t>(o->dx) + x;
        const std::uint32_t ty = static_cast<std::uint32_t>(o->dy) + y;
        if (tx < world->map_size && ty < world->map_size) {
            Tile& tile = TileAt(world, tx, ty);
            if (tile.sight < value) {
                tile.sight = static_cast<std::uint8_t>(value);
            }
        }
    }
}

}  // namespace

using VoidFn = void(__fastcall*)(CGameData* world, void* edx);
using FirstFn = void(__fastcall*)(CGameData* world, void* edx, std::uint32_t first);

// Purpose: Lets the local team see around the revealed spots (probably from a spell) during the fog of war
// cycle.
void __fastcall CGameData_MarkRevealPointsSight(CGameData* world, void*) {
    constexpr std::int32_t kRadius = kRevealPointRadius;
    for (std::int32_t i = 0; i <= world->reveal_point_high_water; ++i) {
        const layout::RevealPoint& point = world->reveal_points[i];
        if (point.active == 0) {
            continue;
        }
        const std::int32_t x = point.x;
        const std::int32_t y = point.y;
        if (TileAt(world, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y)).sight >= kRadius) {
            continue;
        }
        for (const MapOffset* o = world->offsets; o->distance != kRadius; ++o) {
            const std::int32_t value = kRadius + 1 - o->distance;
            const std::int32_t tx = o->dx + x;
            const std::int32_t ty = o->dy + y;
            const auto size = static_cast<std::int32_t>(world->map_size);
            if (tx >= 0 && ty >= 0 && tx < size && ty < size) {
                Tile& tile = TileAt(world, static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty));
                if (static_cast<std::int32_t>(tile.sight) < value) {
                    tile.sight = static_cast<std::uint8_t>(value);
                }
            }
        }
    }
}

// Purpose: Fog of war: the local team sees the land around its finished buildings (towers and a few others
// see farther); one sixteenth of the buildings per call.
void __fastcall CGameData_MarkBuildingSight(CGameData* world, void*, std::uint32_t first) {
    const std::int32_t team = LocalTeam(world);
    for (std::uint32_t i = first; i <= world->building_high_water; i += kRecordStride) {
        const Building& building = world->buildings[i];
        if (building.owner == kNobody || building.buildup != 0 || TeamOf(world, building.owner) != team) {
            continue;
        }
        const bool garrisoned = building.garrison != 0;
        std::uint32_t radius = kBuildingSight;
        switch (building.art) {
        case B::LookoutTower: radius = kLookoutTowerSight; break;
        case B::SmallTower: if (garrisoned) radius = kSmallTowerSight; break;
        case B::LargeTower: if (garrisoned) radius = kLargeTowerSight; break;
        case B::Castle: if (garrisoned) radius = kCastleSight; break;
        default: break;
        }
        if (TileAt(world, building.x, building.y).sight < radius) {
            MarkSightAround(world, building.x, building.y, radius);
        }
    }
}

// Purpose: Fog of war: the local team sees the land around its settlers (some unit types see farther, some
// not at all); one sixteenth of the settlers per call.
void __fastcall CGameData_MarkSettlerSight(CGameData* world, void*, std::uint32_t first) {
    const std::int32_t team = LocalTeam(world);
    for (std::uint32_t i = first; i <= world->settler_high_water; i += kRecordStride) {
        const Settler& settler = world->settlers[i];
        if (settler.owner == kNobody || TeamOf(world, settler.owner) != team) {
            continue;
        }
        std::uint32_t radius = kSettlerSight;
        switch (settler.art) {
        case S::Thief:
            // Allies don't see through another player's thief.
            if (settler.owner != static_cast<std::uint32_t>(world->local_player)) {
                continue;
            }
            radius = kFarSight;
            break;
        case S::Type37:
        case S::Type42:
            continue;
        case S::Donkey: radius = kDonkeySight; break;
        case S::Catapult:
        case S::TradeShip:
        case S::Ferry: radius = kFarSight; break;
        default: break;
        }
        if (TileAt(world, settler.x, settler.y).sight < radius - kSettlerSightSlack) {
            MarkSightAround(world, settler.x, settler.y, radius);
        }
    }
}

// Purpose: What the local team remembers seeing on a tile (a building with its construction stage, a pile, or
// a landscape object), stored for drawing the tile under the fog of war.
std::uint32_t __fastcall CGameData_SeenObjectAt(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    const Tile& tile = TileAt(world, x, y);
    std::uint16_t result = 0;
    if (tile.object_number != 0 && (tile.flags & layout::kTileHasBuilding) != 0) {
        const Building& b = world->buildings[tile.object_number];
        result = static_cast<std::uint16_t>(((Value(b.race) + 0x20) << 6) + Value(b.art));
        if (b.buildup != 0) {
            const std::int32_t progress = (b.buildup + 50 * b.site.materials_used) * 249;
            const std::int32_t total = b.site.materials_total * 50 + 4;
            const auto stage = static_cast<std::uint16_t>(progress / total);
            // The gaps at exactly 120 and 180 (no stage bits) are the original's.
            if (stage < kStageFirst) {
                result = 0;
            } else if (stage < kStageSecond) {
                result |= 0x100;
            } else if (stage > kStageSecond && stage < kStageThird) {
                result |= 0x200;
            } else if (stage > kStageThird && stage <= kStageLast) {
                result |= 0x300;
            }
        }
    } else if (tile.object_number != 0) {
        const Pile& pile = world->piles[tile.object_number];
        if (pile.amount != 0) {
            result = static_cast<std::uint16_t>(Value(pile.good) + ((pile.amount + 0x40) << 6));
        }
    } else if (tile.object != 0) {
        result = static_cast<std::uint16_t>(tile.object + 0x1800);
    }
    if (tile.terrain == kTerrainWornPath) {
        result |= 0x400;
    }
    return result;
}

// Purpose: Fog of war: turns the local team's current sight of a sixteenth of the map into the fog level that
// is drawn, remembering what was last seen on tiles that fall back into the fog.
void __fastcall CGameData_UpdateFogSlice(CGameData* world, void*, std::uint32_t slice) {
    const auto seenObjectAt = S3RE_CALL(kSeenObjectAt, CGameData_SeenObjectAt);
    const bool revealed = g_revealMap != 0;
    auto rows = [world]() { return static_cast<std::uint32_t>(static_cast<std::int32_t>(world->map_size) / kFogSlices); };
    for (std::uint32_t x = 0; x < world->map_size; ++x) {
        for (std::uint32_t y = rows() * slice; y < rows() * (slice + 1); ++y) {
            Tile& tile = TileAt(world, x, y);
            std::uint32_t level = tile.sight;
            // draw_flags bits 3..5 (0x38) hold the previous level; 0x18 = level 3.
            if (revealed) {
                if (level <= kDimFogLevel && (tile.draw_flags & 0x38) >= 0x18) {
                    tile.seen_object = static_cast<std::uint16_t>(seenObjectAt(world, nullptr, x, y));
                }
                level = kMaxFogLevel;
            } else if (level > kMaxFogLevel) {
                level = kMaxFogLevel;
            } else if (level <= kDimFogLevel) {
                if ((tile.draw_flags & 0x38) >= 0x18) {
                    tile.seen_object = static_cast<std::uint16_t>(seenObjectAt(world, nullptr, x, y));
                }
                if (level < kDimFogLevel && (tile.draw_flags & 0x36) != 0) {
                    level = kDimFogLevel;
                }
                // The original re-reads 0x7dfd84 here (7 if set): unreachable
                // while no other thread changes it.
            }
            const std::uint8_t flags = tile.draw_flags;
            const std::uint32_t current = (flags >> 3) & 7;
            if (current == level) {
                tile.draw_flags = static_cast<std::uint8_t>((flags & 0xf8) + level);
            } else {
                tile.draw_flags = static_cast<std::uint8_t>(((flags & 0xc0) | 0x80) + (level << 3) + current);
            }
        }
    }
}

S3RE_HOOK(0x00518f20, CGameData_MarkRevealPointsSight, decltype(&CGameData_MarkRevealPointsSight), Original_CGameData_MarkRevealPointsSight,
          CGameData_MarkRevealPointsSight);
S3RE_HOOK(0x00519fa0, CGameData_MarkBuildingSight, decltype(&CGameData_MarkBuildingSight), Original_CGameData_MarkBuildingSight,
          CGameData_MarkBuildingSight);
S3RE_HOOK(0x0051a150, CGameData_MarkSettlerSight, decltype(&CGameData_MarkSettlerSight), Original_CGameData_MarkSettlerSight,
          CGameData_MarkSettlerSight);
using SeenFn = decltype(&CGameData_SeenObjectAt);
S3RE_HOOK(0x0051d5f0, CGameData_SeenObjectAt, SeenFn, Original_CGameData_SeenObjectAt, CGameData_SeenObjectAt);
S3RE_HOOK(0x00519010, CGameData_UpdateFogSlice, decltype(&CGameData_UpdateFogSlice), Original_CGameData_UpdateFogSlice,
          CGameData_UpdateFogSlice);

// CGameData::RebuildFogOfWar (0x00518e70): () thiscall, called twice by InitAfterMapLoad: runs the whole
//   56-step fog cycle at once: ClearSightSlice(0..7), MarkRevealPointsSight(), MarkBuildingSight(0..15),
//   MarkSettlerSight(0..15), UpdateFogSlice(0..15), each through its S3.EXE address. EAX not used.

namespace {

namespace fog_callee {
constexpr std::uintptr_t kClearSightSlice = 0x00518ec0;
constexpr std::uintptr_t kMarkBuildingSight = 0x00519fa0;
constexpr std::uintptr_t kMarkSettlerSight = 0x0051a150;
constexpr std::uintptr_t kUpdateFogSlice = 0x00519010;
}  // namespace fog_callee

constexpr std::uint32_t kSightSlices = 8;
constexpr std::uint32_t kFogSteps = 16;  // also the stride of the building and settler steps

}  // namespace

// Purpose: Computes the fog of war of the whole map at once (after a map was
// loaded), instead of spread over 56 game steps.
void __fastcall CGameData_RebuildFogOfWar(CGameData* world, void*) {
    for (std::uint32_t slice = 0; slice < kSightSlices; ++slice) {
        world->ClearSightSlice(slice);
    }
    world->MarkRevealPointsSight();
    for (std::uint32_t first = 0; first < kFogSteps; ++first) {
        world->MarkBuildingSight(first);
    }
    for (std::uint32_t first = 0; first < kFogSteps; ++first) {
        world->MarkSettlerSight(first);
    }
    for (std::uint32_t slice = 0; slice < kFogSteps; ++slice) {
        world->UpdateFogSlice(slice);
    }
}

S3RE_HOOK(0x00518e70, CGameData_RebuildFogOfWar, decltype(&CGameData_RebuildFogOfWar), Original_CGameData_RebuildFogOfWar,
          CGameData_RebuildFogOfWar);

}  // namespace s3re::game
