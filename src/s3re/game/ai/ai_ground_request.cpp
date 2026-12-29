// HOUSE_GROUND_REQUEST_NOTE's site search (computer players, session 54;
// the unnamed source file between Rainer\compGlobs.cpp and
// CompHouseReq.cpp, re/computer_players.md). HOUSE_GROUND_REQUEST_AGENT::
// WorkOnNote 0x576530 walks the note's spiral around the requested place
// and, on each of the player's tiles, asks CheckAndImproveSite. All three
// are thiscall on the note (HouseGroundRequestNote); the computer player's
// globals g_aiPlayer, g_aiPlayerNumber and g_aiPlayerSetup are set.
//
//   0x005760d0 CheckSite(const u16* x, const u16* y), ret 8: AL = 0 unless
//              the tile is the player's (AI::TileOwner 0x599570, 16-bit
//              compare with g_aiPlayerNumber) and, by the note's building
//              type (+0x1c; jump table 0x57635c):
//              - mines (coal, gold, iron, sulfur, gems): AI::ResourceAmountNear
//                0x571fa0 of the mine's resource (0x10, 0x30, 0x20, 0x50,
//                0x40) is at least g_aiPlayerSetup->min_mine_resources;
//              - fields: TileDistance 0x4ff320 from the request's place
//                (+0x1e, +0x20) is at least a work radius: the distance of
//                map offset 150 (vineyard), 300 + 5 (farm) or 400 + 3 (rice
//                farm);
//              then AL = CGameData::CheckBuildingSite 0x4d99e0(x, y, type,
//              player, 0) on g_aiPlayer->world (0 = impossible); 0 if the
//              player has a building of the type within g_aiSameTypeDistance
//              [type] (if not 0; AI::HasBuildingNear 0x571d90); for all but
//              mines (AI::SiteKindOf 0x58ed70 = 4), 0 if one of the
//              player's finished field buildings (SiteKindOf 5, AI::
//              GetBuilding 0x58e170 from id 1 to its end flag) has its work
//              point closer than its work radius + 4 (offset 150 / 300 /
//              400). Else AL = the site value. Only AL is meaningful (the
//              caller tests AL; the upper bytes are the callees' leftovers).
//   0x00575df0 CheckAndImproveSite(): v = CheckSite at the spiral position
//              (+0x2c, +0x2e); 0 -> EAX = 0. Mines: among the first 100
//              map offsets around it (on the map: unsigned < map size), the
//              place where CheckBuildingSite(.., mode 0) is not 0 and the
//              mine's resource summed over the first 64 offsets around it
//              (Tile::resources kind == the mine's, amounts) is the largest
//              (the first of equals); none above 0 -> EAX = 0 and nothing
//              stored. A small tower, or v <= 2: the spiral position
//              itself. Others: among the first 150 offsets, the first
//              place whose CheckSite is 1 or 2, else the one with the
//              lowest CheckSite value below v (the first of equals), else
//              the spiral position. The place goes to +0x2c / +0x2e, EAX =
//              1.
//   0x005763a0 NextSpiralPosition(): moves the spiral (+0x2c, WrappedPos::
//              Step 0x597110) on by one tile: the first call steps in
//              direction 4 to ring 1; then along side +0x3e (0..5) of ring
//              +0x3c, step +0x40; after 6 sides the next ring (again a
//              step in direction 4); EAX = 0 (and no step) once the ring
//              reaches +0x42 (the maximum radius), else 1.

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/resources.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kMapRowTiles;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall AI_ResourceAmountNear(std::uint32_t x, std::uint32_t y, std::uint32_t kind);  // ai/ai_land_queries.cpp
std::uint32_t __fastcall AI_TileOwner(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_small_helpers.cpp
std::uint32_t __fastcall AI_HasBuildingNear(std::uint32_t type, std::uint32_t x, std::uint32_t y, std::uint32_t distance, std::uint32_t player);  // ai/ai_site_queries.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kTileOwner = 0x00599570;           // AI::TileOwner (fastcall, pointers)
constexpr std::uintptr_t kResourceAmountNear = 0x00571fa0;  // AI::ResourceAmountNear (fastcall x, y, kind)
constexpr std::uintptr_t kTileDistance = 0x004ff320;        // TileDistance (stdcall, ECX = world)
constexpr std::uintptr_t kCheckBuildingSite = 0x004d99e0;   // CGameData::CheckBuildingSite (thiscall)
constexpr std::uintptr_t kHasBuildingNear = 0x00571d90;     // AI::HasBuildingNear (fastcall)

// AI::SiteKindOf's kinds used here.
constexpr std::uint8_t kSiteKindMine = 4;
constexpr std::uint8_t kSiteKindField = 5;

// Field work radii: the distance of these map offsets (sorted by distance).
constexpr std::size_t kVineyardRadiusOffset = 150;
constexpr std::size_t kFarmRadiusOffset = 300;
constexpr std::size_t kRiceFarmRadiusOffset = 400;
constexpr std::uint32_t kFarmCentreMargin = 5;      // CheckSite: from the request's place
constexpr std::uint32_t kRiceFarmCentreMargin = 3;
constexpr std::uint32_t kFieldMargin = 4;           // from another field building's work point

constexpr std::uint32_t kMineCandidates = 100;   // CheckAndImproveSite: offsets tried for a mine
constexpr std::uint32_t kMineArea = 64;          // offsets summed around each
constexpr std::uint32_t kSiteCandidates = 150;   // offsets tried for other buildings
constexpr std::uint8_t kGoodEnoughSite = 3;      // CheckSite values below this are taken at once

constexpr std::uint16_t kRingDirection = 4;      // WrappedPos::Step: to the next ring (x-1, y-1)
constexpr std::uint16_t kSpiralSides = 6;

std::uint32_t OffsetDistance(std::size_t offset) {
    const CGameData* world = g_aiWorld;
    return static_cast<std::uint32_t>(world->offsets[offset].distance);
}

// The resource a mine type digs, 0 for other types (jump tables 0x57635c /
// 0x576094).
std::uint8_t MineResource(std::uint16_t type) {
    using B = BuildingType;
    switch (type) {
    case Value(B::CoalMine): return kResourceCoal;
    case Value(B::GoldMine): return kResourceGold;
    case Value(B::IronMine): return kResourceIron;
    case Value(B::SulfurMine): return kResourceSulfur;
    case Value(B::GemMine): return kResourceGems;
    default: return 0;
    }
}

std::uint32_t Distance(std::uint32_t x0, std::uint32_t y0, std::uint32_t x1, std::uint32_t y1) {
    return S3RE_CALL(kTileDistance, TileDistance)(x0, y0, x1, y1);
}

// 0x5760f9..0x576214: the type's own conditions before CheckBuildingSite.
bool MeetsTypeConditions(const HouseGroundRequestNote& note, std::uint16_t x, std::uint16_t y) {
    using B = BuildingType;
    const std::uint16_t type = note.building_type;
    if (const std::uint8_t resource = MineResource(type); resource != 0) {
        const auto amount = static_cast<std::uint16_t>(S3RE_CALL(kResourceAmountNear, AI_ResourceAmountNear)(x, y, resource));
        return amount >= g_aiPlayerSetup.get()->min_mine_resources;
    }
    std::uint32_t radius = 0;
    switch (type) {
    case Value(B::Vineyard): radius = OffsetDistance(kVineyardRadiusOffset); break;
    case Value(B::Farm): radius = OffsetDistance(kFarmRadiusOffset) + kFarmCentreMargin; break;
    case Value(B::RiceFarm): radius = OffsetDistance(kRiceFarmRadiusOffset) + kRiceFarmCentreMargin; break;
    default: return true;
    }
    return Distance(note.x, note.y, x, y) >= radius;
}

// 0x5762ab..0x57634b: whether one of the player's finished fields works
// within its radius + 4 of the place.
bool NearOwnFieldWork(std::uint16_t x, std::uint16_t y) {
    using B = BuildingType;
    std::uint32_t end = 0;
    for (std::uint32_t id = 1; end == 0; ++id) {
        const layout::Building* building = ai::BuildingOf(id, &end);
        if (building == nullptr || building->owner != g_aiPlayerNumber || building->buildup != 0 ||
            ai::SiteKindOf(Value(building->art)) != kSiteKindField) {
            continue;
        }
        std::uint32_t radius = 0;
        switch (building->art) {
        case B::Vineyard: radius = OffsetDistance(kVineyardRadiusOffset) + kFieldMargin; break;
        case B::Farm: radius = OffsetDistance(kFarmRadiusOffset) + kFieldMargin; break;
        case B::RiceFarm: radius = OffsetDistance(kRiceFarmRadiusOffset) + kFieldMargin; break;
        default: break;  // not reached: SiteKindOf gives 5 for these three only
        }
        if (Distance(building->work_x, building->work_y, x, y) < radius) {
            return true;
        }
    }
    return false;
}

}  // namespace

