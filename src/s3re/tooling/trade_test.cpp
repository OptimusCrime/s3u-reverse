// --trade-test <tick> (S3RE_TRADE_TEST): a scripted trade in a real game,
// for the whole-game checks (tools/check_scripted.py). Marketplaces and
// harbours trade only when a player sets a route and orders goods, which no
// recorded game did; this tooling makes every player do it, with the
// commands a player's clicks send.
//
// It changes the game, identically in original and ours mode: it runs on
// the logic thread after a step (logic step hook), in original mode too,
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

#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/commands.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/tables.h"
#include "game/typed_fields.h"
#include "game/world.h"
#include "log.h"
#include "system/environment.h"
#include "tooling/spell_test.h"

#include <windows.h>

#include <cstdint>
#include <cstdlib>

namespace s3re::tooling {

namespace {

using game::Value;
using U = std::uint32_t;

S3RE_CODE_CONSTANT std::uintptr_t kPush = S3RE_CODE(0x004309c0, Hooked_MessageQueue_Push);              // MessageQueue::Push
S3RE_CODE_CONSTANT std::uintptr_t kCheckBuildingSite = S3RE_CODE(0x004d99e0, CGameData_CheckBuildingSite);  // CGameData::CheckBuildingSite(x, y, type, player, mode)
constexpr U kCheckOnly = 0;
constexpr std::uint8_t kCommandBytes = 12;
constexpr U kSignal = 1;

constexpr U kSearchOffsets = 3000;
constexpr std::int32_t kSiteMinDistance = 6;
constexpr std::int32_t kSiteMaxDistance = 18;
constexpr U kSiteWait = 10;  // ticks for a placed site to appear
constexpr U kMaxAttempts = 20;
// The route: end point and two route points, in tiles from the home.
constexpr std::int32_t kEndMin = 20, kEndMax = 30;
constexpr std::int32_t kPoint1Min = 8, kPoint1Max = 12;
constexpr std::int32_t kPoint2Min = 14, kPoint2Max = 18;
constexpr U kOrderedLines = 8;

// SetTradeRoute kinds (execute_commands_trade.cpp).
constexpr U kSetMode = 2;
constexpr U kSetPoint1 = 4;
constexpr U kSetEndPoint = 7;
constexpr U kOrderFull = 8;
constexpr U kModeOwn = 1;
constexpr U kDestroyDelay = 2000;  // ticks from the route to the destroy command
constexpr std::int32_t kHarbourMaxDistance = 30;
constexpr std::int32_t kHarbourEndMin = 25, kHarbourEndMax = 45;
constexpr U kCoastOffsets = 61;  // ring offsets up to distance 4
constexpr U kDockOffsets = 1300;  // ring offsets up to distance 20
constexpr U kLogDelay = 10;       // ticks after the route commands: the trade record

// S3RE_TRADE_TEST, or 0 if unset.
U TradeTestTick() {
    static const U value = [] {
        char text[32] = {};
        const DWORD length = LauncherOption("S3RE_TRADE_TEST", text, sizeof(text));
        return (length > 0 && length < sizeof(text)) ? static_cast<U>(std::strtoul(text, nullptr, 10)) : 0U;
    }();
    return value;
}

enum class Phase { None, Placed, Configured, Destroyed, Failed };

struct Trader {
    game::BuildingType type = game::BuildingType::Marketplace;
    Phase phase = Phase::None;
    U building = 0;
    U configuredTick = 0;
    U homeX = 0, homeY = 0;
    U siteX = 0, siteY = 0;
    U placedTick = 0;
    U nextOffset = 0;  // where the site search goes on
    U attempts = 0;
};

// Only touched by the logic thread.
bool g_started = false;
U g_lastTick = 0xffffffffu;
constexpr U kKinds = 2;  // a marketplace and a harbour per player
Trader g_traders[game::layout::kPlayers][kKinds];

const char* Name(const Trader& trader) {
    return trader.type == game::BuildingType::Harbour ? "harbour" : "marketplace";
}

bool OnMap(const game::CGameData* world, std::int32_t x, std::int32_t y) {
    const auto size = static_cast<std::int32_t>(world->map_size);
    return x >= 0 && y >= 0 && x < size && y < size;
}

void Push(game::CLogicThread* self, const std::uint8_t (&message)[kCommandBytes]) {
    using Fn = void(__fastcall*)(void* queue, void* edx, const std::uint8_t* dwords, U count, U signal);
    reinterpret_cast<Fn>(kPush)(self->toNet, nullptr, message, kCommandBytes / 4, kSignal);
}

void PushPlaceBuilding(game::CLogicThread* self, U player, U x, U y, game::BuildingType type) {
    alignas(4) std::uint8_t message[kCommandBytes] = {};
    message[0] = Value(game::NetMessage::CommandRequest);
    message[1] = Value(game::CommandId::PlaceBuilding);
    message[2] = kCommandBytes;
    message[4] = static_cast<std::uint8_t>(x >> 8);
    message[5] = static_cast<std::uint8_t>(x);
    message[6] = static_cast<std::uint8_t>(y >> 8);
    message[7] = static_cast<std::uint8_t>(y);
    message[8] = 0;
    message[9] = static_cast<std::uint8_t>(Value(type));
    message[10] = static_cast<std::uint8_t>(player);
    Push(self, message);
}

// SetTradeRoute: player, kind, building (word), then a word pair (x, y) or
// the bytes (line, amount).
void PushTradeRoute(game::CLogicThread* self, U player, U kind, U building, U a, U b) {
    alignas(4) std::uint8_t message[kCommandBytes] = {};
    message[0] = Value(game::NetMessage::CommandRequest);
    message[1] = Value(game::CommandId::SetTradeRoute);
    message[2] = kCommandBytes;
    message[4] = static_cast<std::uint8_t>(player);
    message[5] = static_cast<std::uint8_t>(kind);
    message[6] = static_cast<std::uint8_t>(building >> 8);
    message[7] = static_cast<std::uint8_t>(building);
    message[8] = static_cast<std::uint8_t>(a >> 8);
    message[9] = static_cast<std::uint8_t>(a);
    message[10] = static_cast<std::uint8_t>(b >> 8);
    message[11] = static_cast<std::uint8_t>(b);
    Push(self, message);
}

// The next tile from the trader's search position where a marketplace may go
// now; pushes PlaceBuilding for it. False when there is none.
bool PlaceSite(game::CLogicThread* self, U player, Trader& trader) {
    game::CGameData* world = self->world;
    using CheckFn = U(__fastcall*)(game::CGameData*, void*, U, U, U, U, U);
    for (U i = trader.nextOffset; i < kSearchOffsets; ++i) {
        const game::layout::MapOffset& offset = world->offsets[i];
        const std::int32_t maxDistance =
            trader.type == game::BuildingType::Harbour ? kHarbourMaxDistance : kSiteMaxDistance;
        if (offset.distance < kSiteMinDistance || offset.distance > maxDistance) {
            continue;
        }
        const std::int32_t x = static_cast<std::int32_t>(trader.homeX) + offset.dx;
        const std::int32_t y = static_cast<std::int32_t>(trader.homeY) + offset.dy;
        if (!OnMap(world, x, y)) {
            continue;
        }
        const U size = reinterpret_cast<CheckFn>(kCheckBuildingSite)(world, nullptr, static_cast<U>(x),
                                                                       static_cast<U>(y),
                                                                       Value(trader.type), player, kCheckOnly) &
                       0xff;
        if (size == 0) {
            continue;
        }
        trader.nextOffset = i + 1;
        trader.siteX = static_cast<U>(x);
        trader.siteY = static_cast<U>(y);
        trader.placedTick = game::g_gameTick;
        trader.phase = Phase::Placed;
        ++trader.attempts;
        PushPlaceBuilding(self, player, trader.siteX, trader.siteY, trader.type);
        S3RE_LOG("trade-test: tick %u: player %u places a %s at %u,%u (home %u,%u, earth class %u)",
                 game::g_gameTick.get(), player, Name(trader), trader.siteX, trader.siteY, trader.homeX,
                 trader.homeY, size);
        return true;
    }
    return false;
}

// The building on the trader's site tile, 0 if none.
U SiteBuilding(const game::CGameData* world, const Trader& trader) {
    const game::layout::Tile& tile = world->tiles[trader.siteX][trader.siteY];
    if ((tile.flags & game::layout::kTileHasBuilding) == 0) {
        return 0;
    }
    return tile.object_number;
}

// The first land tile minDistance..maxDistance from the home in walk region
// `region`; false if none.
bool FindRouteTile(const game::CGameData* world, const Trader& trader, std::uint8_t region,
                   std::int32_t minDistance, std::int32_t maxDistance, U& foundX, U& foundY) {
    for (U i = 0; i < kSearchOffsets; ++i) {
        const game::layout::MapOffset& offset = world->offsets[i];
        if (offset.distance < minDistance || offset.distance > maxDistance) {
            continue;
        }
        const std::int32_t x = static_cast<std::int32_t>(trader.homeX) + offset.dx;
        const std::int32_t y = static_cast<std::int32_t>(trader.homeY) + offset.dy;
        if (!OnMap(world, x, y)) {
            continue;
        }
        const game::layout::Tile& tile = world->tiles[x][y];
        if (tile.walk_region != region ||
            (tile.terrain & game::kTerrainClassMask) == game::kTerrainClassWater) {
            continue;
        }
        foundX = static_cast<U>(x);
        foundY = static_cast<U>(y);
        return true;
    }
    return false;
}

bool IsWater(const game::layout::Tile& tile) {
    return (tile.terrain & game::kTerrainClassMask) == game::kTerrainClassWater;
}

// A harbour's end point: the first land tile (walk region != 0)
// kHarbourEndMin..kHarbourEndMax tiles from (x, y) with water within 4 tiles.
bool FindCoastTile(const game::CGameData* world, U x0, U y0, U& foundX, U& foundY) {
    for (U i = 0; i < kSearchOffsets * 3; ++i) {
        const game::layout::MapOffset& offset = world->offsets[i];
        if (offset.distance < kHarbourEndMin || offset.distance > kHarbourEndMax) {
            continue;
        }
        const std::int32_t x = static_cast<std::int32_t>(x0) + offset.dx;
        const std::int32_t y = static_cast<std::int32_t>(y0) + offset.dy;
        if (!OnMap(world, x, y) || world->tiles[x][y].walk_region == 0 || IsWater(world->tiles[x][y])) {
            continue;
        }
        for (U k = 0; k < kCoastOffsets; ++k) {
            const std::int32_t cx = x + world->offsets[k].dx;
            const std::int32_t cy = y + world->offsets[k].dy;
            if (OnMap(world, cx, cy) && IsWater(world->tiles[cx][cy])) {
                foundX = static_cast<U>(x);
                foundY = static_cast<U>(y);
                return true;
            }
        }
    }
    return false;
}

void PushHarbourDock(game::CLogicThread* self, U player, U building, U x, U y) {
    alignas(4) std::uint8_t message[kCommandBytes] = {};
    message[0] = Value(game::NetMessage::CommandRequest);
    message[1] = Value(game::CommandId::SetHarbourDock);
    message[2] = kCommandBytes;
    message[4] = static_cast<std::uint8_t>(x >> 8);
    message[5] = static_cast<std::uint8_t>(x);
    message[6] = static_cast<std::uint8_t>(y >> 8);
    message[7] = static_cast<std::uint8_t>(y);
    message[8] = static_cast<std::uint8_t>(building >> 8);
    message[9] = static_cast<std::uint8_t>(building);
    message[10] = static_cast<std::uint8_t>(player);
    Push(self, message);
}

void ConfigureHarbour(game::CLogicThread* self, U player, U building) {
    const game::CGameData* world = self->world;
    const game::layout::Building& record = world->buildings[building];
    // The dock first (SetHarbourDock 23, as a click on the water on the
    // harbour's dock page sends): the nearest open water (terrain 5) within
    // 20 tiles; the commands of one step run in order, so the route
    // commands below find the landing direction set.
    U waterX = 0, waterY = 0;
    bool water = false;
    for (U i = 0; i < kDockOffsets && !water; ++i) {
        const std::int32_t x = static_cast<std::int32_t>(record.x) + world->offsets[i].dx;
        const std::int32_t y = static_cast<std::int32_t>(record.y) + world->offsets[i].dy;
        if (OnMap(world, x, y) && world->tiles[x][y].terrain == game::kTerrainWater5) {
            waterX = static_cast<U>(x);
            waterY = static_cast<U>(y);
            water = true;
        }
    }
    if (water) {
        PushHarbourDock(self, player, building, waterX, waterY);
    }
    S3RE_LOG("trade-test: tick %u: player %u: harbour dock %s %u,%u", game::g_gameTick.get(), player,
             water ? "towards" : "none", waterX, waterY);
    U endX = 0, endY = 0;
    const bool end = FindCoastTile(world, record.x, record.y, endX, endY);
    S3RE_LOG("trade-test: tick %u: player %u: harbour %u at %u,%u built (landing direction %u); end %s %u,%u",
             game::g_gameTick.get(), player, building, record.x, record.y, record.dock_direction,
             end ? "at" : "none", endX, endY);
    PushTradeRoute(self, player, kSetMode, building, kModeOwn << 8, 0);
    if (end) {
        PushTradeRoute(self, player, kSetEndPoint, building, endX, endY);
    }
    for (U line = 0; line < kOrderedLines; ++line) {
        PushTradeRoute(self, player, kOrderFull, building, line << 8, 0);
    }
}

void PushDestroy(game::CLogicThread* self, U player, U building) {
    alignas(4) std::uint8_t message[kCommandBytes] = {};
    message[0] = Value(game::NetMessage::CommandRequest);
    message[1] = Value(game::CommandId::DestroyBuilding);
    message[2] = kCommandBytes;
    message[4] = static_cast<std::uint8_t>(building >> 8);
    message[5] = static_cast<std::uint8_t>(building);
    message[6] = static_cast<std::uint8_t>(player);
    Push(self, message);
}

// After the route commands ran (kLogDelay ticks after they were pushed):
// the trade record as the commands left it.
void LogTrade(const game::CGameData* world, U player, const Trader& trader) {
    const game::layout::Building& record = world->buildings[trader.building];
    const game::layout::Trade& trade = world->trades[record.trade];
    S3RE_LOG("trade-test: tick %u: player %u: %s %u: trade %u mode %u, route %u,%u %u,%u %u,%u end %u,%u",
             game::g_gameTick.get(), player, Name(trader), trader.building, record.trade, trade.mode,
             trade.route_x[0], trade.route_y[0], trade.route_x[1], trade.route_y[1], trade.route_x[2],
             trade.route_y[2], trade.route_x[3], trade.route_y[3]);
}

void Configure(game::CLogicThread* self, U player, Trader& trader, U building) {
    trader.building = building;
    trader.configuredTick = game::g_gameTick;
    trader.phase = Phase::Configured;
    if (trader.type == game::BuildingType::Harbour) {
        ConfigureHarbour(self, player, building);
        return;
    }
    const game::CGameData* world = self->world;
    const game::layout::Building& record = world->buildings[building];
    const std::uint8_t region = world->tiles[record.door_x][record.door_y].walk_region;
    U endX = 0, endY = 0, p1x = 0, p1y = 0, p2x = 0, p2y = 0;
    const bool end = FindRouteTile(world, trader, region, kEndMin, kEndMax, endX, endY);
    const bool first = FindRouteTile(world, trader, region, kPoint1Min, kPoint1Max, p1x, p1y);
    const bool second = FindRouteTile(world, trader, region, kPoint2Min, kPoint2Max, p2x, p2y);
    S3RE_LOG("trade-test: tick %u: player %u: marketplace %u at %u,%u built (door %u,%u, walk region %u); "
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
    for (U line = 0; line < kOrderedLines; ++line) {
        PushTradeRoute(self, player, kOrderFull, building, line << 8, 0);
    }
}

void Start(game::CLogicThread* self) {
    const game::CGameData* world = self->world;
    for (U p = 0; p < game::layout::kPlayers; ++p) {
        U homeX = 0, homeY = 0;
        if (world->players[p].active == 0 || !FindPlayerHome(world, p, homeX, homeY)) {
            continue;
        }
        for (U k = 0; k < kKinds; ++k) {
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


void Update(game::CLogicThread* self, U p, Trader& trader, U tick) {
    game::CGameData* world = self->world;
    if (trader.phase == Phase::Configured) {
        if (tick == trader.configuredTick + kLogDelay) {
            LogTrade(world, p, trader);
        } else if (tick - trader.configuredTick >= kDestroyDelay) {
            LogTrade(world, p, trader);
            S3RE_LOG("trade-test: tick %u: player %u destroys its %s %u", tick, p, Name(trader), trader.building);
            PushDestroy(self, p, trader.building);
            trader.phase = Phase::Destroyed;
        }
        return;
    }
    if (trader.phase != Phase::Placed) {
        return;
    }
    const U building = SiteBuilding(world, trader);
    const bool ours = building != 0 && game::TypeOf(world->buildings[building]) == trader.type &&
                      world->buildings[building].owner == p;
    if (!ours) {
        if (tick - trader.placedTick < kSiteWait) {
            return;
        }
        S3RE_LOG("trade-test: tick %u: player %u: no %s site at %u,%u; next place", tick, p, Name(trader),
                 trader.siteX, trader.siteY);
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
    const U at = TradeTestTick();
    if (at == 0 || self->world == nullptr || game::g_gameTick < at) {
        return;
    }
    const U tick = game::g_gameTick;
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
    for (U p = 0; p < game::layout::kPlayers; ++p) {
        for (Trader& trader : g_traders[p]) {
            Update(self, p, trader, tick);
        }
    }
}

}  // namespace s3re::tooling
