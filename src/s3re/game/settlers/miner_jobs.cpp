// The miners' jobs, and how steep a tile is. The mines are coal (building type 7), gold 8, iron 9, sulfur 29, gem 37 and the
// Amazon sulfur mine 56, which behaves like the sulfur mine. Each has its own four miner jobs (MinerEat*, MinerDig*,
// MinerFoundNothing*, MinerFound*; re/enums.md).

#include "game/enums/buildings.h"
#include "game/enums/job_ids.h"
#include "game/enums/races.h"
#include "game/enums/resources.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <vector>

namespace s3re::game {

// 0x4faa70: How steep the land is at a tile: the largest height difference between opposite neighbours, 0 at the map's
// edge; e.g. to decide whether a tile can be worked or built on (callers accept up to 7).
std::uint32_t CGameData::TileSlope(std::uint32_t x, std::uint32_t y) {
    // Unsigned: map size 0 makes the limit 0xffffffff.
    const std::uint32_t limit = map_size - 1;
    if (x < 1 || x >= limit || y < 1 || y >= limit) {
        return 0;
    }
    const std::uint32_t at = TileOffset(x, y);
    auto height = [&](std::uint32_t step) -> std::int32_t { return TileAtOffset(this, at + step).height; };
    // The height difference across the tile along one axis (step: the byte
    // offset of the neighbour on one side; the other side is -step).
    auto across = [&](std::uint32_t step) -> std::int32_t {
        const std::int32_t difference = height(step) - height(0u - step);
        return difference < 0 ? -difference : difference;
    };
    const std::int32_t alongX = across(kTileRowBytes);
    const std::int32_t alongY = across(kTileBytes);
    const std::int32_t diagonal = across(kTileRowBytes + kTileBytes);
    std::int32_t slope = alongX;
    if (slope < alongY) {
        slope = alongY;
    }
    if (slope < diagonal) {
        slope = diagonal;
    }
    return static_cast<std::uint32_t>(slope);
}

namespace {

// Per-player tallies in S3.EXE's data (0x44 bytes per player from
// 0x7acfd4; more fields follow, used elsewhere): probably the statistics
// shown after a game (re/globals.csv g_playerTallies).
PlayerStatistics& Tally(std::uint32_t player) { return g_playerInfo[player].stats; }

std::int32_t CampaignMission() { return g_campaignMission; }

// The building's pile word for an input slot 1..3 (any other value: the third).
std::uint16_t SlotPile(const layout::Building& b, std::uint32_t slot) {
    return slot == 1 ? b.piles[0] : slot == 2 ? b.piles[1] : b.piles[2];
}

using B = BuildingType;
using Job = SettlerJob;

bool IsSulfurMine(BuildingType type) { return type == B::SulfurMine || type == B::AmazonSulfurMine; }

// MinerJobFood: what a miner eats and how much it fills him.
constexpr std::uint8_t kFirstChoiceFood = 10;   // the mine's preferred food (first slot tried)
constexpr std::uint8_t kOtherFood = 2;          // any other food
constexpr std::uint8_t kComputerExtraFood = 4;  // computer players' miners
constexpr std::int32_t kComputerPlayer = 2;     // Player::active
// He goes digging only while the output pile holds at most 7 units.
constexpr std::uint8_t kMaxOutputBeforeDigging = 7;
constexpr std::uint8_t kRequestFlagWork = 0x01;  // Building::request_flags bit 0
constexpr std::uint16_t kDigCounter = 100;
constexpr std::uint16_t kWaitCounter = 10;

// MinerJobDig.
constexpr std::uint32_t kDigOffsets = 0x3f;                  // Random() & 63: offset table entries 0..63
constexpr std::uint32_t kDigChanceMask = 3;                  // found if (Random() & 3) < amount
constexpr std::uint32_t kCampaignComputerFailAbove = 22000;  // 0x55f0
constexpr std::uint8_t kMaxDigsCounted = 32;
constexpr std::uint8_t kDigsBeforeExhaustedNotice = 16;
constexpr std::uint16_t kHistoryTopBit = 0x8000;
constexpr std::uint32_t kNoticeMineExhausted = 17;  // NotifyLocalPlayer type 0x11
constexpr std::int32_t kGemPointsForEgyptians = 4;

// MinerJobEnter.
constexpr std::uint8_t kFoodOnEntering = 10;

}  // namespace

// 0x4f9b80: A miner going down into his mine eats if he is hungry: one food from the mine's input piles (the preferred
// food first) fills his food level (+0x17); with food left he starts the dig cycle for the mine type, otherwise he
// waits.
void CGameData::MinerJobFood(std::uint32_t settler) {
    layout::Settler& miner = settlers[settler];
    // The input slots in the order the miner tries them, and the dig job.
    std::uint8_t slots[3] = {0, 0, 0};
    Job digJob = Job::New;
    switch (buildings[miner.building].art) {
    case B::CoalMine:
        slots[0] = 3;
        slots[1] = 2;
        slots[2] = 1;
        digJob = Job::MinerDigCoalMine;
        break;
    case B::GoldMine:
        slots[0] = 1;
        slots[1] = 3;
        slots[2] = 2;
        digJob = Job::MinerDigGoldMine;
        break;
    case B::IronMine:
        slots[0] = 2;
        slots[1] = 1;
        slots[2] = 3;
        digJob = Job::MinerDigIronMine;
        break;
    case B::GemMine:
        slots[0] = 1;
        slots[1] = 3;
        slots[2] = 2;
        digJob = Job::MinerDigGemMine;
        break;
    case B::SulfurMine:
    case B::AmazonSulfurMine:
        slots[0] = 1;
        slots[1] = 2;
        slots[2] = 2;
        digJob = Job::MinerDigSulfurMine;
        break;
    default: break;
    }
    const std::uint32_t building = miner.building;
    if (miner.food == 0) {
        for (std::uint32_t k = 0; k < 3; ++k) {
            if (k == 2 && IsSulfurMine(buildings[miner.building].art)) {
                break;  // these mines have only two kinds of food
            }
            auto current = [&] { return k == 0 ? building : std::uint32_t{miner.building}; };
            if ((BuildingPileHasGoods(current(), slots[k]) & 0xff) == 0) {
                continue;
            }
            ++Tally(miner.owner).meals;
            const std::uint32_t pile = SlotPile(buildings[current()], slots[k]);
            PileIncAmountLeaving(pile);
            TakeGoodFromPile(SlotPile(buildings[current()], slots[k]));
            const std::uint32_t taken = SlotPile(buildings[current()], slots[k]);
            this->SubtractPlayerCounter(miner.owner, Value(piles[taken].good), 1);
            miner.food = static_cast<std::uint8_t>(miner.food + (k == 0 ? kFirstChoiceFood : kOtherFood));
            if (players[miner.owner].active == kComputerPlayer) {
                miner.food = static_cast<std::uint8_t>(miner.food + kComputerExtraFood);
            }
            break;
        }
    }
    const layout::Building& mine = buildings[miner.building];
    if ((mine.request_flags & kRequestFlagWork) != 0 && miner.food != 0 &&
        piles[mine.pile_ring].amount <= kMaxOutputBeforeDigging) {
        miner.food = static_cast<std::uint8_t>(miner.food - 1);
        miner.job = digJob;
        miner.counter = kDigCounter;
        return;
    }
    miner.counter = kWaitCounter;
}

// 0x4fa220: One dig of a miner: a random tile near the mine is tried; if it holds the mine's resource, a unit may be
// found (and taken from the tile). The last 32 results are kept in the building; when the mine has been failing for
// long, the local player is told that it is exhausted.
void CGameData::MinerJobDig(std::uint32_t settler) {
    layout::Settler& miner = settlers[settler];
    // Resource kind (tile +0x11 high nibble), jobs and animation kinds after a failed / successful dig. Only mines call this.
    std::uint32_t kind = 0, failJob = 0, failAnimation = 0, foundJob = 0, foundAnimation = 0;
    switch (buildings[miner.building].art) {
    case B::CoalMine:
        kind = kResourceCoal;
        failJob = Value(Job::MinerFoundNothingCoalMine), failAnimation = 94;
        foundJob = Value(Job::MinerFoundCoalMine), foundAnimation = 95;
        break;
    case B::IronMine:
        kind = kResourceIron;
        failJob = Value(Job::MinerFoundNothingIronMine), failAnimation = 100;
        foundJob = Value(Job::MinerFoundIronMine), foundAnimation = 101;
        break;
    case B::GoldMine:
        kind = kResourceGold;
        failJob = Value(Job::MinerFoundNothingGoldMine), failAnimation = 97;
        foundJob = Value(Job::MinerFoundGoldMine), foundAnimation = 98;
        break;
    case B::GemMine:
        kind = kResourceGems;
        failJob = Value(Job::MinerFoundNothingGemMine), failAnimation = 216;
        foundJob = Value(Job::MinerFoundGemMine), foundAnimation = 217;
        break;
    case B::SulfurMine:
    case B::AmazonSulfurMine:
        kind = kResourceSulfur;
        failJob = Value(Job::MinerFoundNothingSulfurMine), failAnimation = 219;
        foundJob = Value(Job::MinerFoundSulfurMine), foundAnimation = 220;
        break;
    default: break;
    }
    // 1. Try one tile around the mine (0x4fa2c1..).
    bool found = false;
    const layout::MapOffset& offset = offsets[this->Random() & kDigOffsets];
    const layout::Building& mine = buildings[miner.building];
    const std::uint32_t tx = mine.x + static_cast<std::uint32_t>(offset.dx);
    const std::uint32_t ty = mine.y + static_cast<std::uint32_t>(offset.dy);
    if (this->IsOnMap(tx, ty) != 0) {
        std::uint8_t& resources = TileAtOffset(this, TileOffset(tx, ty)).resources;
        if (static_cast<std::uint32_t>(resources & kResourceKindMask) == kind) {
            const std::uint8_t before = resources;
            if (static_cast<std::uint16_t>(this->Random() & kDigChanceMask) <
                static_cast<std::uint16_t>(before & kResourceAmountMask)) {
                found = true;
                resources = static_cast<std::uint8_t>(before - 1);
                if ((resources & kResourceAmountMask) == 0) {
                    resources = 0;
                }
                if (CampaignMission() != 0 && (g_config->GetByte189() & 0xff) != 0 &&
                    players[miner.owner].active == kComputerPlayer && this->Random() > kCampaignComputerFailAbove) {
                    found = false;  // in campaigns computer players sometimes find nothing
                }
            }
        }
    }
    // 2. Count the dig and shift the history.
    layout::Building& building = buildings[miner.building];
    if (building.production.digs != kMaxDigsCounted) {
        ++building.production.digs;  // digs so far, up to 32
    }
    // work_y:work_x is a 32-bit history of the last digs (1 = found).
    building.work_y = static_cast<std::uint16_t>(building.work_y << 1);
    if ((building.work_x & kHistoryTopBit) != 0) {
        ++building.work_y;
    }
    building.work_x = static_cast<std::uint16_t>(building.work_x << 1);
    // 3. Back on the tile with the job and animation for the result.
    if (!found) {
        TileAtOffset(this, TileOffset(miner.x, miner.y)).settler = static_cast<std::uint16_t>(settler);
        miner.job = static_cast<SettlerJob>(static_cast<std::uint16_t>(failJob));
        SetSettlerAnimation(settler, failAnimation);
        const layout::Building& after = buildings[miner.building];
        if (after.production.digs >= kDigsBeforeExhaustedNotice && after.work_x == 0) {
            NotifyLocalPlayer(miner.owner, kNoticeMineExhausted, miner.x, miner.y);
        }
        return;
    }
    ++buildings[miner.building].work_x;
    ++Tally(miner.owner).ore_found;
    if (kind == kResourceGems && players[miner.owner].race == Race::Egyptian) {
        Tally(miner.owner).points += kGemPointsForEgyptians;
    }
    TileAtOffset(this, TileOffset(miner.x, miner.y)).settler = static_cast<std::uint16_t>(settler);
    miner.job = static_cast<SettlerJob>(static_cast<std::uint16_t>(foundJob));
    SetSettlerAnimation(settler, foundAnimation);
}

S3RE_METHOD(0x004f9b80, CGameData::MinerJobFood);
S3RE_METHOD(0x004fa220, CGameData::MinerJobDig);

// 0x4f9a00: A miner enters his mine and starts the work cycle that fits the mine type (coal, iron, gold, stone,
// sulphur...); he disappears from the map while inside.
void CGameData::MinerJobEnter(std::uint32_t settler) {
    layout::Settler& miner = settlers[settler];
    switch (buildings[miner.building].art) {
    case B::CoalMine: miner.job = Job::MinerEatCoalMine; break;
    case B::GoldMine: miner.job = Job::MinerEatGoldMine; break;
    case B::IronMine: miner.job = Job::MinerEatIronMine; break;
    case B::GemMine: miner.job = Job::MinerEatGemMine; break;
    case B::SulfurMine:
    case B::AmazonSulfurMine: miner.job = Job::MinerEatSulfurMine; break;
    default: break;
    }
    layout::Building& mine = buildings[miner.building];
    mine.production.worker_inside = static_cast<std::uint8_t>(mine.production.worker_inside + 1);
    mine.production.digs = 0;
    mine.work_x = 0;
    mine.work_y = 0;
    TileAtOffset(this, TileOffset(miner.x, miner.y)).settler = 0;
    miner.counter = 0;
    miner.food = kFoodOnEntering;
}

S3RE_METHOD(0x004f9a00, CGameData::MinerJobEnter);
S3RE_METHOD(0x004faa70, CGameData::TileSlope);

}  // namespace s3re::game