std::uint32_t __fastcall HOUSE_GROUND_REQUEST_NOTE_CheckSite(s3re::game::ai::HouseGroundRequestNote* self, void* edx, const void* x, const void* y);
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_NOTE_CheckAndImproveSite(s3re::game::ai::HouseGroundRequestNote* self, void* edx);
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_NOTE_NextSpiralPosition(s3re::game::ai::HouseGroundRequestNote* self, void* edx);

using CheckSiteFn = decltype(&HOUSE_GROUND_REQUEST_NOTE_CheckSite);
S3RE_HOOK(0x005760d0, HOUSE_GROUND_REQUEST_NOTE_CheckSite, CheckSiteFn, Original_HOUSE_GROUND_REQUEST_NOTE_CheckSite,
          HOUSE_GROUND_REQUEST_NOTE_CheckSite);
S3RE_HOOK(0x00575df0, HOUSE_GROUND_REQUEST_NOTE_CheckAndImproveSite, decltype(&HOUSE_GROUND_REQUEST_NOTE_CheckAndImproveSite),
          Original_HOUSE_GROUND_REQUEST_NOTE_CheckAndImproveSite, HOUSE_GROUND_REQUEST_NOTE_CheckAndImproveSite);
S3RE_HOOK(0x005763a0, HOUSE_GROUND_REQUEST_NOTE_NextSpiralPosition, decltype(&HOUSE_GROUND_REQUEST_NOTE_NextSpiralPosition),
          Original_HOUSE_GROUND_REQUEST_NOTE_NextSpiralPosition, HOUSE_GROUND_REQUEST_NOTE_NextSpiralPosition);

