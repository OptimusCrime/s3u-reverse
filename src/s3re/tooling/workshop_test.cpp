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
#include "game/world.h"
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

constexpr int kMinDistance = 6;
constexpr int kMaxWorkshopDistance = 18;
constexpr int kMaxShipyardDistance = 30;
constexpr int kSiteWait = 10;  // ticks for a placed site to appear, or an order to arrive
constexpr int kMaxAttempts = 20;
constexpr std::uint32_t kProductTicks = 4000;

// SetWorkshopProduction's value: the product (high nibble) and the race.
constexpr int kStop = 0;
constexpr int kFirstMachine = 0x10, kSecondMachine = 0x20;
constexpr int kFirstShip = 0x30, kSecondShip = 0x40;
constexpr std::uint8_t kNoExtraTiles = 0xff;

constexpr int kShipsWatched = 4;
constexpr int kLoadDelay = 100, kFirstHitDelay = 300, kHitInterval = 50, kHits = 3;
constexpr std::uint32_t kHitTime = 20;  // ticks the shot flies
constexpr int kHitDamage = 100;         // a ship's health is 250

// S3RE_WORKSHOP_TEST, or 0 if unset.
std::uint32_t WorkshopTestTick() {
    static const std::uint32_t value = [] {
        char text[32] = {};
        const int length = LauncherOption("S3RE_WORKSHOP_TEST", text, sizeof(text));
        return (length > 0 && length < sizeof(text)) ? static_cast<std::uint32_t>(std::strtoul(text, nullptr, 10)) : 0U;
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
    int building = 0;
    int siteX = 0, siteY = 0;
    int homeX = 0, homeY = 0;
    int nextOffset = 0;
    int attempts = 0;
    std::uint32_t since = 0;  // the tick of the last command or stage
    bool ordered = false;     // the stage's product is ordered
    bool stopping = false;    // the stop is sent
};

struct Ship {
    int settler = 0;
    std::uint32_t since = 0;
};

// Only touched by the logic thread.
bool g_started = false;
std::uint32_t g_lastTick = 0xffffffffu;
Workshop g_workshops[game::layout::kPlayers][2];
Ship g_ships[game::layout::kPlayers][kShipsWatched];

bool IsShipyard(const Workshop& w) { return w.type == BuildingType::Shipyard; }

BuildingType WorkshopOfRace(game::Race race) {
    switch (race) {
    case game::Race::Egyptian: return BuildingType::BallistaWorkshop;
    case game::Race::Asian: return BuildingType::CannonWorkshop;
    case game::Race::Amazon: return BuildingType::LargeGong;
    default: return BuildingType::CatapultWorkshop;
    }
}

// SetWorkshopProduction: player, value, building (word).
void PushProduction(game::CLogicThread* self, int player, int building, int value) {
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

// LoadAmmunition: player, settler (word).
void PushLoadAmmunition(game::CLogicThread* self, int player, int ship) {
    alignas(4) std::uint8_t message[kTestCommandBytes] = {};
    message[0] = Value(game::NetMessage::CommandRequest);
    message[1] = Value(game::CommandId::LoadAmmunition);
    message[2] = kTestCommandBytes;
    message[4] = static_cast<std::uint8_t>(player);
    message[5] = static_cast<std::uint8_t>(ship >> 8);
    message[6] = static_cast<std::uint8_t>(ship);
    PushCommand(self, message);
}

void PlaceSite(game::CLogicThread* self, int player, Workshop& w) {
    const int maxDistance = IsShipyard(w) ? kMaxShipyardDistance : kMaxWorkshopDistance;
    if (++w.attempts > kMaxAttempts || !FindSite(self->world.get(), player, w.type, w.homeX, w.homeY, kMinDistance,
                                                 maxDistance, w.nextOffset, w.siteX, w.siteY)) {
        S3RE_LOG("workshop-test: tick %u: player %u: no place for building type %u", game::g_gameTick.get(), player,
                 static_cast<std::uint32_t>(Value(w.type)));
        w.stage = Stage::Done;
        return;
    }
    w.stage = Stage::Site;
    w.since = game::g_gameTick;
    PushPlaceBuilding(self, player, w.siteX, w.siteY, w.type);
    S3RE_LOG("workshop-test: tick %u: player %u places building type %u at %u,%u", game::g_gameTick.get(), player,
             static_cast<std::uint32_t>(Value(w.type)), w.siteX, w.siteY);
}

void Start(game::CLogicThread* self) {
    const game::CGameData* world = self->world.get();
    for (int p = 0; p < game::layout::kPlayers; ++p) {
        int homeX = 0, homeY = 0;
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

void Enter(Workshop& w, int player, Stage stage) {
    w.stage = stage;
    w.since = game::g_gameTick;
    w.ordered = false;
    w.stopping = false;
    S3RE_LOG("workshop-test: tick %u: player %u: building %u: %s", game::g_gameTick.get(), player, w.building,
             Name(stage));
}

void UpdateSite(game::CLogicThread* self, int player, Workshop& w) {
    const game::CGameData* world = self->world.get();
    const int building = SiteBuilding(world, player, w.type, w.siteX, w.siteY);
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
    int waterX = 0, waterY = 0;
    if (FindOpenWater(world, w.siteX, w.siteY, waterX, waterY)) {
        PushDock(self, game::CommandId::SetShipyardDock, player, building, waterX, waterY);
    }
    Enter(w, player, Stage::Dock);
}

// A stage with a product: order it; then stop, crush or wait for it.
void UpdateProduct(game::CLogicThread* self, int player, Workshop& w) {
    const game::CGameData* world = self->world.get();
    const std::uint32_t tick = game::g_gameTick;
    const game::layout::Building& building = world->buildings[w.building];
    const bool second = w.stage == Stage::Second;
    const int product = IsShipyard(w) ? (second ? kSecondShip : kFirstShip) : (second ? kSecondMachine : kFirstMachine);
    if (!w.ordered) {
        PushProduction(self, player, w.building, product | static_cast<std::uint32_t>(world->players[player].race));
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
    const bool tilesTaken = building.workshop.units_left != kNoExtraTiles;
    if (w.stage == Stage::Crush && tilesTaken) {
        PushDestroyBuilding(self, player, w.building);
        Enter(w, player, Stage::Done);
        return;
    }
    if (!w.stopping && ((w.stage == Stage::Stop && tilesTaken) || tick - w.since >= kProductTicks)) {
        S3RE_LOG("workshop-test: tick %u: player %u: building %u: stopped (state %u, extra tiles %u)", tick, player,
                 w.building, building.workshop.state, building.workshop.units_left);
        PushProduction(self, player, w.building, kStop);
        w.stopping = true;
        w.since = tick;
    }
}

void Update(game::CLogicThread* self, int player, Workshop& w) {
    if (w.stage == Stage::Done) {
        return;
    }
    if (w.stage == Stage::Site) {
        UpdateSite(self, player, w);
        return;
    }
    if (SiteBuilding(self->world.get(), player, w.type, w.siteX, w.siteY) != w.building) {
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
    const game::SettlerType type = settler.art;
    return type == game::SettlerType::TradeShip || type == game::SettlerType::Ferry;
}

// Ships that appeared since are watched from now on.
void WatchShips(const game::CGameData* world) {
    for (int n = 1; n <= world->settler_high_water; ++n) {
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
                S3RE_LOG("workshop-test: tick %u: player %u has ship %u (type %u)", ship.since,
                         std::uint32_t{settler.owner}, n, static_cast<std::uint32_t>(Value(settler.art)));
                break;
            }
        }
    }
}

void UpdateShip(game::CLogicThread* self, int player, const Ship& ship) {
    const game::layout::Settler& settler = self->world->settlers[ship.settler];
    if (ship.settler == 0 || settler.owner != player || !IsShip(settler)) {
        return;
    }
    const int age = game::g_gameTick - ship.since;
    if (age == kLoadDelay) {
        PushLoadAmmunition(self, player, ship.settler);
    }
    if (age >= kFirstHitDelay && age < kFirstHitDelay + kHits * kHitInterval &&
        (age - kFirstHitDelay) % kHitInterval == 0) {
        S3RE_LOG("workshop-test: tick %u: a shot at ship %u (health %u, passengers %u)", game::g_gameTick.get(),
                 ship.settler, std::uint32_t{settler.health}, std::uint32_t{settler.passengers});
        self->world->AddTimer(game::layout::TimerType::ShipHit, kHitTime,
                              {static_cast<std::uint32_t>(ship.settler), kHitDamage});
    }
}

}  // namespace

void WorkshopTestIfDue(game::CLogicThread* self) {
    const std::uint32_t at = WorkshopTestTick();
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
        S3RE_LOG("workshop-test: start at tick %u", tick);
        Start(self);
        return;
    }
    WatchShips(self->world.get());
    for (int p = 0; p < game::layout::kPlayers; ++p) {
        for (Workshop& w : g_workshops[p]) {
            Update(self, p, w);
        }
        for (const Ship& ship : g_ships[p]) {
            UpdateShip(self, p, ship);
        }
    }
}

}  // namespace s3re::tooling
