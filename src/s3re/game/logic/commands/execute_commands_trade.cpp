// Part of CLogicThread::ExecuteCommands (0x535990), see execute_commands.h:
// the trade route of harbours and marketplaces (command 0x12) and the
// production of the war machine workshops and the shipyard (0x13).
//
// SetTradeRoute (0x12, 0x5377cf..0x538589). Payload: player, kind,
// building (word), then per kind. A finished harbour (33) or marketplace
// (34), of any owner (the player only decides the UI refresh), changes its
// Trade record (Building +0x34):
//   2      mode (+0x01) = payload byte 4
//   3      the route is cleared (all four points 0xffff)
//   4..6   route point kind - 4 = (x, y) (words at payload 4, 6), unless
//          another point already is that tile. A marketplace needs the tile
//          in the walk region (Tile +0x10) of its door; a harbour (with a
//          landing direction, +0x22) needs it in the area (Tile +0x14) of
//          the water tile two steps from its work tile against the landing
//          direction.
//   7      the end point: marketplace as above (the three points cleared);
//          a harbour takes the first tile around (x, y) (MapOffset table,
//          distance up to 20) on the map in that water area, if (x, y) has
//          a walk region at all.
//   8..11  orders of the trade menu line payload byte 4 (goods type from
//          table 0x659414; Trade +0x12): 8 = 100, 9 = 0, 10 += byte 5 (up to
//          100), 11 -= byte 5 (down to 0).
// Then, if the player is the local player with the building menu (4) on a
// trade page (special menu 4..13), the UI is refreshed, and for kinds 3..7
// on the selected building its route overlay is drawn again
// (DrawBuildingRouteOverlay 0x5236b0).
//
// SetWorkshopProduction (0x13, 0x53858a..0x53888d). Payload: player, value,
// building (word). Value 0 stops: the state (+0x1f), the extra-tiles byte
// (+0x20) and the wanted inputs (+0x1a..+0x1c) are cleared, after
// ReleaseBuildingExtraTiles (0x4dda10) if the production was running with
// its tiles taken. Otherwise value = kind (high nibble) + race (low
// nibble, must be the player's race): a finished workshop of the player
// (31, 47, 48, 50) starts kind 0x10 or 0x20, a finished shipyard (32, of
// any owner) with a slipway (+0x22) kind 0x30 or 0x40 (the ship type), if
// idle: state = kind + race, extra tiles 0xff. Then a UI refresh for the
// local player in the building menu on special menus 14..16.

#include "game/logic/logic_thread_layout.h"
#include "game/world.h"
#include "game/call.h"
#include "game/logic/commands/execute_commands.h"

#include "game/globals.h"
#include "game/tables.h"
#include "game/enums/buildings.h"
#include "game/enums/commands.h"
#include "game/enums/directions.h"