// Purpose: Rates a tile as the place for the building a computer player
// asked ground for: 0 if it can't go there (not the player's land, too few
// resources for a mine, too close to its fields or to a building of the
// same type), else how much earth would have to be moved (lower is
// better).
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_NOTE_CheckSite(HouseGroundRequestNote* self, void* /*edx*/, const void* xArg,
                                                             const void* yArg) {
    const auto& note = *self;
    const auto* xPointer = static_cast<const std::uint16_t*>(xArg);
    const auto* yPointer = static_cast<const std::uint16_t*>(yArg);
    const auto owner = static_cast<std::uint16_t>(S3RE_CALL(kTileOwner, AI_TileOwner)(xPointer, yPointer));
    if (owner != g_aiPlayerNumber) {
        return 0;
    }
    const std::uint16_t x = *xPointer, y = *yPointer;
    if (!MeetsTypeConditions(note, x, y)) {
        return 0;
    }
    const std::uint16_t type = note.building_type;
    const auto value = static_cast<std::uint8_t>(
        g_aiPlayer.get()->world->CheckBuildingSite(x, y, type, g_aiPlayerNumber, 0));
    if (value == 0) {
        return 0;
    }
    const std::uint16_t distance = g_aiSameTypeDistance[note.building_type];  // the type read again
    if (distance != 0 &&
        S3RE_CALL(kHasBuildingNear, AI_HasBuildingNear)(type, x, y, distance, g_aiPlayerNumber) != 0) {
        return 0;
    }
    if (ai::SiteKindOf(type) == kSiteKindMine) {
        return value;
    }
    return NearOwnFieldWork(x, y) ? 0 : value;
}

