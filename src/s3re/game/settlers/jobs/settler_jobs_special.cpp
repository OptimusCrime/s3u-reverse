// UpdateSettlers: the special workers (settler_jobs.h): the shipyard worker (jobs 314..324), the trade ships and ferries at
// the harbour and the marketplace (308, 310, 331, 332), the healer (333..336), a shooting soldier's reload (337), the thief
// (338, 403, 404), the beekeeper (353..369), the alchemist (339..352), the mead maker (380..389), the war machine
// workshops' gong order (400..402), the plain "wait ten ticks" handler of jobs 23, 141, 325, 326 and job 304.

#include "game/debug_log.h"
#include "game/enums/objects.h"
#include "game/settlers/jobs/settler_jobs.h"
#include "game/settlers/ship_cargo.h"
#include "game/world.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game::settler_jobs {

namespace {

using B = BuildingType;
using G = Good;
using layout::MapOffset;
using layout::Trade;

constexpr std::uint16_t kRouteUnset = 0xffff;  // Trade::route_x / route_y
constexpr std::uint8_t kFreeOwner = 0xff;      // Tile::owner
constexpr Good kPileGoodNone = Good::Empty;    // Pile::good of an empty building pile
constexpr std::uint8_t kTileNoThief = 0x20;    // Tile::flags: a thief takes nothing here (probably)
constexpr std::uint8_t kTileBlocking = 0x09;   // Tile::flags bits 0 and 3: occupied
constexpr std::uint8_t kGongOrdered = 0x13;    // Building kind byte +0x1f: a gong is ordered (UpdateEconomy)

Trade& TradeAt(CGameData* world, std::uint32_t n) { return *(world->trades + n); }
// The tile `rows` x-steps from (x, y) (one row = 0x300 tiles).
Tile& TileRows(CGameData* world, std::uint32_t x, std::uint32_t y, std::int32_t rows) {
    return TileAtOffset(world, TileOffset(x, y) + static_cast<std::uint32_t>(rows) * kTileRowBytes);
}
// The tile `steps` y-steps from (x, y).
Tile& TileSteps(CGameData* world, std::uint32_t x, std::uint32_t y, std::int32_t steps) {
    return TileAtOffset(world, TileOffset(x, y) + static_cast<std::uint32_t>(steps) * kTileBytes);
}
void SetTargetToDoor(SettlerContext& ctx) {
    const Building& b = ctx.Workplace();
    ctx.SetTarget(b.door_x, b.door_y);
}

// ---------------------------------------------------------------- trade routes
// A route has up to four points (route_x/route_y, 0xffff = unset); the last
// one is the destination harbour or marketplace.

// Whether a point of the trade's route lies in another region than the settler's tile: the walk region (jobs 308, 310) or
// the economy area (jobs 331, 332).
bool RouteLeavesRegion(SettlerContext& ctx, const Trade& trade, bool byArea) {
    bool elsewhere = false;
    for (int k = 0; k < 4; ++k) {
        if (trade.route_x[k] == kRouteUnset) {
            continue;
        }
        const std::uint32_t x = trade.route_x[k];
        const std::uint32_t y = trade.route_y[k];
        const Tile& here = ctx.OwnTile();
        const Tile& point = TileAt(ctx.world, x, y);
        if (byArea ? here.area != point.area : here.walk_region != point.walk_region) {
            elsewhere = true;
        }
    }
    return elsewhere;
}

// The count-th point of a walk: the first is the target, the next three go
// into the path cache.
void SetRoutePoint(SettlerContext& ctx, std::uint32_t count, std::uint32_t x, std::uint32_t y) {
    if (count == 0) {
        ctx.SetTarget(x, y);
    } else {
        std::uint16_t* const point = ctx.settler.path_cache + 2 * (count - 1);
        point[0] = static_cast<std::uint16_t>(x);
        point[1] = static_cast<std::uint16_t>(y);
    }
}

// Along the route, points 0..3.
void FollowRoute(SettlerContext& ctx, const Trade& trade) {
    std::uint32_t count = 0;
    for (int k = 0; k < 4; ++k) {
        if (trade.route_x[k] == kRouteUnset) {
            continue;
        }
        SetRoutePoint(ctx, count, trade.route_x[k], trade.route_y[k]);
        ++count;
    }
}

void ClearRoute(Trade& trade) {
    for (int k = 0; k < 4; ++k) {
        trade.route_x[k] = kRouteUnset;
        trade.route_y[k] = kRouteUnset;
    }
}

// Back along the route: points 2, 1, 0 (those set), then home.
void ReturnAlongRoute(SettlerContext& ctx, const Trade& trade, Job job, bool ship, TilePosition home) {
    std::uint32_t count = 0;
    for (int k = 2; k >= 0; --k) {
        if (trade.route_x[k] != kRouteUnset) {
            SetRoutePoint(ctx, count, trade.route_x[k], trade.route_y[k]);
            ++count;
        }
    }
    SetRoutePoint(ctx, count, home.x, home.y);
    ctx.settler.job = job;
    if (ship) {
        ctx.settler.ship_walk = 0;
    }
}

// Two tiles from a harbour's or shipyard's work point, away from the water.
TilePosition TwoOffTheWater(const Building& b) {
    const std::uint32_t away = (std::uint32_t{b.dock_direction} + 3) % 6;
    return {NeighbourX(NeighbourX(b.work_x, away), away), NeighbourY(NeighbourY(b.work_y, away), away)};
}

// 0x4f6e6a: the trip ends here (no usable route or building).
JobResult EndTrip(SettlerContext& ctx) {
    ctx.settler.job = Job::New;
    ctx.settler.building = 0;
    ctx.settler.counter = 0;
    return JobResult::Next;
}

// Whether the trade building of the settler (owned by its player, of `type`,
// finished) has a route back that stays in this walk region (marketplace) or
// economy area (harbour) and ends here.
Trade* RouteBackFromHere(SettlerContext& ctx, BuildingType type, bool byArea) {
    Settler& s = ctx.settler;
    const Building& b = ctx.Workplace();
    if (b.owner != s.owner || b.art != type || b.buildup != 0) {
        return nullptr;
    }
    Trade& trade = TradeAt(ctx.world, b.trade);
    if (RouteLeavesRegion(ctx, trade, byArea)) {
        return nullptr;
    }
    if (trade.route_x[3] != s.x || trade.route_y[3] != s.y) {
        return nullptr;
    }
    return &trade;
}

// 0x4f5f79, job 308 (0x134): a donkey (probably; it unloads at
// the marketplace, job 310) loaded at a pile (the pile under it; pile +0xa
// is its building) sets off along the trade route, or gives the route up
// when a point is in another walk region. Some take a second unit.
JobResult DonkeyLoad(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    const std::uint32_t pileNumber = ctx.OwnTile().object_number;
    ctx.lastPile = pileNumber;
    Pile& pile = PileAt(world, pileNumber);
    Trade& trade = TradeAt(world, BuildingAt(world, pile.prev).trade);
    if (RouteLeavesRegion(ctx, trade, false) || trade.route_x[3] == kRouteUnset) {
        ClearRoute(trade);
        s.job = Job::New;
        s.counter = 0;
        --pile.leaving;
        return JobResult::Next;
    }
    FollowRoute(ctx, trade);
    s.job = Job::DonkeyWalkToMarket;
    s.counter = 0;
    s.slot = Value(s.good);
    --pile.amount;
    --pile.leaving;
    if (s.second_unit != 0) {  // a second unit
        --pile.amount;
        --pile.leaving;
    }
    if (pile.amount == 0 && pile.leaving == 0) {
        PileAt(world, pileNumber).good = kPileGoodNone;
    }
    return JobResult::Next;
}

// 0x4f6255, job 310 (0x136): a donkey (probably) unloads at the
// marketplace and walks the route back.
JobResult DonkeyUnload(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    world->DropGoodNear(s.slot, 1, s.x, s.y);
    world->SubtractPlayerCounter(s.owner, s.slot, 1);
    if (s.second_unit != 0) {
        world->DropGoodNear(s.slot, 1, s.x, s.y);
        world->SubtractPlayerCounter(s.owner, s.slot, 1);
        s.second_unit = 0;
    }
    s.job = Job::New;
    s.slot = 0;
    Trade* trade = RouteBackFromHere(ctx, B::Marketplace, false);
    if (trade == nullptr) {
        return EndTrip(ctx);
    }
    const Building& home = ctx.Workplace();
    ReturnAlongRoute(ctx, *trade, Job::DonkeyWalkHome, false, {home.door_x, home.door_y});
    s.counter = 0;
    return JobResult::Next;
}

// 0x4f6514, job 331 (0x14b): a trade ship at the harbour takes the
// fullest ring piles as cargo (as many as its race's ships carry, S3.EXE
// 0x659654) and sets off; without cargo the route is given up.
JobResult ShipLoadAtHarbour(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    Building& b = ctx.Workplace();
    if (b.art != B::Harbour || b.buildup != 0) {
        return JobResult::Next;
    }
    Trade& trade = TradeAt(world, b.trade);
    if (RouteLeavesRegion(ctx, trade, true) || trade.route_x[3] == kRouteUnset) {
        return JobResult::Next;
    }
    // The last ring pile looked at. It keeps its value from an earlier settler if no ring was scanned (only for a race above
    // 3).
    std::uint32_t lastPile = ctx.lastPile;
    std::uint32_t loads = 0;
    for (;; ++loads) {
        const std::int32_t race = Value(PlayerAt(world, s.owner).race);
        if (loads == static_cast<std::uint32_t>(g_tradeShipPlaces[race])) {
            break;
        }
        std::uint32_t best = 0;
        std::uint32_t bestAmount = 0;
        std::uint32_t pileNumber = b.pile_ring;
        for (int k = 0; k < 6; ++k) {
            const Pile& p = PileAt(world, pileNumber);
            if (p.amount != 0 && p.amount > bestAmount) {
                best = pileNumber;
                bestAmount = p.amount;
            }
            pileNumber = p.next;
        }
        lastPile = pileNumber;
        ctx.lastPile = pileNumber;
        if (best == 0) {
            break;
        }
        Pile& cargo = PileAt(world, best);
        AddShipCargo(s, loads, cargo.good, cargo.amount);
        cargo.amount = 0;
        if (cargo.leaving == 0) {
            cargo.good = kPileGoodNone;
        }
    }
    if (loads == 0) {
        ClearRoute(trade);
        s.job = Job::New;
        s.counter = 0;
        --PileAt(world, lastPile).leaving;  // the last ring pile looked at
        return JobResult::Next;
    }
    FollowRoute(ctx, trade);
    s.job = Job::ShipSailWithCargo;
    s.ship_walk = 0;
    s.counter = 0;
    Pile& last = PileAt(world, lastPile);
    if (last.amount == 0 && last.leaving == 0) {
        last.good = kPileGoodNone;
    }
    return JobResult::Next;
}

// 0x4f6a18, job 332 (0x14c, "Schiff laedt ab"): a trade ship
// unloads its up to four cargo goods at the harbour and sails the route back
// to two tiles off its home harbour's landing.
JobResult ShipUnload(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    DebugLog(texts::kShipUnloads);
    for (std::uint32_t place = 0; place < kShipCargoPlaces; ++place) {
        const ShipCargo cargo = ShipCargoAt(s, place);
        if (cargo.amount != 0) {
            world->DropGoodNear(cargo.good, cargo.amount, s.x, s.y);
            world->SubtractPlayerCounter(s.owner, cargo.good, cargo.amount);
        }
    }
    ClearShipCargo(s);
    Trade* trade = RouteBackFromHere(ctx, B::Harbour, true);
    if (trade == nullptr) {
        return EndTrip(ctx);
    }
    ReturnAlongRoute(ctx, *trade, Job::ShipSailHome, true, TwoOffTheWater(ctx.Workplace()));
    s.counter = 0;
    return JobResult::Next;
}

// ---------------------------------------------------------------- shipyard (worker type 19)

// 0x4f6e92, job 315 (0x13b): fetch boards or iron for the ship
// (+0x20 steps left), go to the work point.
JobResult ShipyardFetch(SettlerContext& ctx) {
    Settler& s = ctx.settler;
    const std::uint32_t number = s.building;
    Building& b = BuildingAt(ctx.world, number);
    const std::uint8_t steps = b.workshop.units_left;
    if (steps == 0 || steps > 250) {
        return WaitTen(ctx);
    }
    std::uint32_t animation;
    if (HasInput(ctx, 1) && b.workshop.wanted[0] != 0) {
        ReserveInput(ctx, 0);
        --b.workshop.wanted[0];
        --b.workshop.units_left;
        s.job = Job::ShipyardTakeBoard;
        animation = 0x115;
    } else if (HasInput(ctx, 2) && b.workshop.wanted[1] != 0) {
        ReserveInput(ctx, 1);
        --b.workshop.wanted[1];
        --b.workshop.units_left;
        s.job = Job::ShipyardTakeIron;
        animation = 0x117;
    } else {
        return WaitTen(ctx);
    }
    ctx.Animate(animation);
    SetOutFor(ctx, b.work_x, b.work_y);
    return JobResult::Next;
}

// 0x4f6ff4, job 316 (0x13c) / 0x4f7051..0x4f70a9, job 318 (0x13e):
// takes the board / the iron.
JobResult ShipyardTake(SettlerContext& ctx, int pileSlot, Good good, Job next, std::uint32_t animation) {
    Settler& s = ctx.settler;
    ctx.world->TakeGoodFromPile(ctx.Workplace().piles[pileSlot]);
    ctx.world->SubtractPlayerCounter(s.owner, Value(good), 1);
    s.slot = Value(good);
    s.job = next;
    ctx.Animate(animation);
    return JobResult::Next;
}

// 0x4f70ae, jobs 317 / 319: to the slipway, for ten work steps
// (+0x1a, counted down by job 323).
constexpr std::uint8_t kShipyardWorkSteps = 10;

JobResult ShipyardToSlipway(SettlerContext& ctx) {
    Settler& s = ctx.settler;
    ctx.world->MoveSettlerToDoor(ctx.number);
    s.counter = 0;
    s.job = Job::ShipyardWalkToSlipway;
    s.countdown = kShipyardWorkSteps;
    return JobResult::Again;
}

// The settler where the ship being built stands.
std::uint32_t ShipTileSettler(SettlerContext& ctx, const Building& b) {
    const TilePosition at = TwoOffTheWater(b);
    return TileAt(ctx.world, at.x, at.y).settler;
}

// 0x4f70d4, job 323 (0x143): works on the ship; the ship (job 325)
// counts the work in +0x1c. After the last step of the last unit the ship is
// launched (its records cleared, the player notified).
JobResult ShipyardBuild(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    {
        Settler& ship = SettlerAt(world, ShipTileSettler(ctx, ctx.Workplace()));
        if (ship.job == Job::ShipBeingBuilt) {
            ++ship.saved_animation;
        }
    }
    if (--s.countdown == 0) {
        if (ctx.Workplace().workshop.units_left == 0) {
            Settler& ship = SettlerAt(world, ShipTileSettler(ctx, ctx.Workplace()));
            ClearShipCargo(ship);
            ship.job = Job::New;
            ctx.Workplace().workshop.state = 0;
            ship.slot = 0;
            if (ship.art == SettlerType::TradeShip) {
                world->NotifyLocalPlayer(s.owner, 21, s.x, s.y);
            }
            if (ship.art == SettlerType::Ferry) {
                world->NotifyLocalPlayer(s.owner, 22, s.x, s.y);
            }
        }
        s.job = Job::ShipyardLeaveSlipway;
    }
    const std::uint32_t away = (static_cast<std::uint32_t>(ctx.Workplace().dock_direction) + 3) % 6;
    ctx.Animate(away + 0x11a);
    return JobResult::Next;
}

// ---------------------------------------------------------------- healer (type 21, hospital)

// Whether the settler is a wounded fighter (classes 1..39) of the player's team.
bool CanBeHealed(CGameData* world, std::uint32_t number, std::uint32_t player) {
    const Settler& s = SettlerAt(world, number);
    const std::int32_t typeClass = (&g_settlerTypeClass[0])[Value(s.art)];
    return OnSameTeam(world, s.owner, player) && typeClass >= 1 && typeClass <= 39 &&
           world->SettlerStartHealth(number) != s.health;
}

// 0x4f745b, job 333 (0x14d): heals a wounded soldier of its team
// at the door, or looks (ten offsets per turn, every other turn) for one
// around the work point and calls it in.
JobResult HealerWait(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    {
        const Building& b = ctx.Workplace();
        const std::uint32_t patient = TileAt(world, b.door_x, b.door_y).settler;
        if (patient != 0) {
            if (CanBeHealed(world, patient, s.owner)) {
                s.prev = static_cast<std::uint16_t>(patient);
                ctx.OwnTile().settler = static_cast<std::uint16_t>(ctx.number);
                s.job = Job::HealerHeal;
                ctx.Animate(0x121);
                return JobResult::Next;
            }
        }
    }
    if (s.countdown != 0) {
        --s.countdown;
        s.counter = 1;
        return JobResult::Next;
    }
    if (!WantsWork(ctx)) {
        s.counter = 1;
        return JobResult::Next;
    }
    bool found = false;
    std::uint32_t patient = 0;
    std::uint32_t k = 0;
    while (!found && k < 10) {
        const auto [x, y] = SearchPlace(ctx, k);
        const std::uint32_t edge = world->map_size - 1;
        if (x >= 1 && x < edge && y >= 1 && y < edge) {
            const std::uint32_t candidate = TileAt(world, x, y).settler;
            if (candidate != 0) {
                const Settler& p = SettlerAt(world, candidate);
                if (p.job == Job::UnitIdle && CanBeHealed(world, candidate, s.owner)) {
                    found = true;
                    patient = candidate;
                    continue;  // k stays
                }
            }
        }
        ++k;
    }
    AdvanceSearch(ctx, k, 2000);
    s.counter = 0;
    if (found) {
        const Building& b = ctx.Workplace();
        world->SetSettlerTarget(patient, b.door_x, b.door_y);
        SettlerAt(world, patient).job = Job::UnitWalk;
        s.countdown = 200;
    }
    s.counter = 1;
    return JobResult::Next;
}

// 0x4f776f, job 334 (0x14e): the patient (+0x12) gets its full
// health back.
JobResult HealerHeal(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    const std::uint32_t patient = s.prev;
    if (patient != 0) {
        Settler& p = SettlerAt(world, patient);
        if (OnSameTeam(world, p.owner, s.owner) && (&g_settlerTypeClass[0])[Value(p.art)] != 0 &&
            world->SettlerStartHealth(patient) != p.health) {
            p.health = static_cast<std::uint8_t>(world->SettlerStartHealth(patient));
        }
    }
    s.job = Job::HealerHealed;
    ctx.Animate(0x122);
    return JobResult::Next;
}

// ---------------------------------------------------------------- soldiers, thief

// 0x4f7842, job 337 (Shoot): race 3 bowmen shoot on while they
// have shots left (ammunition >= 4); then back to idle.
JobResult ShootReload(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    if (PlayerAt(world, s.owner).race == Race::Amazon && s.ammunition >= 4) {
        --s.ammunition;
        const std::int32_t race = Value(PlayerAt(world, s.owner).race);
        s.counter = static_cast<std::uint16_t>((&g_raceShotTime[0])[race] - 1);
        return JobResult::Next;
    }
    s.job = Job::UnitIdle;
    s.counter = 0;
    s.frame = 0;
    return JobResult::Again;
}

// 0x4f78b0, job 338 (ThiefChoosePile): looks (offsets 0..1000)
// for a pile of another team that other thieves have not claimed fully,
// claims it and walks there.
JobResult ThiefChoosePile(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    if (s.slot != 0) {  // already carries something
        s.job = Job::UnitWalk;
        s.walk_state = 4;
        s.counter = 0;
        return JobResult::Next;
    }
    std::uint32_t best = 0;
    for (std::uint32_t k = 0; k <= 1000 && best == 0; ++k) {
        const auto [x, y] = TileAround(world, s.x, s.y, k);
        if (!world->IsOnMap(x, y)) {
            continue;
        }
        const Tile& t = TileAt(world, x, y);
        const std::uint32_t pileNumber = t.object_number;
        if (pileNumber == 0 || (t.flags & kTileNoThief) != 0) {
            continue;
        }
        if (t.owner != kFreeOwner && OnSameTeam(world, t.owner, s.owner)) {
            continue;
        }
        if (PileAt(world, pileNumber).amount == 0) {
            continue;
        }
        best = pileNumber;
        const std::uint32_t claims = world->CountOtherPileClaims(ctx.number, pileNumber);
        if (static_cast<std::uint16_t>(claims) >= PileAt(world, pileNumber).amount) {
            best = 0;
        }
    }
    if (best == 0) {
        s.job = Job::UnitWalk;
        s.walk_state = 4;
        s.counter = 0;
        return JobResult::Next;
    }
    world->AddPileClaim(ctx.number, best);
    const Pile& pile = PileAt(world, best);
    if (s.x == pile.x && s.y == pile.y) {
        s.counter = 0;
        s.job = Job::ThiefSteal;
        return JobResult::Next;
    }
    s.target_x = pile.x;
    s.target_y = pile.y;
    s.job = Job::UnitWalk;
    s.walk_state = 3;
    s.counter = 0;
    return JobResult::Next;
}

// 0x4f7a84, job 403 (ThiefSteal): steals one unit of the pile it
// stands on and releases its claims on it; then walks home (walk state 4).
JobResult ThiefSteal(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    const std::uint32_t pileNumber = ctx.OwnTile().object_number;
    if (pileNumber == 0) {
        s.job = Job::UnitWalk;
        s.walk_state = 3;
        s.counter = 0;
        DebugLog(texts::kThiefNoPile, ctx.number, static_cast<std::uint32_t>(s.x), static_cast<std::uint32_t>(s.y));
    } else {
        ctx.lastPile = pileNumber;
        const std::uint8_t good = Value(PileAt(world, pileNumber).good);
        if (!world->StealGoodFromPile(pileNumber)) {
            DebugLog(texts::kThiefStealFail, ctx.number, static_cast<std::uint32_t>(s.x),
                     static_cast<std::uint32_t>(s.y));
        } else {
            s.slot = good;
            world->AddPlayerCounter(s.owner, good, 1);
            world->SubtractPlayerCounter(ctx.OwnTile().owner, good, 1);
            for (layout::PileClaim& claim : world->pile_claims) {
                if (claim.pile == pileNumber && claim.settler == ctx.number) {
                    claim.pile = 0;
                    claim.settler = 0;
                }
            }
        }
    }
    s.job = Job::UnitWalk;
    s.walk_state = 4;
    s.counter = 0;
    return JobResult::Next;
}

// 0x4f7bdf, job 404 (0x194): drops what it carries and is idle.
JobResult DropAndIdle(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    world->DropGoodNear(s.slot, 1, s.x, s.y);
    world->SubtractPlayerCounter(s.owner, s.slot, 1);
    s.slot = 0;
    s.counter = 0;
    s.job = Job::UnitIdle;
    s.direction = world->RandomBelow6();
    return JobResult::Next;
}

// ---------------------------------------------------------------- beekeeper (type 45, apiary)

// Job 355: looks (up to 50 offsets around the work point per turn) for a flower field to harvest (objects 250..253 with the
// tile two below in the building's area: state 2) or a free spot below flowers 0x44..0x52 for a hive (state 1, nothing of
// 247..253 within 61 offsets).
JobResult BeekeeperSearch(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    if (!WantsWork(ctx)) {
        s.counter = kWaitTicks;
        return JobResult::Next;
    }
    std::uint32_t state = 0;
    std::uint32_t k = 0;
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    while (state == 0) {
        const TilePosition place = SearchPlace(ctx, k);
        x = place.x;
        y = place.y;
        bool counted = true;
        if (world->IsOnMap(x, y) && world->IsOnMap(x, y + 1) && world->IsOnMap(x, y + 3)) {
            const Building& home = ctx.Workplace();
            const std::uint16_t homeArea = TileAt(world, home.door_x, home.door_y).area;
            const Tile& t = TileAt(world, x, y);
            if (PileAt(world, home.pile_ring).amount <= 7 && t.object >= kObjectHiveFirstHarvest &&
                t.object <= kObjectHiveFull && TileSteps(world, x, y, 2).area == homeArea) {
                state = 2;
                counted = false;
            } else if (TileSteps(world, x, y, 1).area == homeArea && t.object >= kObjectFirstTree &&
                       t.object <= kObjectLastCuttableTree && TileSteps(world, x, y, 1).object == 0 &&
                       (TileSteps(world, x, y, 1).flags & kTileBlocking) == 0 &&
                       (TileSteps(world, x, y, 3).flags & kTileBlocking) == 0 &&
                       world->IsFreeOfCatapultsNearby(x, y + 1)) {
                state = 1;
                ++y;
                for (std::uint32_t i = 0; i < 61; ++i) {
                    const auto [xx, yy] = TileAround(world, x, y, i);
                    if (!world->IsOnMap(xx, yy)) {
                        continue;
                    }
                    const std::uint8_t object = TileAt(world, xx, yy).object;
                    if (object >= kObjectHive && object <= kObjectHiveFull) {
                        state = 0;
                        --y;  // (quirk) the next offsets are looked at one row up
                    }
                }
                counted = state == 0;
            }
        }
        if (counted) {
            ++k;
        }
        if (k >= 50) {
            break;
        }
    }
    AdvanceSearch(ctx, k, 1500);
    if (state == 0) {
        return WaitTen(ctx);
    }
    s.counter = 1;
    s.next = 0;
    y += 2;
    if (!world->CanSettlerEnterTile(x, y, s.owner, Value(s.art))) {
        return JobResult::Next;
    }
    SetOutFor(ctx, x, y);
    if (state == 2) {
        s.job = Job::BeekeeperLeaveToHarvest;
        s.slot = 2;
        ctx.Animate(0x201);
    } else {
        s.job = Job::BeekeeperLeaveToPlaceHive;
        s.slot = 1;
        ctx.Animate(0x200);
    }
    return JobResult::Next;
}

// 0x4f8065 / 0x4f81c4, jobs 356 / 361: to the spot.
JobResult BeekeeperGo(SettlerContext& ctx, Job next) {
    ctx.world->MoveSettlerToDoor(ctx.number);
    ctx.settler.counter = 0;
    ctx.settler.job = next;
    return JobResult::Again;
}

// 0x4f8084, job 358 (0x166): sets up a hive two tiles above if
// the spot is free (BlockTile), else back to the door.
JobResult BeekeeperPlaceHive(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    const std::uint32_t x = s.x;
    const std::uint32_t y = s.y;
    const Building& b = ctx.Workplace();
    const Tile& hive = TileSteps(world, x, y, -2);
    const Tile& here = TileAt(world, x, y);
    if (hive.area == TileAt(world, b.door_x, b.door_y).area && hive.object == 0 && here.object_number == 0 &&
        (here.flags & kTileBlocking) == 0 && (hive.flags & kTileBlocking) == 0 &&
        world->IsFreeOfCatapultsNearby(x, y - 2)) {
        world->BlockTile(static_cast<std::uint32_t>(s.x), static_cast<std::uint32_t>(s.y) - 2);
        s.job = Job::BeekeeperHivePlaced;
        ctx.Animate(0x202);
        return JobResult::Next;
    }
    s.job = Job::BeekeeperWalkHome;
    s.counter = 0;  // 0x4f323b
    SetTargetToDoor(ctx);
    return JobResult::Next;
}

// 0x4f8181, job 359 (0x167): the hive (object 247) is set up.
JobResult BeekeeperHiveDone(SettlerContext& ctx) {
    Settler& s = ctx.settler;
    s.job = Job::BeekeeperWalkHome;
    s.slot = 0;
    s.counter = 0;
    TileSteps(ctx.world, s.x, s.y, -2).object = kObjectHive;
    SetTargetToDoor(ctx);  // 0x4f4331
    return JobResult::Next;
}

// 0x4f81e3, job 363 (0x16b): harvests the hive two tiles above
// (objects 250..253) or goes home.
JobResult BeekeeperHarvest(SettlerContext& ctx) {
    Settler& s = ctx.settler;
    const std::uint8_t object = TileSteps(ctx.world, s.x, s.y, -2).object;
    if (object >= kObjectHiveFirstHarvest && object <= kObjectHiveFull) {
        s.job = Job::BeekeeperHarvested;
        ctx.Animate(0x203);
        s.slot = Value(G::Honey);
        return JobResult::Next;
    }
    s.job = Job::BeekeeperWalkHomeLoaded;
    s.slot = 2;
    SetTargetToDoor(ctx);  // 0x4f4331
    return JobResult::Next;
}

// 0x4f8246, job 364 (0x16c): the hive is emptied by three steps.
JobResult BeekeeperHarvested(SettlerContext& ctx) {
    Settler& s = ctx.settler;
    TileSteps(ctx.world, s.x, s.y, -2).object -= 3;
    s.job = Job::BeekeeperWalkHomeLoaded;
    s.counter = 0;
    SetTargetToDoor(ctx);
    return JobResult::Again;
}

// Job 366: home; with honey (slot != 0) on to store it, else into the building.
JobResult BeekeeperHome(SettlerContext& ctx) {
    Settler& s = ctx.settler;
    if (s.slot == 0) {
        ctx.world->MoveSettlerIntoBuilding(ctx.number);
        s.job = Job::BeekeeperGoIn;
        ctx.Animate(0x1fd);
        return JobResult::Next;
    }
    s.job = Job::BeekeeperStore;
    ctx.Animate(0x204);
    return JobResult::Next;
}

// 0x4f82ea, job 367 (0x16f): one honey onto the output pile.
JobResult BeekeeperStore(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    world->PileIncAmountComing(ctx.Workplace().pile_ring);
    world->AddGoodsToPile(ctx.Workplace().pile_ring);
    world->AddStatistic(s.owner, Value(G::Honey), 1);
    world->AddPlayerCounter(s.owner, Value(G::Honey), 1);
    s.slot = 0;
    s.job = Job::BeekeeperGoInAgain;
    ctx.Animate(0x204);
    s.counter = 0;
    return JobResult::Next;
}

// ---------------------------------------------------------------- alchemist (type 47, laboratory)

// The piles beside the door: one row before (iron) and after (gold).
Pile& DoorPile(SettlerContext& ctx, std::int32_t side) {
    const Building& b = ctx.Workplace();
    return PileAt(ctx.world, TileRows(ctx.world, b.door_x, b.door_y, side).object_number);
}
std::uint32_t DoorPileNumber(SettlerContext& ctx, std::int32_t side) {
    const Building& b = ctx.Workplace();
    return TileRows(ctx.world, b.door_x, b.door_y, side).object_number;
}

// 0x4f83a7, job 341 (0x155): starts when both inputs are there
// and a door pile has room.
JobResult AlchemistStart(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    if (!WantsWork(ctx)) {
        s.counter = kWaitTicks;
        return JobResult::Next;
    }
    if (!HasInput(ctx, 1) || !HasInput(ctx, 2)) {
        return WaitTen(ctx);
    }
    const Building& b = ctx.Workplace();
    if (DoorPile(ctx, -1).amount > 5 && DoorPile(ctx, 1).amount > 5) {
        s.counter = kWaitTicks;
        return JobResult::Next;
    }
    world->PileIncAmountLeaving(b.piles[0]);
    ReserveInput(ctx, 1);
    ctx.OwnTile().settler = static_cast<std::uint16_t>(ctx.number);
    s.job = Job::AlchemistTakeInput1;
    ctx.Animate(0x1f2);
    return JobResult::Next;
}

// 0x4f85b5, job 346 (0x15a): rolls how much iron and gold
// come out, each 0..3 (20% 0, 50% 1, 20% 2, 10% 3), capped by the
// room in the door piles (8 units).
std::uint32_t RollYield(std::uint32_t roll) {
    if (roll <= 0x3333) {  // noqa-style: 16-bit random thresholds
        return 0;
    }
    if (roll <= 0xb333) {  // noqa-style: 16-bit random thresholds
        return 1;
    }
    return roll > 0xe665 ? 3 : 2;  // noqa-style: 16-bit random thresholds
}

JobResult AlchemistRoll(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    const std::uint32_t roll1 = world->Random() & 0xffff;
    const std::uint32_t roll2 = world->Random() & 0xffff;
    std::uint32_t iron = RollYield(roll1);
    const std::uint8_t ironRoom = DoorPile(ctx, -1).amount;
    if (static_cast<std::int32_t>(ironRoom + (iron & 0xffff)) > 8) {
        iron = 8u - ironRoom;
    }
    std::uint32_t gold = RollYield(roll2);
    const std::uint8_t goldRoom = DoorPile(ctx, 1).amount;
    if (static_cast<std::int32_t>(goldRoom + (gold & 0xffff)) > 8) {
        gold = 8u - goldRoom;
    }
    s.iron_yield = static_cast<std::uint8_t>(iron);
    s.gold_yield = static_cast<std::uint8_t>(gold);
    const bool someIron = static_cast<std::uint16_t>(iron) != 0;
    const bool someGold = static_cast<std::uint16_t>(gold) != 0;
    if (someIron) {
        if (someGold) {
            ctx.Animate(0x1f9);
            s.job = Job::AlchemistStoreBoth;
        } else {
            ctx.Animate(0x1f8);
            s.job = Job::AlchemistStoreIron;
        }
    } else if (someGold) {
        ctx.Animate(0x1f7);
        s.job = Job::AlchemistStoreGold;
    } else {
        ctx.Animate(0x1fa);
        s.job = Job::AlchemistStoreNothing;
    }
    return JobResult::Next;
}

// 0x4f876b, jobs 347..350: puts the gold and the iron
// onto the door piles, counts them, and starts again if it can.
JobResult AlchemistStore(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    for (std::uint32_t unit = 0; unit < s.gold_yield; ++unit) {
        world->PileIncAmountComing(DoorPileNumber(ctx, 1));
        world->AddGoodsToPile(DoorPileNumber(ctx, 1));
    }
    world->AddPlayerCounter(s.owner, Value(G::Gold), s.gold_yield);
    world->AddStatistic(s.owner, Value(G::Gold), s.gold_yield);
    g_playerInfo[s.owner].stats.points += 2 * static_cast<std::int32_t>(s.gold_yield);
    for (std::uint32_t unit = 0; unit < s.iron_yield; ++unit) {
        world->PileIncAmountComing(DoorPileNumber(ctx, -1));
        world->AddGoodsToPile(DoorPileNumber(ctx, -1));
    }
    world->AddPlayerCounter(s.owner, Value(G::Iron), s.iron_yield);
    world->AddStatistic(s.owner, Value(G::Iron), s.iron_yield);
    s.iron_yield = 0;
    s.gold_yield = 0;
    if (HasInput(ctx, 1) && HasInput(ctx, 2) && WantsWork(ctx) &&
        (DoorPile(ctx, -1).amount <= 5 || DoorPile(ctx, 1).amount <= 5)) {
        const Building& b = ctx.Workplace();
        world->PileIncAmountLeaving(b.piles[0]);
        ReserveInput(ctx, 1);
        return NextStep(ctx, Job::AlchemistTakeInput1Again, 0x1fb);
    }
    return NextStep(ctx, Job::AlchemistEndRound, 0x1fc);
}

// ---------------------------------------------------------------- mead maker (type 46, meadery)

// 0x4f8b5d, job 382 (0x17e): starts when both inputs are there
// and the output pile has room.
JobResult MeadStart(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    if (!WantsWork(ctx) || !HasInput(ctx, 1) || !HasInput(ctx, 2)) {
        return WaitTen(ctx);
    }
    const Building& b = ctx.Workplace();
    if (PileAt(world, b.pile_ring).amount > 7) {
        return WaitTen(ctx);
    }
    world->PileIncAmountLeaving(b.piles[0]);
    ReserveInput(ctx, 1);
    ctx.OwnTile().settler = static_cast<std::uint16_t>(ctx.number);
    s.job = Job::MeadMakerWork1;
    ctx.Animate(0x208);
    return JobResult::Next;
}

// 0x4f8da0, job 387 (0x183): one mead onto the output pile, and
// again if it can.
JobResult MeadStore(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    world->PileIncAmountComing(ctx.Workplace().pile_ring);
    world->AddGoodsToPile(ctx.Workplace().pile_ring);
    world->AddPlayerCounter(s.owner, Value(G::Mead), 1);
    world->AddStatistic(s.owner, Value(G::Mead), 1);
    if (HasInput(ctx, 1) && HasInput(ctx, 2)) {
        const Building& b = ctx.Workplace();
        if ((b.request_flags & kRequestWork) != 0 && PileAt(world, b.pile_ring).amount <= 7) {
            world->PileIncAmountLeaving(b.piles[0]);
            ReserveInput(ctx, 1);
            return NextStep(ctx, Job::MeadMakerAgain, 0x20e);
        }
    }
    return NextStep(ctx, Job::MeadMakerEndRound, 0x20d);
}

// ---------------------------------------------------------------- gong order (war machine workshops)

// 0x4f9122, job 402 (GongProduction, "Gongproduktion"): after the
// last step of an ordered gong the gong appears as a
// seven-tile unit at the extra tiles' centre.
JobResult GongProduction(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    Settler& s = ctx.settler;
    const std::uint32_t number = s.building;
    Building& b = BuildingAt(world, number);
    if (b.workshop.units_left == 0 && b.workshop.state == kGongOrdered) {
        world->ReleaseBuildingExtraTiles(number);
        const std::uint32_t x = b.x + static_cast<std::uint32_t>(g_extraTilesCentre[3][0]);
        const std::uint32_t y = b.y + static_cast<std::uint32_t>(g_extraTilesCentre[3][1]);
        world->CreateSevenTileUnit(Value(SettlerType::Catapult), s.owner, x, y);
        DebugLog(texts::kGongProduction, static_cast<std::uint32_t>(s.owner));
        b.workshop.state = 0;
        world->NotifyLocalPlayer(s.owner, 41, x, y);
    }
    s.job = Job::GongFetch;
    s.counter = 0;
    return JobResult::Next;
}

}  // namespace

