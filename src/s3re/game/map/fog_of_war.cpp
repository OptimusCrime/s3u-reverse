// Fog of war of the local player's team.
//
// Tile::sight says how well the local team sees a tile right now (0 = not at all). UpdateEnvironment runs a 56-step cycle
// over the map (not while fast-forwarding): steps 0..7 clear one eighth of the rows (ClearSightSlice), steps 8..23 mark the
// sight around every 16th building (step 8 also the reveal points), steps 24..39 around every 16th settler, steps 40..55 turn
// the sight of a sixteenth of the map into the drawn fog level (UpdateFogSlice). Around a centre each tile within `radius`
// gets max(sight, radius - distance + 1).
//
// A building or settler is skipped if its own tile is seen well enough already. Thieves stay unseen by allies; a building's
// guard and the parts of a seven-tile unit see nothing.
//
// Tile::draw_flags: bits 0..2 the fog level before, bits 3..5 the level now, 0x80 redraw. Where the sight ends, seen_object
// keeps what the team saw last (SeenObjectAt).

#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/settler_types.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using layout::Building;
using layout::MapOffset;
using layout::Pile;
using layout::Settler;
using layout::Tile;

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
constexpr std::uint32_t kFarSight = 30;  // own thieves, catapults, ships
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

Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) { return TileAtOffset(world, TileOffset(x, y)); }

std::int32_t LocalTeam(CGameData* world) { return (world->players + world->local_player)->team; }

std::int32_t TeamOf(CGameData* world, std::uint8_t owner) { return (world->players + owner)->team; }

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

// 0x518f20: Lets the local team see around the revealed spots (probably from a spell) during the fog of war cycle.
void CGameData::MarkRevealPointsSight() {
    constexpr std::int32_t kRadius = kRevealPointRadius;
    for (std::int32_t i = 0; i <= reveal_point_high_water; ++i) {
        const layout::RevealPoint& point = reveal_points[i];
        if (point.active == 0) {
            continue;
        }
        const std::int32_t x = point.x;
        const std::int32_t y = point.y;
        if (TileAt(this, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y)).sight >= kRadius) {
            continue;
        }
        for (const MapOffset* o = offsets; o->distance != kRadius; ++o) {
            const std::int32_t value = kRadius + 1 - o->distance;
            const std::int32_t tx = o->dx + x;
            const std::int32_t ty = o->dy + y;
            const auto size = static_cast<std::int32_t>(map_size);
            if (tx >= 0 && ty >= 0 && tx < size && ty < size) {
                Tile& tile = TileAt(this, static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty));
                if (static_cast<std::int32_t>(tile.sight) < value) {
                    tile.sight = static_cast<std::uint8_t>(value);
                }
            }
        }
    }
}

// 0x519fa0: Fog of war: the local team sees the land around its finished buildings (towers and a few others see
// farther); one sixteenth of the buildings per call.
void CGameData::MarkBuildingSight(std::uint32_t first) {
    const std::int32_t team = LocalTeam(this);
    for (std::uint32_t i = first; i <= building_high_water; i += kRecordStride) {
        const Building& building = buildings[i];
        if (building.owner == kNobody || building.buildup != 0 || TeamOf(this, building.owner) != team) {
            continue;
        }
        const bool garrisoned = building.garrison != 0;
        std::uint32_t radius = kBuildingSight;
        switch (building.art) {
        case B::LookoutTower: radius = kLookoutTowerSight; break;
        case B::SmallTower:
            if (garrisoned) {
                radius = kSmallTowerSight;
            }
            break;
        case B::LargeTower:
            if (garrisoned) {
                radius = kLargeTowerSight;
            }
            break;
        case B::Castle:
            if (garrisoned) {
                radius = kCastleSight;
            }
            break;
        default: break;
        }
        if (TileAt(this, building.x, building.y).sight < radius) {
            MarkSightAround(this, building.x, building.y, radius);
        }
    }
}