namespace {

// 0x575e91..0x575fa2: the best mine place among the first 100 offsets
// around (x, y); false if none has any of the resource.
bool FindBestMinePlace(const HouseGroundRequestNote& note, std::uint16_t x, std::uint16_t y, std::uint8_t resource,
                       std::uint32_t& bestX, std::uint32_t& bestY) {
    std::uint32_t bestSum = 0;
    for (std::size_t k = 0; k < kMineCandidates; ++k) {
        CGameData* world = g_aiWorld;
        const std::uint32_t placeX = static_cast<std::uint32_t>(world->offsets[k].dx) + x;
        const std::uint32_t placeY = static_cast<std::uint32_t>(world->offsets[k].dy) + y;
        if (placeX >= world->map_size || placeY >= world->map_size) {
            continue;
        }
        if (g_aiPlayer.get()->world
                ->CheckBuildingSite(placeX, placeY, note.building_type, g_aiPlayerNumber, 0) == 0) {
            continue;
        }
        world = g_aiWorld;  // read again after the call
        std::uint32_t sum = 0;
        for (std::size_t j = 0; j < kMineArea; ++j) {
            const std::uint32_t tileX = static_cast<std::uint32_t>(world->offsets[j].dx) + placeX;
            const std::uint32_t tileY = static_cast<std::uint32_t>(world->offsets[j].dy) + placeY;
            if (tileX >= world->map_size || tileY >= world->map_size) {
                continue;
            }
            const std::uint8_t resources = (&world->tiles[0][0])[tileX * kMapRowTiles + tileY].resources;
            if ((resources & kResourceKindMask) == resource) {
                sum += resources & kResourceAmountMask;
            }
        }
        if (sum > bestSum) {
            bestSum = sum;
            bestX = placeX;
            bestY = placeY;
        }
    }
    return bestSum != 0;
}

// 0x575fd0..0x576068: a better place among the first 150 offsets around
// (x, y): the first rated 1 or 2, else the lowest rating below `value`.
void FindBetterPlace(ai::HouseGroundRequestNote* self, std::uint16_t x, std::uint16_t y, std::uint8_t value, std::uint32_t& bestX,
                     std::uint32_t& bestY) {
    std::uint8_t best = value;
    for (std::size_t k = 0; k < kSiteCandidates; ++k) {
        const CGameData* world = g_aiWorld;
        const std::uint32_t placeX = static_cast<std::uint32_t>(world->offsets[k].dx) + x;
        const std::uint32_t placeY = static_cast<std::uint32_t>(world->offsets[k].dy) + y;
        if (placeX >= world->map_size || placeY >= world->map_size) {
            continue;
        }
        // CheckSite reads the words of these dwords
        const std::uint32_t copyX = placeX, copyY = placeY;
        const auto rating = static_cast<std::uint8_t>(
            self->CheckSite(&copyX, &copyY));
        if (rating == 0) {
            continue;
        }
        if (rating < kGoodEnoughSite) {
            bestX = placeX;
            bestY = placeY;
            return;
        }
        if (rating < best) {
            best = rating;
            bestX = placeX;
            bestY = placeY;
        }
    }
}

}  // namespace

// Purpose: Checks the computer player's current candidate place for a
// requested building and looks around it for a better one (the richest
// spot for a mine, a flatter one for other buildings); stores the place and
// returns 1 if the building can go there.
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_NOTE_CheckAndImproveSite(HouseGroundRequestNote* self, void* /*edx*/) {
    auto& note = *self;
    // CheckSite reads the words of these dwords
    const std::uint32_t spiralX = static_cast<std::uint16_t>(note.spiral.x);
    const std::uint32_t spiralY = static_cast<std::uint16_t>(note.spiral.y);
    const auto value =
        static_cast<std::uint8_t>(self->CheckSite(&spiralX, &spiralY));
    if (value == 0) {
        return 0;
    }
    std::uint32_t bestX = spiralX, bestY = spiralY;
    const std::uint16_t type = note.building_type;
    const auto kind = ai::SiteKindOf(type);
    if (kind == kSiteKindMine) {
        // a mine type without a resource (none exists) would compare with the value
        const std::uint8_t resource = MineResource(note.building_type);
        const std::uint8_t wanted = resource != 0 ? resource : value;
        if (!FindBestMinePlace(note, static_cast<std::uint16_t>(spiralX), static_cast<std::uint16_t>(spiralY), wanted,
                               bestX, bestY)) {
            return 0;
        }
    } else if (note.building_type != Value(BuildingType::SmallTower) && value >= kGoodEnoughSite) {
        FindBetterPlace(self, static_cast<std::uint16_t>(spiralX), static_cast<std::uint16_t>(spiralY), value, bestX,
                        bestY);
    }
    note.spiral.x = static_cast<std::uint16_t>(bestX);
    note.spiral.y = static_cast<std::uint16_t>(bestY);
    return 1;
}

// Purpose: Moves a ground request's search one tile further along its
// spiral around the requested place; 0 when the spiral has reached its
// maximum radius.
std::uint32_t __fastcall HOUSE_GROUND_REQUEST_NOTE_NextSpiralPosition(HouseGroundRequestNote* self, void* /*edx*/) {
    auto& note = *self;
    const auto step = [&note](std::uint16_t direction) {
        note.spiral.Step(direction);
    };
    if (note.spiral_ring == 0) {
        note.spiral_ring = 1;
        step(kRingDirection);
        note.spiral_side = 0;
        note.spiral_step = 0;
        return 1;
    }
    step(note.spiral_side);
    ++note.spiral_step;
    if (note.spiral_step != note.spiral_ring) {
        return 1;
    }
    ++note.spiral_side;
    note.spiral_step = 0;
    if (note.spiral_side != kSpiralSides) {
        return 1;
    }
    const auto ring = static_cast<std::uint16_t>(note.spiral_ring + 1);
    note.spiral_ring = ring;
    if (ring == note.max_radius) {
        return 0;
    }
    step(kRingDirection);
    note.spiral_side = 0;
    return 1;
}

}  // namespace s3re::game
