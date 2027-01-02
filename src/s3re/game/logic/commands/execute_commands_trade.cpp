// The trade route of harbours and marketplaces (command 0x12) and the production of the war machine workshops and the
// shipyard (0x13); part of CLogicThread::ExecuteCommands (execute_commands.h).
//
// SetTradeRoute. Payload: player, kind, building (word), then per kind. A finished harbour (33) or marketplace (34), of
// any owner (the player only decides the UI refresh), changes its Trade record:
//   2      mode = payload byte 4
//   3      the route is cleared (all four points 0xffff)
//   4..6   route point kind - 4 = (x, y) (words at payload 4, 6), unless
//          another point already is that tile. A marketplace needs the tile
//          in the walk region of its door; a harbour (with a landing
//          direction) needs it in the area of the water tile two steps from
//          its work tile against the landing direction.
//   7      the end point: marketplace as above (the three points cleared);
//          a harbour takes the first tile around (x, y) (distance up to 20)
//          on the map in that water area, if (x, y) has a walk region at all.
//   8..11  orders of the trade menu line payload byte 4: 8 = 100, 9 = 0,
//          10 += byte 5 (up to 100), 11 -= byte 5 (down to 0).
//
// SetWorkshopProduction. Payload: player, value, building (word). Value 0 stops the production. Otherwise value = kind
// (high nibble) + race (low nibble, must be the player's race): a finished, idle workshop of the player (31, 47, 48,
// 50) starts kind 0x10 or 0x20, a finished shipyard (32, of any owner) with a slipway kind 0x30 or 0x40 (the ship
// type).

#include "game/records.h"
#include "game/enums/menus.h"
#include "game/logic/logic_thread_layout.h"
#include "game/world.h"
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

constexpr std::uint16_t kNoPoint = 0xffff;
constexpr std::uint16_t kNoDirection = 0xffff;
constexpr int kRoutePoints = 4;
constexpr int kEndPoint = 3;
constexpr std::uint8_t kFullOrder = 100;
// MapOffset distance up to which a harbour's end point may move (kind 7).
constexpr int kEndPointRange = 20;

// SetTradeRoute kinds.
constexpr int kSetMode = 2;
constexpr int kClearRoute = 3;
constexpr int kSetPoint1 = 4;
constexpr int kSetEndPoint = 7;
constexpr int kOrderFull = 8;
constexpr int kOrderNone = 9;
constexpr int kOrderMore = 10;
constexpr int kOrderLess = 11;

// UI pages of the building menu.
constexpr int kFirstTradePage = 4;
constexpr int kLastTradePage = 13;
constexpr int kFirstWorkshopPage = 14;
constexpr int kLastWorkshopPage = 16;

constexpr std::uint8_t kExtraTilesNotTaken = 0xff;

Trade& TradeAt(CGameData* world, int n) { return *(world->trades + n); }

// 0x537859..0x5378ed (and kind 7): the route points.
void SetPoint(CGameData* world, int trade, int point, int x, int y) {
    TradeAt(world, trade).route_x[point] = static_cast<std::uint16_t>(x);
    TradeAt(world, trade).route_y[point] = static_cast<std::uint16_t>(y);
}

void ClearRoute(Run& run, int trade) {
    for (int point = 0; point < kRoutePoints; ++point) {
        SetPoint(run.world(), trade, point, kNoPoint, kNoPoint);
    }
}

// True if a route point other than `point` already is (x, y).
bool IsOtherPoint(CGameData* world, int trade, int point, int x, int y) {
    const Trade& record = TradeAt(world, trade);
    for (int other = 0; other < kRoutePoints; ++other) {
        if (other != point && record.route_x[other] == x && record.route_y[other] == y) {
            return true;
        }
    }
    return false;
}

// A marketplace's route tile must be in the walk region of its door.
bool InDoorRegion(CGameData* world, const Building& building, int x, int y) {
    return TileAt(world, building.door_x, building.door_y).walk_region == TileAt(world, x, y).walk_region;
}

// The water tile two steps from a harbour's work tile, against its landing direction (whose area a route tile must
// share) (0x537a65).
void HarbourWater(Run& run, int number, int& waterX, int& waterY) {
    const Building& building = BuildingAt(run.world(), number);
    const int direction = (building.dock_direction + 3) % kDirectionCount;
    const int workX = building.work_x;
    const int workY = building.work_y;
    const int x1 = NeighbourX(workX, direction);
    const int y1 = NeighbourY(workY, direction);
    waterX = NeighbourX(x1, direction);
    waterY = NeighbourY(y1, direction);
}

// Kinds 4..6 (0x5378fb, 0x537bab, 0x537e5b): route point 0..2.
void SetRoutePoint(Run& run, BuildingType type, int number, int trade, int point) {
    const int x = run.Word(4);
    const int y = run.Word(6);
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
    int waterX = 0;
    int waterY = 0;
    HarbourWater(run, number, waterX, waterY);
    CGameData* world = run.world();
    if (TileAt(world, waterX, waterY).area != TileAt(world, x, y).area || IsOtherPoint(world, trade, point, x, y)) {
        return;
    }
    SetPoint(world, trade, point, x, y);
}

