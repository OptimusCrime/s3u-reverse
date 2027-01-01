// A game saved and loaded again (logic/save_game.cpp, logic/load_save_game.cpp, ui/game_settings_load.cpp).

#include "game/class_types.h"
#include "game/enums/buildings.h"
#include "game/enums/races.h"
#include "game/fileformats/map_file.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/world.h"
#include "tests/game_settings.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <initializer_list>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace s3re::game {
namespace {

constexpr std::int32_t kVersion = 0xa0;  // the original's own savegames
constexpr std::uint32_t kPerson = 0;
constexpr std::uint32_t kLocal = 1;
constexpr std::uint32_t kComputer = 2;

// Bytes that differ from field to field and from one call to the next.
class Pattern {
public:
    void Fill(void* to, std::size_t bytes) {
        auto* const at = static_cast<std::uint8_t*>(to);
        for (std::size_t i = 0; i < bytes; ++i) {
            state_ = state_ * 69069 + 1;
            at[i] = static_cast<std::uint8_t>(state_ >> 24);
        }
    }
    template <typename T>
    void Fill(T& field) {
        Fill(&field, sizeof(field));
    }

private:
    std::uint32_t state_ = 1;
};

template <typename T>
testing::AssertionResult Same(const T& a, const T& b, std::size_t bytes = sizeof(T)) {
    const auto* const left = reinterpret_cast<const std::uint8_t*>(&a);
    const auto* const right = reinterpret_cast<const std::uint8_t*>(&b);
    const auto* const end = left + bytes;
    const auto different = std::mismatch(left, end, right).first;
    if (different == end) {
        return testing::AssertionSuccess();
    }
    return testing::AssertionFailure() << "from byte " << different - left << " on";
}

// The game's folder is one of the test's own, the settings and the folder's name are built as the program does it.
class SaveGames : public testing::Test {
protected:
    static constexpr std::uint32_t kSize = 32;
    static constexpr std::uint16_t kArea = 3;

    SaveGames()
        : folder_(std::filesystem::temp_directory_path() /
                  (std::string("s3re-") + testing::UnitTest::GetInstance()->current_test_info()->name())) {
        std::filesystem::remove_all(folder_);
        std::filesystem::create_directories(folder_);
        g_gameFolder = folder_.string() + "/";
        RenewGameSettings();
        g_versionNumber = kVersion;
        saved_.world = std::make_unique<CGameData>();
        loaded_.world = std::make_unique<CGameData>();
    }
    ~SaveGames() noexcept override {
        RenewGameSettings();
        g_gameFolder.clear();
        std::filesystem::remove_all(folder_);
    }

