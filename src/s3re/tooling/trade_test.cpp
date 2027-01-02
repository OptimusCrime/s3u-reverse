// --trade-test <tick> (S3RE_TRADE_TEST): a scripted trade in a real game,
// for the whole-game checks (tools/check_scripted.py). Marketplaces and
// harbours trade only when a player sets a route and orders goods, which no
// recorded game did; this tooling makes every player do it, with the
// commands a player's clicks send.
//
// It changes the game, identically in original and ours mode: it runs on
// the logic thread after a step (the logic step),
// once per game tick, and reads only the deterministic world. For every
// active player with a home (spell_test.cpp FindPlayerHome: castle, tower or
// start position), for a marketplace (BuildingType 34) and a harbour (33):
//   1. at the first tick >= <tick>: the first tile 6..18 (harbour 6..30)
//      tiles from its home (ring offsets, world+0x110a588) where the game's
//      CGameData::CheckBuildingSite 0x4d99e0 (mode 0: check only) allows the
//      building (a harbour needs water within 20 tiles), and a PlaceBuilding
//      (1) command for it, as the build menu sends; a site that does not
//      appear within 10 ticks (the command found it taken) is replaced by
//      the next tile;
//   2. once it is built (buildup 0): a harbour's dock (SetHarbourDock 23
//      towards the nearest open water, as the dock page's map click sends),
//      then SetTradeRoute (0x12) commands as the building menu's trade
//      pages send them: mode 1 (kind 2); a
//      marketplace's end point (kind 7) on the first land tile 20..30 tiles
//      from the home in the walk region of its door and route points 1 and 2
//      (kinds 4, 5) on such tiles 8..12 and 14..18 tiles away; a harbour's
//      end point on the first land tile 25..45 tiles from it with water
//      within 4 tiles (the command moves it into the harbour's water area);
//      a full order (kind 8, 100) of the first eight lines of the trade menu
//      (g_tradeMenuGoods 0x659414);
//   3. 2,000 ticks later the building is torn down (DestroyBuilding 6, as
//      the building menu's destroy button and its "yes" send): CrushBuilding
//      drops the goods of its store piles (DropInputPile).
// The commands go on the logic thread's queue to the network thread
// (+0x3c4), like the UI's (so the recorder records them). "trade-test:"
// lines in s3re.log.

#include "tooling/trade_test.h"

#include "game/enums/buildings.h"
#include "game/enums/commands.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/tables.h"
#include "game/world.h"
#include "log.h"
#include "system/environment_variables.h"
#include "tooling/spell_test.h"
#include "tooling/test_commands.h"
#include "tooling/wrapped.h"

#include <cstdint>
#include <cstdlib>