JobResult RunSpecialJobs(SettlerContext& ctx) {
    Settler& s = ctx.settler;
    switch (static_cast<Job>(ctx.job)) {
    case Job::SwordsmanInTower:
    case Job::PikemanInTower:
    case Job::ShipBeingBuilt:
    case Job::OnBoard: return WaitTen(ctx);                                // 0x4f8b7c
    case Job::SevenTileUnitPart: s.counter = 100; return JobResult::Next;  // 0x4f5f6b
    case Job::DonkeyLoad: return DonkeyLoad(ctx);
    case Job::DonkeyUnload: return DonkeyUnload(ctx);
    case Job::ShipLoad: return ShipLoadAtHarbour(ctx);
    case Job::ShipUnload: return ShipUnload(ctx);
    // Shipyard.
    case Job::ShipyardGoIn: return StartAtWorkplace(ctx, Job::ShipyardFetch);  // 0x4f6e84
    case Job::ShipyardFetch: return ShipyardFetch(ctx);
    case Job::ShipyardTakeBoard: return ShipyardTake(ctx, 0, G::Board, Job::ShipyardLeaveWithBoard, 0x116);
    case Job::ShipyardTakeIron: return ShipyardTake(ctx, 1, G::Iron, Job::ShipyardLeaveWithIron, 0x118);
    case Job::ShipyardLeaveWithBoard:
    case Job::ShipyardLeaveWithIron: return ShipyardToSlipway(ctx);
    case Job::ShipyardBuild: return ShipyardBuild(ctx);
    case Job::ShipyardLeaveSlipway:  // 0x4f735e
        s.slot = 0;
        s.job = Job::ShipyardWalkHome;
        SetTargetToDoor(ctx);
        s.counter = 0;
        return JobResult::Again;
    case Job::ShipyardBackIn:  // 0x4f73b2
        s.job = Job::ShipyardFetch;
        ctx.OwnTile().settler = 0;
        s.counter = 0;
        return JobResult::Again;
    // Healer.
    case Job::HealerGoIn:  // 0x4f73ec
        s.countdown = 0;
        s.next = 0;
        return StartAtWorkplace(ctx, Job::HealerWait);
    case Job::HealerWait: return HealerWait(ctx);
    case Job::HealerHeal: return HealerHeal(ctx);
    case Job::HealerHealed:  // 0x4f780f
        return LeaveTile(ctx, Job::HealerWait);
    case Job::Shoot: return ShootReload(ctx);
    case Job::ThiefChoosePile: return ThiefChoosePile(ctx);
    case Job::ThiefSteal: return ThiefSteal(ctx);
    case Job::ThiefReturned: return DropAndIdle(ctx);
    // Beekeeper.
    case Job::BeekeeperGoIn:  // 0x4f7c4b + 0x4ece3b
        s.next = 0;
        return StartAtWorkplace(ctx, Job::BeekeeperSearch);
    case Job::BeekeeperSearch: return BeekeeperSearch(ctx);
    case Job::BeekeeperLeaveToPlaceHive: return BeekeeperGo(ctx, Job::BeekeeperWalkToHiveSpot);
    case Job::BeekeeperPlaceHive: return BeekeeperPlaceHive(ctx);
    case Job::BeekeeperHivePlaced: return BeekeeperHiveDone(ctx);
    case Job::BeekeeperLeaveToHarvest: return BeekeeperGo(ctx, Job::BeekeeperWalkToHive);
    case Job::BeekeeperHarvest: return BeekeeperHarvest(ctx);
    case Job::BeekeeperHarvested: return BeekeeperHarvested(ctx);
    case Job::BeekeeperHome: return BeekeeperHome(ctx);
    case Job::BeekeeperStore: return BeekeeperStore(ctx);
    case Job::BeekeeperEndRound:
        return LeaveTile(ctx, Job::BeekeeperSearch);  // 0x4f838b
    // Alchemist.
    case Job::AlchemistGoIn: return StartAtWorkplace(ctx, Job::AlchemistStart);  // 0x4f8399
    case Job::AlchemistStart: return AlchemistStart(ctx);
    case Job::AlchemistTakeInput1:
    case Job::AlchemistTakeInput1Again:  // 0x4f8a95
        TakeInput(ctx, 0);
        return NextStep(ctx, Job::AlchemistWork1, 0x1f3);
    case Job::AlchemistWork1: return NextStep(ctx, Job::AlchemistTakeInput2, 0x1f4);
    case Job::AlchemistTakeInput2:  // 0x4f8513
        TakeInput(ctx, 1);
        return NextStep(ctx, Job::AlchemistWork2, 0x1f5);
    case Job::AlchemistWork2: return NextStep(ctx, Job::AlchemistRoll, 0x1f6);
    case Job::AlchemistRoll: return AlchemistRoll(ctx);
    case Job::AlchemistStoreGold:
    case Job::AlchemistStoreIron:
    case Job::AlchemistStoreBoth:
    case Job::AlchemistStoreNothing: return AlchemistStore(ctx);
    case Job::AlchemistEndRound:
        return LeaveTile(ctx, Job::AlchemistStart);  // 0x4f8b1c
    // Mead maker.
    case Job::MeadMakerGoIn: return StartAtWorkplace(ctx, Job::MeadMakerStart);  // 0x4f8b4f
    case Job::MeadMakerStart: return MeadStart(ctx);
    case Job::MeadMakerWork1: return NextStep(ctx, Job::MeadMakerTakeInput1, 0x209);
    case Job::MeadMakerTakeInput1:  // 0x4f8c77
        TakeInput(ctx, 0);
        return NextStep(ctx, Job::MeadMakerTakeInput2, 0x20a);
    case Job::MeadMakerTakeInput2:  // 0x4f8cfe
        TakeInput(ctx, 1);
        return NextStep(ctx, Job::MeadMakerWork2, 0x20b);
    case Job::MeadMakerWork2: return NextStep(ctx, Job::MeadMakerStore, 0x20c);
    case Job::MeadMakerStore: return MeadStore(ctx);
    case Job::MeadMakerEndRound: return LeaveTile(ctx, Job::MeadMakerStart);  // 0x4f8efa
    case Job::MeadMakerAgain:
        s.job = Job::MeadMakerTakeInput1;
        return JobResult::Next;  // 0x4f8f2d
    // Gong order.
    case Job::GongGoIn: return StartAtWorkplace(ctx, Job::GongFetch);  // 0x4f8f3b
    case Job::GongFetch: return PutOrderedInput(ctx, G::Gold, Job::GongProduction);
    case Job::GongProduction: return GongProduction(ctx);
    default: return JobResult::Next;  // not a job of this family (kJobFamily)
    }
}

}  // namespace s3re::game::settler_jobs
