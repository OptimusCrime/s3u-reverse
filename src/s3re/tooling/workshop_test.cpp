// --workshop-test <tick> (S3RE_WORKSHOP_TEST): war machine workshops and
// shipyards at work in a real game, for the whole-game checks
// (tools/check_scripted.py, tools/check_maps.py). Computer players hardly
// build them and no recorded game stopped or lost one at work, so this
// tooling makes every player do it, with the commands a player's clicks send.
//
// It changes the game, identically in original and ours mode: it runs on the
// logic thread after a step, once per game tick, and reads only the
// deterministic world. Every active player with a home (FindPlayerHome) gets
// a workshop of its race (catapult 31, ballista 47, cannon 48, large gong 50)
// 6..18 tiles from it and a shipyard (32) 6..30 tiles from it, whose dock is
// set towards the nearest open water. Once built, each goes through the
// stages below, one SetWorkshopProduction (19) after the other:
//   Stop     the first product (0x10; shipyard 0x30, a trade ship), stopped
//            (0) as soon as the building has taken its extra tiles:
//            ReleaseBuildingExtraTiles through StopProduction;
//   First    the first product, finished (WorkshopCheck, GongProduction);
//   Second   the second one (0x20 ammunition; 0x40 a ferry), finished;
//   Crush    the first product again; the building is destroyed as soon as
//            it has its extra tiles (CrushBuilding).
// A product that is not finished within kProductTicks is stopped.
// A ship that appeared is told to load (LoadShip 25: the war machines waiting
// near it) and then hit three times by event type 7, as SoldierShoot's shots
// at ships add it: the third hit sinks it (UpdateEnvironment).
// "workshop-test:" lines in s3re.log.

#include "tooling/workshop_test.h"

#include "game/enums/buildings.h"
#include "game/enums/commands.h"
#include "game/enums/races.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/typed_fields.h"
#include "game/world.h"
#include "game/world_methods.h"
#include "log.h"
#include "system/environment_variables.h"
#include "tooling/spell_test.h"
#include "tooling/test_commands.h"

#include <cstdint>
#include <cstdlib>

