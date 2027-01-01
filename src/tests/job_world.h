#pragma once

// A small country for the settlers' jobs: open grass of player 1, with a workplace whose worker is settler 1.

#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/job_ids.h"
#include "game/enums/piles.h"
#include "game/enums/races.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/layout.h"
#include "game/tables.h"
#include "game/world.h"
#include "tests/empty_world.h"
#include "tests/game_tables.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Graphics in which every animation has the same number of frames.
class AnimationLengths {
public:
    explicit AnimationLengths(std::uint16_t frames) {
        table_.sequences[0] = 0;  // the sequence's header is at the start of the file, its first word the length
        file_[0] = frames;
        graphics_.sequenceTables[0] = &table_;
        graphics_.views[0] = reinterpret_cast<std::uint8_t*>(file_);
        before_ = g_gfxData.get();
        g_gfxData = &graphics_;
    }
    AnimationLengths(const AnimationLengths&) = delete;
    AnimationLengths& operator=(const AnimationLengths&) = delete;
    ~AnimationLengths() noexcept {
        g_gfxData = before_;
        graphics_.views[0] = nullptr;  // (nothing to unmap)
    }

private:
    gfx::CGraphicsData graphics_;
    gfx::CGraphicsData* before_ = nullptr;
    gfx::SequenceTable table_{};
    std::uint16_t file_[2] = {};
};

class JobWorld : public testing::Test {
protected:
    static constexpr std::uint32_t kSize = 64;
    static constexpr std::uint8_t kPlayer = 1;
    static constexpr std::uint8_t kEnemy = 2;
    static constexpr std::uint16_t kArea = 1;
    static constexpr std::uint8_t kGrass = 0x10;
    static constexpr std::uint8_t kWater = 0;
    static constexpr std::uint32_t kWorker = 1;
    static constexpr std::uint32_t kHouse = 1;

    JobWorld() {
        world->map_size = kSize;
        world->local_player = 7;  // somebody else: no notifications
        world->BuildOffsetTable();
        for (std::uint32_t x = 0; x < kSize; ++x) {
            for (std::uint32_t y = 0; y < kSize; ++y) {
                layout::Tile& tile = world->tiles[x][y];
                tile.owner = kPlayer;
                tile.area = kArea;
                tile.walk_region = 1;
                tile.wide_region = 1;
                tile.terrain = kGrass;
            }
        }
        world->walk_region_used[1] = 1;
        world->areas[kArea].player = kPlayer;
        world->players[kPlayer].team = 1;
        world->players[kEnemy].team = 2;
        for (layout::Settler& settler : world->settlers) {
            settler.owner = 0xff;
        }
        // Three types of soldiers and the thief, the trade ship and the ferry; civilians are class 0 (re/enums.md).
        SetTable(g_settlerTypeClass, Value(SettlerType::Swordsman1), {1});
        SetTable(g_settlerTypeClass, Value(SettlerType::Bowman1), {2});
        SetTable(g_settlerTypeClass, Value(SettlerType::Thief), {10});
        SetTable(g_settlerTypeClass, Value(SettlerType::Donkey), {30});
        SetTable(g_settlerTypeClass, Value(SettlerType::Catapult), {40});
        SetTable(g_settlerTypeClass, Value(SettlerType::TradeShip), {50, 51});
        SetTable(g_settlerTypeStartHealth, Value(SettlerType::Swordsman1), {100});
        SetTable(g_settlerTypeStartHealth, Value(SettlerType::Bowman1), {100});
        SetWalkingTables();
    }

    // What the path finder reads of S3.EXE: the grid's six directions, per sextant the two directions a way is made of (the
    // components of (dx, dy) along each, and the directions themselves), and the costs of grass and of a turn.
    void SetWalkingTables() const {
        SetTable(g_directionDx, 0, {1, 1, 0, -1, -1, 0});
        SetTable(g_directionDy, 0, {0, 1, 1, 0, -1, -1});
        SetTable(g_pathSplitTable, 0, {0, 1, 1, -1, -1, 1, 1, 0, -1, 0, 0, 1, 0, -1, -1, 1, 1, -1, -1, 0, 1, 0, 0, -1});
        SetTable(g_pathAxisTable, 0, {1, 1, 1, 0, 0, 1, 1, 1, -1, 0, 0, 1, -1, -1, -1, 0, 0, -1, -1, -1, 1, 0, 0, -1});
        for (const std::size_t terrain : {kGrass, kWater}) {
            SetTable(g_terrainCost, terrain, {9});
            SetTable(g_terrainSpeed, terrain, {9});
        }
        for (std::size_t type = 0; type < kSettlerTypeCount; ++type) {
            SetTable(g_settlerTypeTurnCost, type, {1});
        }
        SetTable(g_settlerTypeTurnCost, Value(SettlerType::TradeShip), {2, 2});
        world->InitReciprocals();
    }

    layout::Settler& PutSettler(std::uint32_t number, SettlerType type, std::uint8_t owner, std::uint32_t x,
                                std::uint32_t y, SettlerJob job) {
        layout::Settler& settler = world->settlers[number];
        settler = {};
        settler.owner = owner;
        settler.art = type;
        settler.race = world->players[owner].race;
        settler.x = static_cast<std::uint16_t>(x);
        settler.y = static_cast<std::uint16_t>(y);
        settler.job = job;
        world->tiles[x][y].settler = static_cast<std::uint16_t>(number);
        world->SetSettlerTarget(number, x, y);  // no way planned
        if (world->settler_high_water < number) {
            world->settler_high_water = number;
        }
        return settler;
    }

    // Building 1 at (20, 20) with its door two tiles on, and its worker inside.
    layout::Building& PutWorkplace(BuildingType type, SettlerType worker, SettlerJob firstJob) {
        layout::Building& building = world->buildings[kHouse];
        building.owner = kPlayer;
        building.art = type;
        building.x = 20;
        building.y = 20;
        building.door_x = 22;
        building.door_y = 22;
        building.work_x = 30;
        building.work_y = 30;
        building.request_flags = 1;  // may work
        building.worker = kWorker;
        world->building_high_water = kHouse;
        world->tiles[20][20].object_number = kHouse;
        world->tiles[20][20].flags = layout::kTileHasBuilding;
        PutSettler(kWorker, worker, kPlayer, 20, 20, firstJob).building = kHouse;
        return building;
    }

    // A pile with goods, known to its area; the player owns what lies there.
    std::uint16_t PutPile(std::uint32_t x, std::uint32_t y, Good good, std::uint32_t amount, PileKind kind) {
        world->AddPlayerCounter(kPlayer, Value(good), amount);
        return static_cast<std::uint16_t>(world->CreatePile(x, y, Value(good), amount, Value(kind)));
    }

    layout::Settler& Worker() const { return world->settlers[kWorker]; }
    std::uint32_t Amount(std::uint32_t pile) const { return world->piles[pile].amount; }
    std::uint32_t Owned(Good good) const { return world->players[kPlayer].goods[Value(good)]; }

    // One turn of settler 1, without waiting for its animation.
    void Turn() {
        Worker().counter = 0;
        world->UpdateSettlers();
    }
    // Runs the settlers until settler 1 has this job.
    testing::AssertionResult ReachesJob(SettlerJob job, int mostTicks = 2000) {
        for (int tick = 0; tick < mostTicks; ++tick) {
            if (Worker().job == job) {
                return testing::AssertionSuccess();
            }
            world->UpdateSettlers();
        }
        return testing::AssertionFailure() << "still at job " << Value(Worker().job);
    }

    World world = EmptyWorld();
    AnimationLengths animations{3};
};

}  // namespace s3re::game
