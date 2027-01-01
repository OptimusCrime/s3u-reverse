// A client opens the map that the host chose (GameSettings::RemoteSetup 0x4322e0). Saved games: savegame_tests.cpp.

#include "game/fileformats/map_file.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/globals.h"
#include "game/ui/game_settings_layout.h"
#include "tests/game_settings.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace s3re::game {
namespace {

using Chunks = std::map<std::uint32_t, std::vector<std::uint8_t>>;

constexpr std::uint32_t kGuid[4] = {0x00112233, 0x44556677, 0x8899aabb, 0xccddeeff};

// What the host sends, as far as the tests change it.
struct Host {
    std::string map = "\\Random";
    std::uint32_t checksum = 0;
    std::uint32_t map_size = 384;
    bool savegame = false;
    std::uint32_t tick = 0;
    std::uint32_t seed = 0;
};

class RemoteSetup : public testing::Test {
protected:
    RemoteSetup()
        : folder_(std::filesystem::temp_directory_path() /
                  (std::string("s3re-setup-") + testing::UnitTest::GetInstance()->current_test_info()->name())) {
        std::filesystem::remove_all(folder_);
        std::filesystem::create_directories(folder_ / "Map");
        std::filesystem::create_directories(folder_ / "Save" / "Multi");
        g_gameFolder = folder_.string() + "/";
        RenewGameSettings();
    }
    ~RemoteSetup() noexcept override {
        RenewGameSettings();
        g_gameFolder.clear();
        std::filesystem::remove_all(folder_);
    }

    static bool Follow(const Host& host) {
        constexpr std::uint32_t kPlayers = 5;
        return g_gameSettings.RemoteSetup(kPlayers, 0, 1, &host.map, host.checksum, 2, 0x1234, host.map_size, 1, 3,
                                          0xabcd, host.savegame ? 1 : 0, kGuid, host.tick, host.seed, 4, 1, 0, 60);
    }

    // Writes the chunks (their data without the headers); returns the file's checksum as the host reads it.
    std::uint32_t Write(const std::filesystem::path& name, const Chunks& chunks) const {
        const std::string path = (folder_ / name).string();
        {
            fileformats::CMapFile file(0);
            file.Open(&path, fileformats::kOpenWrite);
            for (const auto& [type, data] : chunks) {
                file.WriteChunkData(type, 0, static_cast<std::uint32_t>(data.size()), data.data());
            }
            file.Close();
        }
        fileformats::CMapFile file(0);
        file.Open(&path, fileformats::kOpenRead);
        const std::uint32_t checksum = file.GetChecksum();
        file.Close();
        return checksum;
    }

    std::filesystem::path folder_;
};

TEST_F(RemoteSetup, ARandomMapIsMadeFromTheHostsNumbers) {
    ASSERT_TRUE(Follow({}));
    EXPECT_FALSE(g_gameSettings.IsHost());
    EXPECT_EQ(5u, g_gameSettings.player_setups.size());
    EXPECT_EQ(2u, g_gameSettings.start_goods);
    EXPECT_EQ(60u, g_gameSettings.ngo_timeout);
    const RandomMapValues values = g_gameSettings.RandomMapParams();
    EXPECT_EQ(384u, values.map_size);
    EXPECT_EQ(1u, values.field0c);
    EXPECT_EQ(3u, values.symmetry);
    EXPECT_EQ(0xabcdu, values.map_seed);
    EXPECT_EQ(0x1234u, values.settings_seed);
    const auto* const info = static_cast<const fileformats::MapInfoChunk*>(g_gameSettings.map_file->GetChunk(1, 0));
    ASSERT_NE(nullptr, info);
    EXPECT_EQ(2u, info->kind);
    EXPECT_EQ(8u, info->slot_count);  // 352 * 352 tiles, one for every 16384 begun
}

TEST_F(RemoteSetup, ALargeRandomMapHasTwentyPlacesAtMost) {
    ASSERT_TRUE(Follow({.map_size = 640}));
    const auto* const info = static_cast<const fileformats::MapInfoChunk*>(g_gameSettings.map_file->GetChunk(1, 0));
    ASSERT_NE(nullptr, info);
    EXPECT_EQ(20u, info->slot_count);
}

// The sizes: re/file_formats.md.
Chunks SmallMap() {
    Chunks chunks;
    chunks[1] = std::vector<std::uint8_t>(0x18);
    chunks[1][4] = 2;  // places
    chunks[2] = std::vector<std::uint8_t>(std::size_t{2} * 0x2d);
    chunks[6] = std::vector<std::uint8_t>(4 + 4 * 4 * 6);
    chunks[6][0] = 4;  // tiles in one direction
    return chunks;
}

TEST_F(RemoteSetup, TheMapMustBeTheHosts) {
    const std::uint32_t checksum = Write("Map/Here.map", SmallMap());
    EXPECT_TRUE(Follow({.map = "Here.map", .checksum = checksum}));
    EXPECT_FALSE(Follow({.map = "Here.map", .checksum = checksum + 1}));
    EXPECT_FALSE(Follow({.map = "Missing.map", .checksum = checksum}));
}

// The checksum says only that it is the host's file, not that the file is right.
TEST_F(RemoteSetup, ADamagedMapIsRefused) {
    for (const std::uint32_t type : {1u, 2u, 6u}) {
        Chunks chunks = SmallMap();
        chunks[type].pop_back();
        EXPECT_FALSE(Follow({.map = "Here.map", .checksum = Write("Map/Here.map", chunks)})) << type;
        chunks.erase(type);
        EXPECT_FALSE(Follow({.map = "Here.map", .checksum = Write("Map/Here.map", chunks)})) << type;
    }
}

TEST_F(RemoteSetup, WithoutTheSavedGameItFails) { EXPECT_FALSE(Follow({.savegame = true})); }

}  // namespace
}  // namespace s3re::game