namespace s3re::tooling {

namespace {

using game::BuildingType;
using game::Value;
using U = std::uint32_t;

constexpr std::int32_t kMinDistance = 6;
constexpr std::int32_t kMaxWorkshopDistance = 18;
constexpr std::int32_t kMaxShipyardDistance = 30;
constexpr U kSiteWait = 10;  // ticks for a placed site to appear, or an order to arrive
constexpr U kMaxAttempts = 20;
constexpr U kProductTicks = 4000;

// SetWorkshopProduction's value: the product (high nibble) and the race.
constexpr U kStop = 0;
constexpr U kFirstMachine = 0x10, kSecondMachine = 0x20;
constexpr U kFirstShip = 0x30, kSecondShip = 0x40;
constexpr std::uint8_t kNoExtraTiles = 0xff;

constexpr U kShipsWatched = 4;
constexpr U kLoadDelay = 100, kFirstHitDelay = 300, kHitInterval = 50, kHits = 3;
constexpr U kEventShipHit = 7;
constexpr U kHitTime = 20;     // ticks the shot flies
constexpr U kHitDamage = 100;  // a ship's health is 250

// S3RE_WORKSHOP_TEST, or 0 if unset.
U WorkshopTestTick() {
    static const U value = [] {
        char text[32] = {};
        const std::uint32_t length = LauncherOption("S3RE_WORKSHOP_TEST", text, sizeof(text));
        return (length > 0 && length < sizeof(text)) ? static_cast<U>(std::strtoul(text, nullptr, 10)) : 0U;
    }();
    return value;
}

enum class Stage { Site, Dock, Stop, First, Second, Crush, Done };

const char* Name(Stage stage) {
    switch (stage) {
    case Stage::Site: return "site";
    case Stage::Dock: return "dock";
    case Stage::Stop: return "stop";
    case Stage::First: return "first product";
    case Stage::Second: return "second product";
    case Stage::Crush: return "crush";
    case Stage::Done: return "done";
    }
    return "";
}

struct Workshop {
    BuildingType type = BuildingType::CatapultWorkshop;
    Stage stage = Stage::Done;
    U building = 0;
    U siteX = 0, siteY = 0;
    U homeX = 0, homeY = 0;
    U nextOffset = 0;
    U attempts = 0;
    U since = 0;        // the tick of the last command or stage
    bool ordered = false;   // the stage's product is ordered
    bool stopping = false;  // the stop is sent
};

struct Ship {
    U settler = 0;
    U since = 0;
};

// Only touched by the logic thread.
bool g_started = false;
U g_lastTick = 0xffffffffu;
Workshop g_workshops[game::layout::kPlayers][2];
Ship g_ships[game::layout::kPlayers][kShipsWatched];

bool IsShipyard(const Workshop& w) { return w.type == BuildingType::Shipyard; }

BuildingType WorkshopOfRace(std::int32_t race) {
    switch (static_cast<game::Race>(race)) {
    case game::Race::Egyptian: return BuildingType::BallistaWorkshop;
    case game::Race::Asian: return BuildingType::CannonWorkshop;
    case game::Race::Amazon: return BuildingType::LargeGong;
    default: return BuildingType::CatapultWorkshop;
    }
}

// SetWorkshopProduction: player, value, building (word).
void PushProduction(game::CLogicThread* self, U player, U building, U value) {
    alignas(4) std::uint8_t message[kTestCommandBytes] = {};
    message[0] = Value(game::NetMessage::CommandRequest);
    message[1] = Value(game::CommandId::SetWorkshopProduction);
    message[2] = kTestCommandBytes;
    message[4] = static_cast<std::uint8_t>(player);
    message[5] = static_cast<std::uint8_t>(value);
    message[6] = static_cast<std::uint8_t>(building >> 8);
    message[7] = static_cast<std::uint8_t>(building);
    PushCommand(self, message);
}

// LoadShip: player, ship (word).
void PushLoadShip(game::CLogicThread* self, U player, U ship) {
    alignas(4) std::uint8_t message[kTestCommandBytes] = {};
    message[0] = Value(game::NetMessage::CommandRequest);
    message[1] = Value(game::CommandId::LoadShip);
    message[2] = kTestCommandBytes;
    message[4] = static_cast<std::uint8_t>(player);
    message[5] = static_cast<std::uint8_t>(ship >> 8);
    message[6] = static_cast<std::uint8_t>(ship);
    PushCommand(self, message);
}

void PlaceSite(game::CLogicThread* self, U player, Workshop& w) {
    const std::int32_t maxDistance = IsShipyard(w) ? kMaxShipyardDistance : kMaxWorkshopDistance;
    if (++w.attempts > kMaxAttempts || !FindSite(self->world, player, w.type, w.homeX, w.homeY, kMinDistance,
                                                 maxDistance, w.nextOffset, w.siteX, w.siteY)) {
        S3RE_LOG("workshop-test: tick %u: player %u: no place for building type %u", game::g_gameTick.get(), player,
                 static_cast<U>(Value(w.type)));
        w.stage = Stage::Done;
        return;
    }
    w.stage = Stage::Site;
    w.since = game::g_gameTick;
    PushPlaceBuilding(self, player, w.siteX, w.siteY, w.type);
    S3RE_LOG("workshop-test: tick %u: player %u places building type %u at %u,%u", game::g_gameTick.get(), player,
             static_cast<U>(Value(w.type)), w.siteX, w.siteY);
}

void Start(game::CLogicThread* self) {
    const game::CGameData* world = self->world;
    for (U p = 0; p < game::layout::kPlayers; ++p) {
        U homeX = 0, homeY = 0;
        if (world->players[p].active == 0 || !FindPlayerHome(world, p, homeX, homeY)) {
            continue;
        }
        g_workshops[p][0].type = WorkshopOfRace(world->players[p].race);
        g_workshops[p][1].type = BuildingType::Shipyard;
        for (Workshop& w : g_workshops[p]) {
            w.homeX = homeX;
            w.homeY = homeY;
            PlaceSite(self, p, w);
        }
    }
}

void Enter(Workshop& w, U player, Stage stage) {
    w.stage = stage;
    w.since = game::g_gameTick;
    w.ordered = false;
    w.stopping = false;
    S3RE_LOG("workshop-test: tick %u: player %u: building %u: %s", game::g_gameTick.get(), player, w.building,
             Name(stage));
}

void UpdateSite(game::CLogicThread* self, U player, Workshop& w) {
    const game::CGameData* world = self->world;
    const U building = SiteBuilding(world, player, w.type, w.siteX, w.siteY);
    if (building == 0) {
        if (game::g_gameTick - w.since >= kSiteWait) {
            PlaceSite(self, player, w);
        }
        return;
    }
    if (world->buildings[building].buildup != 0) {
        return;
    }
    w.building = building;
    if (!IsShipyard(w)) {
        Enter(w, player, Stage::Stop);
        return;
    }
    U waterX = 0, waterY = 0;
    if (FindOpenWater(world, w.siteX, w.siteY, waterX, waterY)) {
        PushDock(self, game::CommandId::SetShipyardDock, player, building, waterX, waterY);
    }
    Enter(w, player, Stage::Dock);
}

// A stage with a product: order it; then stop, crush or wait for it.
void UpdateProduct(game::CLogicThread* self, U player, Workshop& w) {
    const game::CGameData* world = self->world;
    const U tick = game::g_gameTick;
    const game::layout::Building& building = world->buildings[w.building];
    const bool second = w.stage == Stage::Second;
    const U product = IsShipyard(w) ? (second ? kSecondShip : kFirstShip) : (second ? kSecondMachine : kFirstMachine);
    if (!w.ordered) {
        PushProduction(self, player, w.building, product | static_cast<U>(world->players[player].race));
        w.ordered = true;
        w.since = tick;
        return;
    }
    if (tick - w.since < kSiteWait) {
        return;
    }
    if (building.workshop.state == 0) {  // finished, stopped or refused
        Enter(w, player, static_cast<Stage>(static_cast<int>(w.stage) + 1));
        return;
    }
    const bool tilesTaken = building.workshop.extra_tiles != kNoExtraTiles;
    if (w.stage == Stage::Crush && tilesTaken) {
        PushDestroyBuilding(self, player, w.building);
        Enter(w, player, Stage::Done);
        return;
    }
    if (!w.stopping && ((w.stage == Stage::Stop && tilesTaken) || tick - w.since >= kProductTicks)) {
        S3RE_LOG("workshop-test: tick %u: player %u: building %u: stopped (state %u, extra tiles %u)", tick, player,
                 w.building, building.workshop.state, building.workshop.extra_tiles);
        PushProduction(self, player, w.building, kStop);
        w.stopping = true;
        w.since = tick;
    }
}

void Update(game::CLogicThread* self, U player, Workshop& w) {
    if (w.stage == Stage::Done) {
        return;
    }
    if (w.stage == Stage::Site) {
        UpdateSite(self, player, w);
        return;
    }
    if (SiteBuilding(self->world, player, w.type, w.siteX, w.siteY) != w.building) {
        S3RE_LOG("workshop-test: tick %u: player %u lost building %u", game::g_gameTick.get(), player, w.building);
        w.stage = Stage::Done;
        return;
    }
    if (w.stage == Stage::Dock) {
        if (game::g_gameTick - w.since >= kSiteWait) {
            Enter(w, player, Stage::Stop);
        }
        return;
    }
    UpdateProduct(self, player, w);
}

bool IsShip(const game::layout::Settler& settler) {
    const game::SettlerType type = game::TypeOf(settler);
    return type == game::SettlerType::TradeShip || type == game::SettlerType::Ferry;
}

// Ships that appeared since are watched from now on.
void WatchShips(const game::CGameData* world) {
    for (U n = 1; n <= world->settler_high_water; ++n) {
        const game::layout::Settler& settler = world->settlers[n];
        if (settler.owner >= game::layout::kPlayers || !IsShip(settler)) {
            continue;
        }
        for (Ship& ship : g_ships[settler.owner]) {
            if (ship.settler == n) {
                break;
            }
            if (ship.settler == 0) {
                ship.settler = n;
                ship.since = game::g_gameTick;
                S3RE_LOG("workshop-test: tick %u: player %u has ship %u (type %u)", ship.since, U{settler.owner}, n,
                         static_cast<U>(Value(game::TypeOf(settler))));
                break;
            }
        }
    }
}

void UpdateShip(game::CLogicThread* self, U player, const Ship& ship) {
    const game::layout::Settler& settler = self->world->settlers[ship.settler];
    if (ship.settler == 0 || settler.owner != player || !IsShip(settler)) {
        return;
    }
    const U age = game::g_gameTick - ship.since;
    if (age == kLoadDelay) {
        PushLoadShip(self, player, ship.settler);
    }
    if (age >= kFirstHitDelay && age < kFirstHitDelay + kHits * kHitInterval &&
        (age - kFirstHitDelay) % kHitInterval == 0) {
        S3RE_LOG("workshop-test: tick %u: a shot at ship %u (health %u, passengers %u)", game::g_gameTick.get(),
                 ship.settler, U{settler.health}, U{settler.passengers});
        self->world->AddTimer(kEventShipHit, kHitTime, ship.settler, kHitDamage, 0, 0, 0, 0, 0, 0);
    }
}

}  // namespace

void WorkshopTestIfDue(game::CLogicThread* self) {
    const U at = WorkshopTestTick();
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
        S3RE_LOG("workshop-test: start at tick %u", tick);
        Start(self);
        return;
    }
    WatchShips(self->world);
    for (U p = 0; p < game::layout::kPlayers; ++p) {
        for (Workshop& w : g_workshops[p]) {
            Update(self, p, w);
        }
        for (const Ship& ship : g_ships[p]) {
            UpdateShip(self, p, ship);
        }
    }
}

}  // namespace s3re::tooling