// 0x51a150: Fog of war: the local team sees the land around its settlers (some unit types see farther, some not at
// all); one sixteenth of the settlers per call.
void CGameData::MarkSettlerSight(std::uint32_t first) {
    const std::int32_t team = LocalTeam(this);
    for (std::uint32_t i = first; i <= settler_high_water; i += kRecordStride) {
        const Settler& settler = settlers[i];
        if (settler.owner == kNobody || TeamOf(this, settler.owner) != team) {
            continue;
        }
        std::uint32_t radius = kSettlerSight;
        switch (settler.art) {
        case S::Thief:
            // Allies don't see through another player's thief.
            if (settler.owner != static_cast<std::uint32_t>(local_player)) {
                continue;
            }
            radius = kFarSight;
            break;
        case S::Type37:
        case S::Type42: continue;
        case S::Donkey: radius = kDonkeySight; break;
        case S::Catapult:
        case S::TradeShip:
        case S::Ferry: radius = kFarSight; break;
        default: break;
        }
        if (TileAt(this, settler.x, settler.y).sight < radius - kSettlerSightSlack) {
            MarkSightAround(this, settler.x, settler.y, radius);
        }
    }
}

// 0x51d5f0: What the local team remembers seeing on a tile (a building with its construction stage, a pile, or a
// landscape object), stored for drawing the tile under the fog of war.
std::uint32_t CGameData::SeenObjectAt(std::uint32_t x, std::uint32_t y) {
    const Tile& tile = TileAt(this, x, y);
    std::uint16_t result = 0;
    if (tile.object_number != 0 && (tile.flags & layout::kTileHasBuilding) != 0) {
        const Building& b = buildings[tile.object_number];
        result = static_cast<std::uint16_t>(((Value(b.race) + 0x20) << 6) + Value(b.art));
        if (b.buildup != 0) {
            const std::int32_t progress = (b.buildup + 50 * b.site.materials_used) * 249;
            const std::int32_t total = b.site.materials_total * 50 + 4;
            const auto stage = static_cast<std::uint16_t>(progress / total);
            // (Exactly 120 and 180 get no stage bits.)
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
        const Pile& pile = piles[tile.object_number];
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

// 0x519010: Fog of war: turns the local team's current sight of a sixteenth of the map into the fog level that is
// drawn, remembering what was last seen on tiles that fall back into the fog.
void CGameData::UpdateFogSlice(std::uint32_t slice) {
    const bool revealed = g_revealMap != 0;
    auto rows = [this]() { return static_cast<std::uint32_t>(static_cast<std::int32_t>(map_size) / kFogSlices); };
    for (std::uint32_t x = 0; x < map_size; ++x) {
        for (std::uint32_t y = rows() * slice; y < rows() * (slice + 1); ++y) {
            Tile& tile = TileAt(this, x, y);
            std::uint32_t level = tile.sight;
            // draw_flags bits 3..5 (0x38) hold the previous level; 0x18 = level 3.
            if (revealed) {
                if (level <= kDimFogLevel && (tile.draw_flags & 0x38) >= 0x18) {
                    tile.seen_object = static_cast<std::uint16_t>(this->SeenObjectAt(x, y));
                }
                level = kMaxFogLevel;
            } else if (level > kMaxFogLevel) {
                level = kMaxFogLevel;
            } else if (level <= kDimFogLevel) {
                if ((tile.draw_flags & 0x38) >= 0x18) {
                    tile.seen_object = static_cast<std::uint16_t>(this->SeenObjectAt(x, y));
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

S3RE_METHOD(0x00518f20, CGameData::MarkRevealPointsSight);
S3RE_METHOD(0x00519fa0, CGameData::MarkBuildingSight);
S3RE_METHOD(0x0051a150, CGameData::MarkSettlerSight);
S3RE_METHOD(0x0051d5f0, CGameData::SeenObjectAt);
S3RE_METHOD(0x00519010, CGameData::UpdateFogSlice);

// Runs the whole 56-step fog cycle at once.

namespace {

constexpr std::uint32_t kSightSlices = 8;
constexpr std::uint32_t kFogSteps = 16;  // also the stride of the building and settler steps

}  // namespace

// 0x518e70: Computes the fog of war of the whole map at once (after a map was loaded), instead of spread over 56 game
// steps.
void CGameData::RebuildFogOfWar() {
    for (std::uint32_t slice = 0; slice < kSightSlices; ++slice) {
        ClearSightSlice(slice);
    }
    MarkRevealPointsSight();
    for (std::uint32_t first = 0; first < kFogSteps; ++first) {
        MarkBuildingSight(first);
    }
    for (std::uint32_t first = 0; first < kFogSteps; ++first) {
        MarkSettlerSight(first);
    }
    for (std::uint32_t slice = 0; slice < kFogSteps; ++slice) {
        UpdateFogSlice(slice);
    }
}

S3RE_METHOD(0x00518e70, CGameData::RebuildFogOfWar);

}  // namespace s3re::game
