// The world built from a map file (map/load_map.cpp, CGameData::LoadMap 0x4fd540); the chunks' records: re/file_formats.md.

#include "game/buildings/building_layout.h"
#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/job_ids.h"
#include "game/enums/objects.h"
#include "game/enums/piles.h"
#include "game/fileformats/map_file.h"
#include "game/globals.h"
#include "game/ui/game_settings_layout.h"
#include "tests/game_settings.h"
#include "tests/job_world.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <vector>

namespace s3re::game {
namespace {

using Bytes = std::vector<std::uint8_t>;

constexpr std::uint32_t kLandscape = 6;
constexpr std::uint32_t kSettlers = 7;
constexpr std::uint32_t kBuildings = 8;
constexpr std::uint32_t kPiles = 9;
constexpr std::uint32_t kNoWorldUpdate = 0x40;
constexpr std::uint32_t kNobody = 0xff;

// A map of 48 x 48 tiles of grass with three places: player 1 has the first, nobody the second and player 2 the third.
class LoadMap : public JobWorld {
protected:
    static constexpr std::uint32_t kMapSize = 48;

    LoadMap() : landscape_(4 + kMapSize * kMapSize * 6) {
        RenewGameSettings();
        for (std::uint32_t k = 0; k < 20; ++k) {
            g_gameSettings.player_setups.Append(DirkPlayer());
        }
        // Nothing of the jobs' country but its tables.
        std::memset(world->tiles, 0, sizeof(world->tiles));
        for (layout::Building& building : world->buildings) {
            building.owner = 0xff;
        }
        for (layout::Area& area : world->areas) {
            area.player = 0xff;
        }
        // Small towers and castles: no builders or materials, the door, the tile they block, one more that they cover, one beside.
        for (const BuildingType type : {BuildingType::SmallTower, BuildingType::Castle}) {
            SetTable(g_buildingLayouts, std::size_t{Value(type)} * 600,
                     {0u, 0u, BuildingLayout::kDoor, 0u, 2u, BuildingLayout::kFootprint, 0u, 0u,
                      BuildingLayout::kBlockedEnd, 1u, 0u, BuildingLayout::kBorder, 0u, 3u, BuildingLayout::kEnd});
        }
        landscape_[0] = kMapSize;
        for (std::uint32_t k = 0; k < kMapSize * kMapSize; ++k) {
            std::uint8_t* const tile = &landscape_[4 + 6 * k];
            tile[1] = kGrass;
            tile[3] = 0xff;
        }
        file_.SetMemoryOnly();
    }
    ~LoadMap() noexcept override {
        RenewGameSettings();
        g_campaignMission = 0;
        g_worldUpdateDisabled = 0;
    }

    // The six bytes of a tile: height, terrain, object, place, flags, resources.
    std::uint8_t* Tile(std::uint32_t x, std::uint32_t y) { return &landscape_[4 + 6 * (y * kMapSize + x)]; }
    void Add(std::uint32_t type, const Bytes& data) {
        Bytes chunk(sizeof(fileformats::ChunkHeader) + data.size());
        const fileformats::ChunkHeader header{fileformats::ChunkKey(type, 0), static_cast<std::uint32_t>(chunk.size())};
        std::memcpy(chunk.data(), &header, sizeof(header));
        std::copy(data.begin(), data.end(), chunk.begin() + sizeof(header));
        file_.AddChunk(type, 0, reinterpret_cast<const fileformats::ChunkHeader*>(chunk.data()));
    }
    void AddRecords(std::uint32_t type, std::initializer_list<Bytes> records) {
        Bytes data = {static_cast<std::uint8_t>(records.size()), 0, 0, 0};
        for (const Bytes& record : records) {
            data.insert(data.end(), record.begin(), record.end());
        }
        Add(type, data);
    }
    void Load() {
        Add(kLandscape, landscape_);
        std::uint32_t players[20];
        std::fill(std::begin(players), std::end(players), kNobody);
        players[0] = kPlayer;
        players[2] = kEnemy;
        world->LoadMap(&file_, players);
    }