// Kind 7 (0x53810b): the end point; the three points are cleared with it.
void SetEndPoint(Run& run, BuildingType type, int number, int trade) {
    const int x = run.Word(4);
    const int y = run.Word(6);
    if (type == BuildingType::Marketplace) {
        CGameData* world = run.world();
        if (!InDoorRegion(world, BuildingAt(world, number), x, y)) {
            return;
        }
        for (int point = 0; point < kEndPoint; ++point) {
            SetPoint(run.world(), trade, point, kNoPoint, kNoPoint);
        }
        SetPoint(run.world(), trade, kEndPoint, x, y);
        return;
    }
    if (BuildingAt(run.world(), number).dock_direction == kNoDirection || TileAt(run.world(), x, y).walk_region == 0) {
        return;
    }
    int waterX = 0;
    int waterY = 0;
    HarbourWater(run, number, waterX, waterY);
    // 0x5382da: the nearest tile around (x, y) in the water's area.
    bool found = false;
    for (int i = 0; !found; ++i) {
        CGameData* world = run.world();
        const layout::MapOffset& offset = *(world->offsets + i);
        if (offset.distance > kEndPointRange) {
            return;
        }
        const int tx = x + offset.dx;
        const int ty = y + offset.dy;
        if (!world->IsOnMap(tx, ty)) {
            continue;
        }
        if (TileAt(world, waterX, waterY).area != TileAt(world, tx, ty).area) {
            continue;
        }
        found = true;
        for (int point = 0; point < kEndPoint; ++point) {
            SetPoint(run.world(), trade, point, kNoPoint, kNoPoint);
        }
        SetPoint(run.world(), trade, kEndPoint, tx, ty);
    }
}

// Kinds 8..11 (0x538406..0x538506): the order of a trade menu line.
void ChangeOrder(Run& run, int kind, int trade) {
    const int good = g_tradeMenuGoods[run.Byte(4)];
    std::uint8_t& ordered = *(TradeAt(run.world(), trade).ordered + good);
    const std::uint8_t amount = run.Byte(5);
    switch (kind) {
    case kOrderFull: ordered = kFullOrder; return;
    case kOrderNone: ordered = 0; return;
    case kOrderMore:
        ordered = amount + ordered < kFullOrder ? static_cast<std::uint8_t>(amount + ordered) : kFullOrder;
        return;
    default:  // kOrderLess
        ordered = ordered > amount ? static_cast<std::uint8_t>(ordered - amount) : 0;
        return;
    }
}

bool OnPage(CGameData* world, int player, int first, int last) {
    if (world->local_player != player || world->ui_selection_mode != kMenuBuilding) {
        return false;
    }
    const int page = world->ui_special_menu;
    return page >= first && page <= last;
}

}  // namespace

void SetTradeRoute(Run& run) {
    const int player = run.Byte(0);
    const int kind = run.Byte(1);
    const int number = run.Word(2);
    const Building& building = BuildingAt(run.world(), number);
    const BuildingType type = building.art;
    if ((type != BuildingType::Marketplace && type != BuildingType::Harbour) || building.buildup != 0) {
        return;
    }
    const int trade = building.trade;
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
    if (kind >= kClearRoute && kind <= kSetEndPoint && static_cast<int>(g_selectedBuilding) == number) {
        run.thread->DrawBuildingRouteOverlay(static_cast<int>(g_selectedBuilding));
    }
}

namespace {

// 0x53861e / 0x538730: stop the production.
void StopProduction(Run& run, int number, bool running) {
    if (running && BuildingAt(run.world(), number).workshop.units_left != kExtraTilesNotTaken) {
        run.world()->ReleaseBuildingExtraTiles(number);
    }
    BuildingAt(run.world(), number).workshop.state = 0;
    BuildingAt(run.world(), number).workshop.units_left = 0;
    for (int slot = 0; slot < 3; ++slot) {
        BuildingAt(run.world(), number).workshop.wanted[slot] = 0;
    }
}

// 0x5386cc / 0x5387f4: an idle building starts to make `kind` (kOrder...) for its race.
void StartProduction(Run& run, int number, int player, std::uint8_t kind) {
    Building& building = BuildingAt(run.world(), number);
    building.workshop.state =
        static_cast<std::uint8_t>(static_cast<std::uint8_t>((run.world()->players + player)->race) + kind);
    BuildingAt(run.world(), number).workshop.units_left = kExtraTilesNotTaken;
}

}  // namespace

void SetWorkshopProduction(Run& run) {
    const int player = run.Byte(0);
    const int value = run.Byte(1);
    const int number = run.Word(2);
    CGameData* world = run.world();
    Building& building = BuildingAt(world, number);
    const BuildingType type = building.art;
    const bool playerRace =
        (value & kOrderRaceMask) == static_cast<int>((world->players + player)->race);  // dword compare
    if (IsWarMachineWorkshop(type) && building.buildup == 0 && building.owner == player) {
        if (value == 0) {
            StopProduction(run, number, (building.workshop.state & kOrderKindMask) == kOrderWarMachine);
        } else if (playerRace) {
            const int kind = value & kOrderKindMask;
            if ((kind == kOrderWarMachine || kind == kOrderAmmunition) && building.workshop.state == 0) {
                StartProduction(run, number, player, static_cast<std::uint8_t>(kind));
            }
        }
    } else if (type == BuildingType::Shipyard && building.buildup == 0) {
        if (value == 0) {
            StopProduction(run, number, (building.workshop.state & kOrderKindMask) != 0);
        } else if (playerRace) {
            const int kind = value & kOrderKindMask;
            if ((kind == kOrderTradeShip || kind == kOrderFerry) && building.workshop.state == 0 &&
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