    // A country without meaning, but with something in every part of it that is saved.
    void FillWorld(CGameData& world) const {
        Pattern pattern;
        world.map_size = kSize;
        for (std::uint32_t x = 0; x < kSize; ++x) {
            pattern.Fill(world.tiles[x], kSize * sizeof(layout::Tile));
            for (std::uint32_t y = 0; y < kSize; ++y) {
                world.tiles[x][y].area = kArea;
            }
        }
        world.settler_high_water = 5;
        pattern.Fill(world.settlers, 6 * sizeof(world.settlers[0]));
        world.building_high_water = 4;
        pattern.Fill(world.buildings, 5 * sizeof(world.buildings[0]));
        for (std::uint32_t number = 0; number <= 4; ++number) {
            world.buildings[number].art = BuildingType::Sawmill;  // (loading frees some tiles of a castle)
        }
        world.pile_high_water = 7;
        pattern.Fill(world.piles, 8 * sizeof(world.piles[0]));
        world.trade_high_water = 2;
        pattern.Fill(world.trades, 3 * sizeof(world.trades[0]));
        world.timer_high_water = 3;
        pattern.Fill(world.timers, 4 * sizeof(world.timers[0]));
        world.area_high_water = kArea;
        pattern.Fill(world.areas[kArea]);
        pattern.Fill(world.players);
        pattern.Fill(world.random_state);
        pattern.Fill(world.statistics);
        pattern.Fill(world.events);
        pattern.Fill(world.pending_events);
        pattern.Fill(world.active_settlers);
        pattern.Fill(world.warmap_a);
        pattern.Fill(world.warmap_b);
        pattern.Fill(world.notifications);
        pattern.Fill(world.victory_conditions);
        world.victory_conditions.protect_players = 0;
        world.objectives_enabled = 1;
        pattern.Fill(world.objectives);
        world.objective_timeout = 45;
        world.local_player = 2;
        world.economy_phase = 11;
        world.camera_x = 400;
        world.camera_y = 300;
        for (std::uint16_t k = 0; k < 20; ++k) {
            g_playerColourIndex[k] = static_cast<std::uint16_t>(19 - k);
        }
    }
    void AddPlayer(std::uint32_t type, std::uint32_t id, std::uint32_t party, Race race) {
        while (g_gameSettings.teams.size() <= party) {
            g_gameSettings.teams.Insert(CTeam(static_cast<std::int32_t>(g_gameSettings.teams.size())));
        }
        DirkPlayer player;
        player.type = type;
        player.player_id = id;
        player.party = party;
        player.race = static_cast<std::uint32_t>(Value(race));
        g_gameSettings.teams[party].AddPlayerId(static_cast<std::int32_t>(g_gameSettings.player_setups.size()));
        g_gameSettings.player_setups.Append(player);
    }
    std::string PathOf(const std::string& name) const { return (folder_ / "Save" / name).string(); }

    // Saves, and loads the file as the menu and then the logic thread do.
    void SaveAndLoad() {
        AddPlayer(kLocal, 0, 0, Race::Egyptian);
        AddPlayer(kComputer, 1, 1, Race::Asian);
        const std::string name = "test.sav";
        ASSERT_TRUE(saved_.SaveGame(&name));
        ASSERT_EQ(0u, g_gameSettings.LoadSaveGame(PathOf(name), 0));
        loaded_.LoadSaveGame(g_gameSettings.map_file.get());
    }