    Bytes landscape_;
    fileformats::CMapFile file_{0};
};

TEST_F(LoadMap, TheLandscape) {
    const Bytes high = {17, kGrass, 0, 2, 0, 0x35};
    std::copy(high.begin(), high.end(), Tile(20, 11));
    Tile(21, 11)[3] = 1;     // of the place nobody has
    Tile(30, 30)[2] = 0x6f;  // a reef of the map editor, on land
    AddRecords(kBuildings, {});
    Load();
    EXPECT_EQ(kMapSize, world->map_size);
    const layout::Tile& tile = world->tiles[20][11];
    EXPECT_EQ(17, tile.height);
    EXPECT_EQ(kEnemy, tile.owner);
    EXPECT_NE(0, tile.flags & layout::kTileOwned);
    EXPECT_EQ(0x35, tile.resources);
    EXPECT_EQ(0xff, world->tiles[21][11].owner);
    EXPECT_EQ(0, world->tiles[21][11].flags & layout::kTileOwned);
    EXPECT_EQ(0xff, world->tiles[11][20].owner);  // (x and y not mixed up)
    EXPECT_EQ(0x6f, world->tiles[30][30].object);
}

// The map has them in its landscape, but the place is nobody's.
TEST_F(LoadMap, BuildingsOfNobodyLeaveNoTrace) {
    constexpr std::uint8_t kBoth = layout::kTileBuildingFootprint | layout::kTileBlocked;
    for (const std::uint32_t x : {10u, 11u, 20u, 21u}) {
        Tile(x, 12)[4] = kBoth;
    }
    Tile(20, 12)[2] = kObjectFirstTree;
    AddRecords(kBuildings, {{1, Value(BuildingType::SmallTower), 20, 0, 12, 0, 0, 0, 0, 0, 0, 0}});
    Load();
    EXPECT_EQ(0u, world->building_high_water);
    EXPECT_EQ(kObjectNone, world->tiles[20][12].object);
    EXPECT_EQ(0, world->tiles[20][12].flags & kBoth);
    EXPECT_EQ(layout::kTileBlocked, world->tiles[21][12].flags & kBoth);  // (it never blocked that one)
    EXPECT_EQ(kBoth, world->tiles[10][12].flags & kBoth);
}

// place, type, x, y, how a tower is manned, then its soldiers: one figure each.
TEST_F(LoadMap, BuildingsAndTheirSoldiers) {
    const std::uint8_t tower = Value(BuildingType::SmallTower);
    const std::uint8_t castle = Value(BuildingType::Castle);
    AddRecords(kBuildings, {{0, tower, 10, 0, 12, 0, 0, 0, 0, 0, 0, 0},
                            {1, tower, 20, 0, 12, 0, 0, 0, 0, 0, 0, 0},
                            {2, castle, 30, 0, 25, 0, 1, 0x21, 0x01, 0x12, 0x10, 0x03}});
    Load();
    ASSERT_EQ(2u, world->building_high_water);
    const layout::Building& first = world->buildings[1];
    EXPECT_EQ(kPlayer, first.owner);
    EXPECT_EQ(10, first.x);
    EXPECT_EQ(12, first.y);
    EXPECT_EQ(0, first.buildup);
    const layout::Settler& guard = world->settlers[first.garrison];
    EXPECT_EQ(SettlerType::Swordsman1, guard.art);
    EXPECT_EQ(SettlerJob::SwordsmanInTower, guard.job);
    EXPECT_EQ(1, guard.building);
    EXPECT_EQ(0, guard.next);

    const layout::Building& second = world->buildings[2];
    EXPECT_EQ(kEnemy, second.owner);
    EXPECT_EQ(2 + 1 + 1, second.military.class1_wanted);  // swordsmen
    EXPECT_EQ(2 + 0 + 1, second.military.class2_wanted);  // bowmen
    EXPECT_EQ(0 + 3 + 1, second.military.class3_wanted);  // pikemen
    std::uint32_t counts[256] = {};
    for (std::uint32_t number = 1; number <= world->settler_high_water; ++number) {
        if (world->settlers[number].owner == kEnemy) {
            ++counts[Value(world->settlers[number].art)];
        }
    }
    EXPECT_EQ(2u, counts[Value(SettlerType::Swordsman1)]);
    EXPECT_EQ(1u, counts[Value(SettlerType::Swordsman2)]);
    EXPECT_EQ(1u, counts[Value(SettlerType::Swordsman3)]);
    EXPECT_EQ(2u, counts[Value(SettlerType::Bowman1)]);
    EXPECT_EQ(0u, counts[Value(SettlerType::Bowman2)]);
    EXPECT_EQ(1u, counts[Value(SettlerType::Bowman3)]);
    EXPECT_EQ(0u, counts[Value(SettlerType::Pikeman1)]);
    EXPECT_EQ(3u, counts[Value(SettlerType::Pikeman2)]);
    EXPECT_EQ(1u, counts[Value(SettlerType::Pikeman3)]);
}

TEST_F(LoadMap, SettlersAndPiles) {
    Tile(25, 25)[3] = 1;
    AddRecords(kBuildings, {});
    AddRecords(kSettlers, {{0, Value(SettlerType::Digger), 12, 0, 13, 0},
                           {1, Value(SettlerType::Digger), 14, 0, 13, 0},
                           {2, Value(SettlerType::Swordsman1), 16, 0, 13, 0}});
    const std::uint8_t kind = Value(PileKind::Output);
    AddRecords(kPiles, {{20, 0, 21, 0, Value(Good::Stone), 5, kind, 0},
                        {25, 0, 25, 0, Value(Good::Stone), 5, kind, 0},  // on the land of nobody's place
                        {22, 0, 21, 0, Value(Good::Stone), 0, 0, 0}});   // nothing
    Load();
    EXPECT_EQ(2u, world->settler_high_water);
    const layout::Settler& digger = world->settlers[world->tiles[12][13].settler];
    EXPECT_EQ(SettlerType::Digger, digger.art);
    EXPECT_EQ(kPlayer, digger.owner);
    EXPECT_EQ(0, world->tiles[14][13].settler);
    EXPECT_EQ(kEnemy, world->settlers[world->tiles[16][13].settler].owner);
    EXPECT_EQ(1, world->players[kPlayer].population_limit_base);  // a civilian needs a bed
    EXPECT_EQ(0, world->players[kEnemy].population_limit_base);

    const layout::Pile& pile = world->piles[world->tiles[20][21].object_number];
    EXPECT_EQ(Good::Stone, pile.good);
    EXPECT_EQ(5, pile.amount);
    EXPECT_EQ(0, world->tiles[25][25].object_number);
    EXPECT_EQ(0, world->tiles[22][21].object_number);
    EXPECT_EQ(0, world->tiles[25][25].search_mark);
}

TEST_F(LoadMap, AMapMayStandStill) {
    AddRecords(kBuildings, {});
    Load();
    EXPECT_EQ(0u, g_worldUpdateDisabled);
    Add(kNoWorldUpdate, {});
    Load();
    EXPECT_EQ(1u, g_worldUpdateDisabled);
}

// What some missions change in their maps (0x4fe5bb).
TEST_F(LoadMap, MissionsChangeTheirMap) {
    AddRecords(kBuildings, {});
    Tile(8, 9)[5] = 0x3f;
    Tile(9, 9)[5] = 0x0f;  // no kind of resource
    g_campaignMission = 49;
    Load();
    EXPECT_EQ(0x37, world->tiles[8][9].resources);
    EXPECT_EQ(0x0f, world->tiles[9][9].resources);
    world->players[0].mana = 0;
    g_campaignMission = 61;
    Load();
    EXPECT_EQ(60, world->players[0].mana);
    EXPECT_EQ(0x3f, world->tiles[8][9].resources);
}

// Mission 50 starts with four ferries: 24 pioneers on three of them and eight swordsmen on the last.
TEST_F(LoadMap, FerriesOfMission50) {
    AddRecords(kBuildings, {});
    g_campaignMission = 50;
    Load();
    const std::uint32_t last = world->tiles[90][540].settler;
    EXPECT_EQ(SettlerType::Ferry, world->settlers[last].art);
    EXPECT_EQ(8, world->settlers[last].passengers);
    std::uint32_t passengers = 0;
    for (std::uint32_t number = world->settlers[last].next; number != 0; number = world->settlers[number].next) {
        EXPECT_EQ(SettlerType::Swordsman1, world->settlers[number].art);
        EXPECT_EQ(SettlerJob::OnBoard, world->settlers[number].job);
        ++passengers;
    }
    EXPECT_EQ(8u, passengers);
    EXPECT_EQ(SettlerType::Pioneer, world->settlers[world->settlers[world->tiles[60][510].settler].next].art);
    EXPECT_EQ(24, world->players[0].population_limit_base);
    EXPECT_EQ(0, world->tiles[60][530].settler);
}

}  // namespace
}  // namespace s3re::game