namespace s3re::game::commands {

namespace {

using layout::Building;
using layout::Trade;
using layout::Tile;

S3RE_CODE_CONSTANT std::uintptr_t kDrawBuildingRouteOverlay = S3RE_CODE(0x005236b0, CLogicThread_DrawBuildingRouteOverlay);  // ECX = the thread
S3RE_CODE_CONSTANT std::uintptr_t kReleaseBuildingExtraTiles = S3RE_CODE(0x004dda10, CGameData_ReleaseBuildingExtraTiles);

constexpr std::uint16_t kNoPoint = 0xffff;
constexpr std::uint16_t kNoDirection = 0xffff;
constexpr std::uint32_t kRoutePoints = 4;
constexpr std::uint32_t kEndPoint = 3;
constexpr std::uint8_t kFullOrder = 100;
// MapOffset distance up to which a harbour's end point may move (kind 7).
constexpr std::int32_t kEndPointRange = 20;

// SetTradeRoute kinds.
constexpr std::uint32_t kSetMode = 2;
constexpr std::uint32_t kClearRoute = 3;
constexpr std::uint32_t kSetPoint1 = 4;
constexpr std::uint32_t kSetEndPoint = 7;
constexpr std::uint32_t kOrderFull = 8;
constexpr std::uint32_t kOrderNone = 9;
constexpr std::uint32_t kOrderMore = 10;
constexpr std::uint32_t kOrderLess = 11;

// UI pages of the building menu.
constexpr std::int32_t kMenuBuilding = 4;
constexpr std::uint32_t kFirstTradePage = 4;
constexpr std::uint32_t kLastTradePage = 13;
constexpr std::uint32_t kFirstWorkshopPage = 14;
constexpr std::uint32_t kLastWorkshopPage = 16;

// Workshop state (Building +0x1f) high nibbles.
constexpr std::uint8_t kStateMask = 0xf0;
constexpr std::uint8_t kRaceMask = 0x0f;
constexpr std::uint8_t kWorkshopKindA = 0x10;
constexpr std::uint8_t kWorkshopKindB = 0x20;
constexpr std::uint8_t kShipKindA = 0x30;
constexpr std::uint8_t kShipKindB = 0x40;
constexpr std::uint8_t kExtraTilesNotTaken = 0xff;

Building& BuildingAt(CGameData* world, std::uint32_t n) {
    return *(world->buildings + n);
}
Trade& TradeAt(CGameData* world, std::uint32_t n) {
    return *(world->trades + n);
}
Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

bool IsWarMachineWorkshop(BuildingType type) {
    return type == BuildingType::CatapultWorkshop || type == BuildingType::BallistaWorkshop ||
           type == BuildingType::CannonWorkshop || type == BuildingType::LargeGong;
}

// 0x537859..0x5378ed (and kind 7): the route points.
void SetPoint(CGameData* world, std::uint32_t trade, std::uint32_t point, std::uint32_t x, std::uint32_t y) {
    TradeAt(world, trade).route_x[point] = static_cast<std::uint16_t>(x);
    TradeAt(world, trade).route_y[point] = static_cast<std::uint16_t>(y);
}

void ClearRoute(Run& run, std::uint32_t trade) {
    for (std::uint32_t point = 0; point < kRoutePoints; ++point) {
        SetPoint(run.world(), trade, point, kNoPoint, kNoPoint);
    }
}

// True if a route point other than `point` already is (x, y).
bool IsOtherPoint(CGameData* world, std::uint32_t trade, std::uint32_t point, std::uint32_t x, std::uint32_t y) {
    const Trade& record = TradeAt(world, trade);
    for (std::uint32_t other = 0; other < kRoutePoints; ++other) {
        if (other != point && record.route_x[other] == x && record.route_y[other] == y) {
            return true;
        }
    }
    return false;
}

// A marketplace's route tile must be in the walk region of its door.
bool InDoorRegion(CGameData* world, const Building& building, std::uint32_t x, std::uint32_t y) {
    return TileAt(world, building.door_x, building.door_y).walk_region == TileAt(world, x, y).walk_region;
}

// 0x537a65..0x537ad3: the water tile two steps from a harbour's work tile,
// against its landing direction (whose area a route tile must share).
void HarbourWater(Run& run, std::uint32_t number, std::uint32_t& waterX, std::uint32_t& waterY) {
    const Building& building = BuildingAt(run.world(), number);
    const std::uint32_t direction = (static_cast<std::uint32_t>(building.dock_direction) + 3) % kDirectionCount;
    const std::uint32_t workX = building.work_x;
    const std::uint32_t workY = building.work_y;
    const std::uint32_t x1 = S3RE_CALL(callee::kNeighbourX, NeighbourX)(workX, direction);
    const std::uint32_t y1 = S3RE_CALL(callee::kNeighbourY, NeighbourY)(workY, direction);
    waterX = S3RE_CALL(callee::kNeighbourX, NeighbourX)(x1, direction);
    waterY = S3RE_CALL(callee::kNeighbourY, NeighbourY)(y1, direction);
}

// Kinds 4..6 (0x5378fb, 0x537bab, 0x537e5b): route point 0..2.
void SetRoutePoint(Run& run, BuildingType type, std::uint32_t number, std::uint32_t trade, std::uint32_t point) {
    const std::uint32_t x = run.Word(4);
    const std::uint32_t y = run.Word(6);
    if (type == BuildingType::Marketplace) {
        CGameData* world = run.world();
        if (!InDoorRegion(world, BuildingAt(world, number), x, y) || IsOtherPoint(world, trade, point, x, y)) {
            return;
        }
        SetPoint(world, trade, point, x, y);
        return;
    }
    if (BuildingAt(run.world(), number).dock_direction == kNoDirection) {
        return;
    }
    std::uint32_t waterX = 0;
    std::uint32_t waterY = 0;
    HarbourWater(run, number, waterX, waterY);
    CGameData* world = run.world();
    if (TileAt(world, waterX, waterY).area != TileAt(world, x, y).area || IsOtherPoint(world, trade, point, x, y)) {
        return;
    }
    SetPoint(world, trade, point, x, y);
}

// Kind 7 (0x53810b): the end point; the three points are cleared with it.
void SetEndPoint(Run& run, BuildingType type, std::uint32_t number, std::uint32_t trade) {
    const std::uint32_t x = run.Word(4);
    const std::uint32_t y = run.Word(6);
    if (type == BuildingType::Marketplace) {
        CGameData* world = run.world();
        if (!InDoorRegion(world, BuildingAt(world, number), x, y)) {
            return;
        }
        for (std::uint32_t point = 0; point < kEndPoint; ++point) {
            SetPoint(run.world(), trade, point, kNoPoint, kNoPoint);
        }
        SetPoint(run.world(), trade, kEndPoint, x, y);
        return;
    }
    if (BuildingAt(run.world(), number).dock_direction == kNoDirection ||
        TileAt(run.world(), x, y).walk_region == 0) {
        return;
    }
    std::uint32_t waterX = 0;
    std::uint32_t waterY = 0;
    HarbourWater(run, number, waterX, waterY);
    // 0x5382da: the nearest tile around (x, y) in the water's area.
    bool found = false;
    for (std::uint32_t i = 0; !found; ++i) {
        CGameData* world = run.world();
        const layout::MapOffset& offset = *(world->offsets + i);
        if (offset.distance > kEndPointRange) {
            return;
        }
        const std::uint32_t tx = x + static_cast<std::uint32_t>(offset.dx);
        const std::uint32_t ty = y + static_cast<std::uint32_t>(offset.dy);
        if (tx >= world->map_size || ty >= world->map_size) {
            continue;
        }
        if (TileAt(world, waterX, waterY).area != TileAt(world, tx, ty).area) {
            continue;
        }
        found = true;
        for (std::uint32_t point = 0; point < kEndPoint; ++point) {
            SetPoint(run.world(), trade, point, kNoPoint, kNoPoint);
        }
        SetPoint(run.world(), trade, kEndPoint, tx, ty);
    }
}

// Kinds 8..11 (0x538406..0x538506): the order of a trade menu line.
void ChangeOrder(Run& run, std::uint32_t kind, std::uint32_t trade) {
    const std::int32_t good = g_tradeMenuGoods[run.Byte(4)];
    std::uint8_t& ordered = *(TradeAt(run.world(), trade).ordered + good);
    const std::uint8_t amount = run.Byte(5);
    switch (kind) {
    case kOrderFull:
        ordered = kFullOrder;
        return;
    case kOrderNone:
        ordered = 0;
        return;
    case kOrderMore:
        ordered = amount + ordered < kFullOrder ? static_cast<std::uint8_t>(amount + ordered) : kFullOrder;
        return;
    default:  // kOrderLess
        ordered = ordered > amount ? static_cast<std::uint8_t>(ordered - amount) : 0;
        return;
    }
}

bool OnPage(CGameData* world, std::uint32_t player, std::uint32_t first, std::uint32_t last) {
    if (static_cast<std::uint32_t>(world->local_player) != player || world->ui_selection_mode != kMenuBuilding) {
        return false;
    }
    const auto page = static_cast<std::uint32_t>(world->ui_special_menu);
    return page >= first && page <= last;
}

}  // namespace

void SetTradeRoute(Run& run) {
    const std::uint32_t player = run.Byte(0);
    const std::uint32_t kind = run.Byte(1);
    const std::uint32_t number = run.Word(2);
    const Building& building = BuildingAt(run.world(), number);
    const BuildingType type = building.art;
    if ((type != BuildingType::Marketplace && type != BuildingType::Harbour) || building.buildup != 0) {
        return;
    }
    const std::uint32_t trade = building.trade;
    if (kind == kSetMode) {
        TradeAt(run.world(), trade).mode = run.Byte(4);
    } else if (kind == kClearRoute) {
        ClearRoute(run, trade);
    } else if (kind >= kSetPoint1 && kind < kSetEndPoint) {
        SetRoutePoint(run, type, number, trade, kind - kSetPoint1);
    } else if (kind == kSetEndPoint) {
        SetEndPoint(run, type, number, trade);
    } else if (kind >= kOrderFull && kind <= kOrderLess) {
        ChangeOrder(run, kind, trade);
    }
    // 0x538509: refresh the trade pages; redraw the route of the selected building.
    CGameData* world = run.world();
    if (!OnPage(world, player, kFirstTradePage, kLastTradePage)) {
        return;
    }
    world->refresh_ui = 1;
    if (kind >= kClearRoute && kind <= kSetEndPoint && static_cast<std::uint32_t>(g_selectedBuilding) == number) {
        run.thread->DrawBuildingRouteOverlay(static_cast<std::uint32_t>(g_selectedBuilding));
    }
}

namespace {

// 0x53861e / 0x538730: stop the production.
void StopProduction(Run& run, std::uint32_t number, bool running) {
    if (running && BuildingAt(run.world(), number).workshop.extra_tiles != kExtraTilesNotTaken) {
        run.world()->ReleaseBuildingExtraTiles(number);
    }
    BuildingAt(run.world(), number).workshop.state = 0;
    BuildingAt(run.world(), number).workshop.extra_tiles = 0;
    for (std::uint32_t slot = 0; slot < 3; ++slot) {
        BuildingAt(run.world(), number).workshop.wanted[slot] = 0;
    }
}

// 0x5386cc / 0x5387f4: an idle building starts production kind `kind` for its race.
void StartProduction(Run& run, std::uint32_t number, std::uint32_t player, std::uint8_t kind) {
    Building& building = BuildingAt(run.world(), number);
    building.workshop.state =
        static_cast<std::uint8_t>(static_cast<std::uint8_t>((run.world()->players + player)->race) + kind);
    BuildingAt(run.world(), number).workshop.extra_tiles = kExtraTilesNotTaken;
}

}  // namespace

void SetWorkshopProduction(Run& run) {
    const std::uint32_t player = run.Byte(0);
    const std::uint32_t value = run.Byte(1);
    const std::uint32_t number = run.Word(2);
    CGameData* world = run.world();
    Building& building = BuildingAt(world, number);
    const BuildingType type = building.art;
    const bool playerRace =
        (value & kRaceMask) == static_cast<std::uint32_t>((world->players + player)->race);  // dword compare
    if (IsWarMachineWorkshop(type) && building.buildup == 0 && building.owner == player) {
        if (value == 0) {
            StopProduction(run, number, (building.workshop.state & kStateMask) == kWorkshopKindA);
        } else if (playerRace) {
            const std::uint32_t kind = value & kStateMask;
            if ((kind == kWorkshopKindA || kind == kWorkshopKindB) && building.workshop.state == 0) {
                StartProduction(run, number, player, static_cast<std::uint8_t>(kind));
            }
        }
    } else if (type == BuildingType::Shipyard && building.buildup == 0) {
        if (value == 0) {
            StopProduction(run, number, (building.workshop.state & kStateMask) != 0);
        } else if (playerRace) {
            const std::uint32_t kind = value & kStateMask;
            if ((kind == kShipKindA || kind == kShipKindB) && building.workshop.state == 0 &&
                building.dock_direction != kNoDirection) {
                StartProduction(run, number, player, static_cast<std::uint8_t>(kind));
            }
        }
    }
    // 0x538848
    if (OnPage(run.world(), player, kFirstWorkshopPage, kLastWorkshopPage)) {
        run.world()->refresh_ui = 1;
    }
}

}  // namespace s3re::game::commands