    std::filesystem::path folder_;
    CLogicThread saved_;
    CLogicThread loaded_;
};

TEST_F(SaveGames, TheWorldComesBack) {
    CGameData& before = *saved_.world;
    const CGameData& after = *loaded_.world;
    FillWorld(before);
    g_gameTick = 12345;
    g_campaignMission = 7;
    g_playerInfo[2].name = "Thor";
    g_playerInfo[2].stats.points = 99;
    ASSERT_NO_FATAL_FAILURE(SaveAndLoad());
    g_gameTick = 0;
    g_campaignMission = 0;
    g_playerInfo[2] = {};
    loaded_.LoadSaveGame(g_gameSettings.map_file.get());

    EXPECT_EQ(12345u, g_gameTick);
    EXPECT_EQ(7, g_campaignMission);
    EXPECT_EQ("Thor", g_playerInfo[2].name);
    EXPECT_EQ(99, g_playerInfo[2].stats.points);
    ASSERT_EQ(kSize, after.map_size);
    for (std::uint32_t x = 0; x < kSize; ++x) {
        EXPECT_TRUE(Same(before.tiles[x], after.tiles[x], kSize * sizeof(layout::Tile))) << x;
    }
    EXPECT_EQ(5u, after.settler_high_water);
    EXPECT_TRUE(Same(before.settlers, after.settlers, 6 * sizeof(before.settlers[0])));
    EXPECT_EQ(0xff, after.settlers[6].owner);  // the others stay free
    EXPECT_TRUE(Same(before.buildings, after.buildings, 5 * sizeof(before.buildings[0])));
    EXPECT_TRUE(Same(before.piles, after.piles, 8 * sizeof(before.piles[0])));
    EXPECT_TRUE(Same(before.trades, after.trades, 3 * sizeof(before.trades[0])));
    EXPECT_TRUE(Same(before.timers, after.timers, 4 * sizeof(before.timers[0])));
    EXPECT_TRUE(Same(before.areas[kArea], after.areas[kArea]));
    EXPECT_TRUE(Same(before.players, after.players));
    EXPECT_TRUE(Same(before.random_state, after.random_state));
    EXPECT_TRUE(Same(before.statistics, after.statistics));
    EXPECT_TRUE(Same(before.pending_events, after.pending_events));
    EXPECT_TRUE(Same(before.active_settlers, after.active_settlers));
    EXPECT_TRUE(Same(before.warmap_a, after.warmap_a));
    EXPECT_TRUE(Same(before.warmap_b, after.warmap_b));
    EXPECT_TRUE(Same(before.notifications, after.notifications));
    EXPECT_TRUE(Same(before.victory_conditions, after.victory_conditions));
    EXPECT_TRUE(Same(before.objectives, after.objectives));
    EXPECT_EQ(1, after.objectives_enabled);
    EXPECT_EQ(45, after.objective_timeout);
    EXPECT_EQ(2, after.local_player);
    EXPECT_EQ(11u, after.economy_phase);
    EXPECT_EQ(400, after.camera_x);
}

// What the original doesn't bring back (re/file_formats.md, "Savegame chunks").
TEST_F(SaveGames, WhatIsLostOnTheWay) {
    CGameData& before = *saved_.world;
    const CGameData& after = *loaded_.world;
    FillWorld(before);
    before.area_high_water = kArea + 1;
    before.areas[kArea + 1].player = 1;  // no tile belongs to it
    for (std::uint16_t k = 0; k < 20; ++k) {
        g_playerColourIndex[k] = static_cast<std::uint16_t>(k + 50);
    }
    ASSERT_NO_FATAL_FAILURE(SaveAndLoad());
    for (std::uint16_t k = 0; k < 20; ++k) {
        g_playerColourIndex[k] = 0;
    }
    loaded_.LoadSaveGame(g_gameSettings.map_file.get());
    EXPECT_EQ(0xff, after.areas[kArea + 1].player);
    constexpr std::size_t kEventBytes = 12000;  // of 16000
    EXPECT_TRUE(Same(before.events, after.events, kEventBytes));
    EXPECT_FALSE(Same(before.events, after.events));
    EXPECT_EQ(50 + 15, g_playerColourIndex[15]);  // 16 of 20 colours are in the file
    EXPECT_EQ(0, g_playerColourIndex[16]);
    EXPECT_EQ(10000000, after.camera_drawn_x);  // so that everything is drawn anew
    EXPECT_EQ(63u, after.minimap_cycle);
}

// Savegames before version 0x82 have no colours, before 0x86 no statistics, before 0x89 other player flags, before 0x96 no
// objectives and before 0x99 no time limit.
TEST_F(SaveGames, AnOldSavegameGetsDefaults) {
    FillWorld(*saved_.world);
    g_versionNumber = 0x81;
    loaded_.world->statistics[1][2][3] = 4;
    ASSERT_NO_FATAL_FAILURE(SaveAndLoad());
    const CGameData& after = *loaded_.world;
    EXPECT_EQ(0, g_playerColourIndex[0]);
    EXPECT_EQ(19, g_playerColourIndex[19]);
    EXPECT_EQ(0, after.statistics[1][2][3]);
    EXPECT_EQ(0, after.players[3].flags);
    EXPECT_EQ(0, after.objectives_enabled);
    EXPECT_EQ(60, after.objective_timeout);
}

TEST_F(SaveGames, TheSetupComesBackWithTheLocalPlayer) {
    saved_.world->map_size = kSize;
    GameSettings& settings = g_gameSettings;
    settings.map_name = "Three rivers";
    settings.start_goods = 2;
    settings.local_player_id = 4;
    AddPlayer(kComputer, 0, 0, Race::Roman);
    AddPlayer(kPerson, 3, 1, Race::Amazon);
    AddPlayer(kLocal, 4, 2, Race::Asian);
    const std::string name = "setup.sav";
    ASSERT_TRUE(saved_.SaveGame(&name));
    RenewGameSettings();

    ASSERT_EQ(0u, settings.LoadSaveGame(PathOf(name), 0));
    EXPECT_EQ("Three rivers", settings.MapName());
    EXPECT_EQ(2u, settings.start_goods);
    ASSERT_EQ(3u, settings.player_setups.size());
    EXPECT_EQ(kComputer, settings.player_setups[0].type);
    EXPECT_EQ(kPerson, settings.player_setups[1].type);
    EXPECT_EQ(kLocal, settings.player_setups[2].type);  // found by the id it had
    EXPECT_EQ(static_cast<std::uint32_t>(Value(Race::Amazon)), settings.player_setups[1].race);
    EXPECT_EQ(2u, settings.player_setups[2].party);
    EXPECT_EQ(3u, settings.teams.size());
}

TEST_F(SaveGames, ABrokenOrMissingFileIsNotLoaded) {
    saved_.world->map_size = kSize;
    const std::string name = "broken.sav";
    EXPECT_EQ(1u, g_gameSettings.LoadSaveGame(PathOf(name), 0));
    AddPlayer(kLocal, 0, 0, Race::Roman);
    ASSERT_TRUE(saved_.SaveGame(&name));
    std::filesystem::resize_file(PathOf(name), 5000);
    EXPECT_EQ(1u, g_gameSettings.LoadSaveGame(PathOf(name), 0));
    EXPECT_EQ(nullptr, g_gameSettings.map_file);
}

// A file with a right checksum that lacks a chunk, or has one of a single byte: S3.EXE reads from address 0 or past the
// chunk. The chunk numbers: re/file_formats.md, "Savegame chunks".
TEST_F(SaveGames, AFileWithoutAChunkIsNotLoaded) {
    FillWorld(*saved_.world);
    AddPlayer(kLocal, 0, 0, Race::Roman);
    const std::string name = "whole.sav";
    ASSERT_TRUE(saved_.SaveGame(&name));
    struct Chunk {
        std::uint32_t key;
        std::vector<std::uint8_t> data;
    };
    std::vector<Chunk> chunks;
    {
        fileformats::CMapFile file(0);
        const std::string path = PathOf(name);
        file.Open(&path, fileformats::kOpenRead);
        for (const auto& [key, size] : file.ChunkSizes()) {
            const auto bytes = file.CopyOfChunk(key & 0xffff, key >> 16);
            ASSERT_EQ(size, bytes.size());
            chunks.push_back({key, {bytes.begin() + sizeof(fileformats::ChunkHeader), bytes.end()}});
        }
    }
    const std::string path = PathOf("changed.sav");
    const auto load = [&] {
        fileformats::CMapFile file(0);
        file.Open(&path, fileformats::kOpenWrite);
        for (const Chunk& chunk : chunks) {
            file.WriteChunkData(chunk.key & 0xffff, chunk.key >> 16, static_cast<std::uint32_t>(chunk.data.size()),
                                chunk.data.data());
        }
        file.Close();
        return g_gameSettings.LoadSaveGame(path, 0);
    };
    ASSERT_EQ(0u, load());
    std::set<std::uint32_t> needed;
    for (std::size_t k = 0; k < chunks.size(); ++k) {
        const Chunk whole = chunks[k];
        chunks.erase(chunks.begin() + static_cast<std::ptrdiff_t>(k));
        if (load() != 0) {
            needed.insert(whole.key & 0xffff);
        }
        chunks.insert(chunks.begin() + static_cast<std::ptrdiff_t>(k), {whole.key, {0}});
        if (needed.contains(whole.key & 0xffff)) {
            EXPECT_EQ(1u, load()) << std::hex << whole.key;
        }
        chunks[k] = whole;
    }
    // Not the setup's later parts (0x1a, 0x1b, 0x1e), which have defaults.
    EXPECT_EQ((std::set<std::uint32_t>{0,  1,  2,  3,  4,  6,    7,    8,    9,    10,   11,
                                       12, 13, 14, 15, 16, 0x14, 0x18, 0x19, 0x1c, 0x1d, 0x1f}),
              needed);

    // The computer players' state: nothing or all three parts.
    chunks.push_back({0x15, std::vector<std::uint8_t>(0x20f8)});
    EXPECT_EQ(1u, load());
    chunks.push_back({0x16, std::vector<std::uint8_t>(0x1ad8)});
    EXPECT_EQ(1u, load());
    chunks.push_back({0x17, std::vector<std::uint8_t>(0x51c)});
    EXPECT_EQ(0u, load());
}

// A client of a network game opens its own file of the game the host goes on with (GameSettings::RemoteSetup).
TEST_F(SaveGames, AClientNeedsAWholeFileOfTheSameMoment) {
    constexpr std::uint32_t kGuid[4] = {0x00112233, 0x44556677, 0x8899aabb, 0xccddeeff};
    std::filesystem::create_directories(folder_ / "Save" / "Multi");
    FillWorld(*saved_.world);
    AddPlayer(kLocal, 3, 0, Race::Roman);
    std::copy(std::begin(kGuid), std::end(kGuid), g_gameSettings.game_guid);
    // The file has the game's number for its name: three parts lowest byte first, as Windows writes them.
    const std::string name = "Multi/00112233-6677-4455-bbaa-9988ffeeddcc.mps";
    ASSERT_TRUE(saved_.SaveGame(&name));
    const std::string path = PathOf(name);
    std::map<std::uint32_t, std::vector<std::uint8_t>> chunks;
    {
        fileformats::CMapFile file(0);
        file.Open(&path, fileformats::kOpenRead);
        for (const auto& [key, size] : file.ChunkSizes()) {
            chunks[key] = file.CopyOfChunk(key & 0xffff, key >> 16);
        }
    }
    fileformats::SaveSetup1AChunk game{};
    ASSERT_EQ(sizeof(game), chunks[0x1a].size());
    std::memcpy(&game, chunks[0x1a].data(), sizeof(game));

    const auto follow = [&](std::uint32_t tick, std::uint32_t seed) {
        RenewGameSettings();  // (closes the file)
        const std::string map = "Three rivers";
        return g_gameSettings.RemoteSetup(1, 0, 0, &map, 0, 2, 0x1234, 0, 0, 0, 0, 1, kGuid, tick, seed, 4, 0, 0, 60);
    };
    EXPECT_FALSE(follow(game.tick + 1, game.seed));
    EXPECT_FALSE(follow(game.tick, game.seed ^ 1));
    EXPECT_EQ(0, g_gameSettings.is_savegame);
    EXPECT_TRUE(follow(game.tick, game.seed));
    EXPECT_EQ(1, g_gameSettings.is_savegame);
    EXPECT_EQ(game.local_player_id, g_gameSettings.local_net_id);

    // Without the map's overview, and with half of it: the checksum is right.
    for (const bool half : {false, true}) {
        RenewGameSettings();
        fileformats::CMapFile file(0);
        file.Open(&path, fileformats::kOpenWrite);
        for (const auto& [key, bytes] : chunks) {
            const std::size_t size = bytes.size() - sizeof(fileformats::ChunkHeader);
            if (key != 11 || half) {
                file.WriteChunkData(key & 0xffff, key >> 16, static_cast<std::uint32_t>(key == 11 ? size / 2 : size),
                                    bytes.data() + sizeof(fileformats::ChunkHeader));
            }
        }
        file.Close();
        EXPECT_FALSE(follow(game.tick, game.seed)) << half;
        EXPECT_EQ(0, g_gameSettings.is_savegame);
    }
}

// (0x50abd6 looks at the sign of the error: the save menu then says that saving failed.)
TEST_F(SaveGames, SavingWhereNothingCanBeWrittenFails) {
    saved_.world->map_size = kSize;
    const std::string name = "folder.sav";
    std::filesystem::create_directories(PathOf(name));
    EXPECT_FALSE(saved_.SaveGame(&name));
}

}  // namespace
}  // namespace s3re::game