namespace s3re::tooling {

namespace {

using game::Value;

constexpr int kSearchOffsets = 3000;
constexpr int kSiteMinDistance = 6;
constexpr int kSiteMaxDistance = 18;
constexpr int kSiteWait = 10;  // ticks for a placed site to appear
constexpr int kMaxAttempts = 20;
// The route: end point and two route points, in tiles from the home.
constexpr int kEndMin = 20, kEndMax = 30;
constexpr int kPoint1Min = 8, kPoint1Max = 12;
constexpr int kPoint2Min = 14, kPoint2Max = 18;
constexpr int kOrderedLines = 8;

// SetTradeRoute kinds (execute_commands_trade.cpp).
constexpr int kSetMode = 2;
constexpr int kSetPoint1 = 4;
constexpr int kSetEndPoint = 7;
constexpr int kOrderFull = 8;
constexpr int kModeOwn = 1;
constexpr int kDestroyDelay = 2000;  // ticks from the route to the destroy command
constexpr int kHarbourMaxDistance = 30;
constexpr int kHarbourEndMin = 25, kHarbourEndMax = 45;
constexpr int kCoastOffsets = 61;  // ring offsets up to distance 4
constexpr int kLogDelay = 10;      // ticks after the route commands: the trade record

// S3RE_TRADE_TEST, or 0 if unset.
std::uint32_t TradeTestTick() {
    static const std::uint32_t value = [] {
        char text[32] = {};
        const int length = LauncherOption("S3RE_TRADE_TEST", text, sizeof(text));
        return (length > 0 && length < sizeof(text)) ? static_cast<std::uint32_t>(std::strtoul(text, nullptr, 10)) : 0U;
    }();
    return value;
}

enum class Phase { None, Placed, Configured, Destroyed, Failed };

struct Trader {
    game::BuildingType type = game::BuildingType::Marketplace;
    Phase phase = Phase::None;
    int building = 0;
    std::uint32_t configuredTick = 0;
    int homeX = 0, homeY = 0;
    int siteX = 0, siteY = 0;
    std::uint32_t placedTick = 0;
    int nextOffset = 0;  // where the site search goes on
    int attempts = 0;
};

// Only touched by the logic thread.
bool g_started = false;
std::uint32_t g_lastTick = 0xffffffffu;
constexpr int kKinds = 2;  // a marketplace and a harbour per player
Trader g_traders[game::layout::kPlayers][kKinds];

const char* Name(const Trader& trader) {
    return trader.type == game::BuildingType::Harbour ? "harbour" : "marketplace";
}

// SetTradeRoute: player, kind, building (word), then a word pair (x, y) or
// the bytes (line, amount).
void PushTradeRoute(game::CLogicThread* self, int player, int kind, int building, int a, int b) {
    alignas(4) std::uint8_t message[kTestCommandBytes] = {};
    message[0] = Value(game::NetMessage::CommandRequest);
    message[1] = Value(game::CommandId::SetTradeRoute);
    message[2] = kTestCommandBytes;
    message[4] = static_cast<std::uint8_t>(player);
    message[5] = static_cast<std::uint8_t>(kind);
    message[6] = static_cast<std::uint8_t>(building >> 8);
    message[7] = static_cast<std::uint8_t>(building);
    message[8] = static_cast<std::uint8_t>(a >> 8);
    message[9] = static_cast<std::uint8_t>(a);
    message[10] = static_cast<std::uint8_t>(b >> 8);
    message[11] = static_cast<std::uint8_t>(b);
    PushCommand(self, message);
}

// The next tile from the trader's search position where its building may go
// now; pushes PlaceBuilding for it. False when there is none.
bool PlaceSite(game::CLogicThread* self, int player, Trader& trader) {
    const int maxDistance = trader.type == game::BuildingType::Harbour ? kHarbourMaxDistance : kSiteMaxDistance;
    if (!FindSite(self->world.get(), player, trader.type, trader.homeX, trader.homeY, kSiteMinDistance, maxDistance,
                  trader.nextOffset, trader.siteX, trader.siteY)) {
        return false;
    }
    trader.placedTick = game::g_gameTick;
    trader.phase = Phase::Placed;
    ++trader.attempts;
    PushPlaceBuilding(self, player, trader.siteX, trader.siteY, trader.type);
    S3RE_LOG("trade-test: tick %u: player %u places a %s at %u,%u (home %u,%u)", game::g_gameTick.get(), player,
             Name(trader), trader.siteX, trader.siteY, trader.homeX, trader.homeY);
    return true;
}

// The first land tile minDistance..maxDistance from the home in walk region
// `region`; false if none.
bool FindRouteTile(const game::CGameData* world, const Trader& trader, std::uint8_t region, int minDistance,
                   int maxDistance, int& foundX, int& foundY) {
    for (int i = 0; i < kSearchOffsets; ++i) {
        const game::layout::MapOffset& offset = world->offsets[i];
        if (offset.distance < minDistance || offset.distance > maxDistance) {
            continue;
        }
        const int x = trader.homeX + offset.dx;
        const int y = trader.homeY + offset.dy;
        if (!OnMap(world, x, y)) {
            continue;
        }
        const game::layout::Tile& tile = world->tiles[x][y];
        if (tile.walk_region != region || (tile.terrain & game::kTerrainClassMask) == game::kTerrainClassWater) {
            continue;
        }
        foundX = x;
        foundY = y;
        return true;
    }
    return false;
}

bool IsWater(const game::layout::Tile& tile) {
    return (tile.terrain & game::kTerrainClassMask) == game::kTerrainClassWater;
}

// A harbour's end point: the first land tile (walk region != 0)
// kHarbourEndMin..kHarbourEndMax tiles from (x, y) with water within 4 tiles.
bool FindCoastTile(const game::CGameData* world, int x0, int y0, int& foundX, int& foundY) {
    for (int i = 0; i < kSearchOffsets * 3; ++i) {
        const game::layout::MapOffset& offset = world->offsets[i];
        if (offset.distance < kHarbourEndMin || offset.distance > kHarbourEndMax) {
            continue;
        }
        const int x = x0 + offset.dx;
        const int y = y0 + offset.dy;
        if (!OnMap(world, x, y) || world->tiles[x][y].walk_region == 0 || IsWater(world->tiles[x][y])) {
            continue;
        }
        for (int k = 0; k < kCoastOffsets; ++k) {
            const int cx = x + world->offsets[k].dx;
            const int cy = y + world->offsets[k].dy;
            if (OnMap(world, cx, cy) && IsWater(world->tiles[cx][cy])) {
                foundX = x;
                foundY = y;
                return true;
            }
        }
    }
    return false;
}

void ConfigureHarbour(game::CLogicThread* self, int player, int building) {
    const game::CGameData* world = self->world.get();
    const game::layout::Building& record = world->buildings[building];
    // The dock first (SetHarbourDock 23, as a click on the water on the
    // harbour's dock page sends): the nearest open water (terrain 5) within
    // 20 tiles; the commands of one step run in order, so the route
    // commands below find the landing direction set.
    int waterX = 0, waterY = 0;
    const bool water = FindOpenWater(world, record.x, record.y, waterX, waterY);
    if (water) {
        PushDock(self, game::CommandId::SetHarbourDock, player, building, waterX, waterY);
    }
    S3RE_LOG("trade-test: tick %u: player %u: harbour dock %s %u,%u", game::g_gameTick.get(), player,
             water ? "towards" : "none", waterX, waterY);
    int endX = 0, endY = 0;
    const bool end = FindCoastTile(world, record.x, record.y, endX, endY);
    S3RE_LOG("trade-test: tick %u: player %u: harbour %u at %u,%u built (landing direction %u); end %s %u,%u",
             game::g_gameTick.get(), player, building, record.x, record.y, record.dock_direction, end ? "at" : "none",
             endX, endY);
    PushTradeRoute(self, player, kSetMode, building, kModeOwn << 8, 0);
    if (end) {
        PushTradeRoute(self, player, kSetEndPoint, building, endX, endY);
    }
    for (int line = 0; line < kOrderedLines; ++line) {
        PushTradeRoute(self, player, kOrderFull, building, line << 8, 0);
    }
}

// After the route commands ran (kLogDelay ticks after they were pushed):
// the trade record as the commands left it.
void LogTrade(const game::CGameData* world, int player, const Trader& trader) {
    const game::layout::Building& record = world->buildings[trader.building];
    const game::layout::Trade& trade = world->trades[record.trade];
    S3RE_LOG("trade-test: tick %u: player %u: %s %u: trade %u mode %u, route %u,%u %u,%u %u,%u end %u,%u",
             game::g_gameTick.get(), player, Name(trader), trader.building, record.trade, trade.mode, trade.route_x[0],
             trade.route_y[0], trade.route_x[1], trade.route_y[1], trade.route_x[2], trade.route_y[2], trade.route_x[3],
             trade.route_y[3]);
}

void Configure(game::CLogicThread* self, int player, Trader& trader, int building) {
    trader.building = building;
    trader.configuredTick = game::g_gameTick;
    trader.phase = Phase::Configured;
    if (trader.type == game::BuildingType::Harbour) {
        ConfigureHarbour(self, player, building);
        return;
    }
    const game::CGameData* world = self->world.get();
    const game::layout::Building& record = world->buildings[building];
    const std::uint8_t region = world->tiles[record.door_x][record.door_y].walk_region;
    int endX = 0, endY = 0, p1x = 0, p1y = 0, p2x = 0, p2y = 0;
    const bool end = FindRouteTile(world, trader, region, kEndMin, kEndMax, endX, endY);
    const bool first = FindRouteTile(world, trader, region, kPoint1Min, kPoint1Max, p1x, p1y);
    const bool second = FindRouteTile(world, trader, region, kPoint2Min, kPoint2Max, p2x, p2y);
    S3RE_LOG(
        "trade-test: tick %u: player %u: marketplace %u at %u,%u built (door %u,%u, walk region %u); "
        "end %s %u,%u, point 1 %s %u,%u, point 2 %s %u,%u",
        game::g_gameTick.get(), player, building, record.x, record.y, record.door_x, record.door_y, region,
        end ? "at" : "none", endX, endY, first ? "at" : "none", p1x, p1y, second ? "at" : "none", p2x, p2y);
    PushTradeRoute(self, player, kSetMode, building, kModeOwn << 8, 0);
    if (end) {
        PushTradeRoute(self, player, kSetEndPoint, building, endX, endY);
    }
    if (first) {
        PushTradeRoute(self, player, kSetPoint1, building, p1x, p1y);
    }
    if (second) {
        PushTradeRoute(self, player, kSetPoint1 + 1, building, p2x, p2y);
    }
    for (int line = 0; line < kOrderedLines; ++line) {
        PushTradeRoute(self, player, kOrderFull, building, line << 8, 0);
    }
}

void Start(game::CLogicThread* self) {
    const game::CGameData* world = self->world.get();
    for (int p = 0; p < game::layout::kPlayers; ++p) {
        int homeX = 0, homeY = 0;
        if (world->players[p].active == 0 || !FindPlayerHome(world, p, homeX, homeY)) {
            continue;
        }
        for (int k = 0; k < kKinds; ++k) {
            Trader& trader = g_traders[p][k];
            trader.type = k == 0 ? game::BuildingType::Marketplace : game::BuildingType::Harbour;
            trader.homeX = homeX;
            trader.homeY = homeY;
            if (!PlaceSite(self, p, trader)) {
                S3RE_LOG("trade-test: player %u: no place for a %s near %u,%u", p, Name(trader), homeX, homeY);
                trader.phase = Phase::Failed;
            }
        }
    }
}

void Update(game::CLogicThread* self, int p, Trader& trader, std::uint32_t tick) {
    game::CGameData* world = self->world.get();
    if (trader.phase == Phase::Configured) {
        if (tick == trader.configuredTick + kLogDelay) {
            LogTrade(world, p, trader);
        } else if (tick - trader.configuredTick >= kDestroyDelay) {
            LogTrade(world, p, trader);
            S3RE_LOG("trade-test: tick %u: player %u destroys its %s %u", tick, p, Name(trader), trader.building);
            PushDestroyBuilding(self, p, trader.building);
            trader.phase = Phase::Destroyed;
        }
        return;
    }
    if (trader.phase != Phase::Placed) {
        return;
    }
    const int building = SiteBuilding(world, p, trader.type, trader.siteX, trader.siteY);
    if (building == 0) {
        if (tick - trader.placedTick < kSiteWait) {
            return;
        }
        S3RE_LOG("trade-test: tick %u: player %u: no %s site at %u,%u; next place", tick, p, Name(trader), trader.siteX,
                 trader.siteY);
        if (trader.attempts >= kMaxAttempts || !PlaceSite(self, p, trader)) {
            S3RE_LOG("trade-test: player %u: gave up placing a %s", p, Name(trader));
            trader.phase = Phase::Failed;
        }
        return;
    }
    if (world->buildings[building].buildup == 0) {
        Configure(self, p, trader, building);
    }
}

}  // namespace

void TradeTestIfDue(game::CLogicThread* self) {
    const std::uint32_t at = TradeTestTick();
    if (at == 0 || self->world == nullptr || game::g_gameTick < at) {
        return;
    }
    const std::uint32_t tick = game::g_gameTick;
    if (tick == g_lastTick) {
        return;  // once per tick: a step that does not advance the tick (timing) is skipped
    }
    g_lastTick = tick;
    if (!g_started) {
        g_started = true;
        S3RE_LOG("trade-test: start at tick %u", tick);
        Start(self);
        return;
    }
    for (int p = 0; p < game::layout::kPlayers; ++p) {
        for (Trader& trader : g_traders[p]) {
            Update(self, p, trader, tick);
        }
    }
}

}  // namespace s3re::tooling
