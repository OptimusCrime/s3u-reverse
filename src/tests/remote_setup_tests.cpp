// A client opens the map or the saved game that the host chose (GameSettings::RemoteSetup 0x4322e0).

#include "game/fileformats/map_file.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/globals.h"
#include "game/ui/game_settings_layout.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <iterator>
#include <memory>
#include <string>

namespace s3re::game {
namespace {

constexpr std::uint32_t kGameChunk = 0x1a;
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
        std::construct_at(&g_gameFolder, folder_.string() + "/");
        std::construct_at(&g_gameSettings);
    }
    ~RemoteSetup() noexcept override {
        std::destroy_at(&g_gameSettings);
        std::destroy_at(&g_gameFolder);
        std::filesystem::remove_all(folder_);
    }

    static bool Follow(const Host& host) {
        constexpr std::uint32_t kPlayers = 5;
        return g_gameSettings->RemoteSetup(kPlayers, 0, 1, &host.map, host.checksum, 2, 0x1234, host.map_size, 1, 3,
                                           0xabcd, host.savegame ? 1 : 0, kGuid, host.tick, host.seed, 4, 1, 0, 60);
    }

    // Writes a file with one chunk; returns its checksum as the host reads it.
    std::uint32_t Write(const std::filesystem::path& name, std::uint32_t type,
                        const fileformats::ChunkHeader& chunk) const {
        const std::string path = (folder_ / name).string();
        {
            fileformats::CMapFile file(0);
            file.Open(&path, fileformats::kOpenWrite);
            file.WriteChunkData(type, 0, chunk.size - static_cast<std::uint32_t>(sizeof(chunk)),
                                reinterpret_cast<const std::uint8_t*>(&chunk) + sizeof(chunk));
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
    EXPECT_FALSE(g_gameSettings->IsHost());
    EXPECT_EQ(5u, g_gameSettings->player_setups.size());
    EXPECT_EQ(2u, g_gameSettings->start_goods);
    EXPECT_EQ(60u, g_gameSettings->ngo_timeout);
    const RandomMapValues values = g_gameSettings->RandomMapParams();
    EXPECT_EQ(384u, values.map_size);
    EXPECT_EQ(1u, values.field0c);
    EXPECT_EQ(3u, values.symmetry);
    EXPECT_EQ(0xabcdu, values.map_seed);
    EXPECT_EQ(0x1234u, values.settings_seed);
    const auto* const info = static_cast<const fileformats::MapInfoChunk*>(g_gameSettings->map_file->GetChunk(1, 0));
    ASSERT_NE(nullptr, info);
    EXPECT_EQ(2u, info->kind);
    EXPECT_EQ(8u, info->slot_count);  // 352 * 352 tiles, one for every 16384 begun
}

TEST_F(RemoteSetup, ALargeRandomMapHasTwentyPlacesAtMost) {
    ASSERT_TRUE(Follow({.map_size = 640}));
    const auto* const info = static_cast<const fileformats::MapInfoChunk*>(g_gameSettings->map_file->GetChunk(1, 0));
    ASSERT_NE(nullptr, info);
    EXPECT_EQ(20u, info->slot_count);
}

TEST_F(RemoteSetup, TheMapMustBeTheHosts) {
    fileformats::MapInfoChunk info{};
    info.key = fileformats::ChunkKey(1, 0);
    info.size = sizeof(info);
    info.slot_count = 5;
    const std::uint32_t checksum = Write("Map/Here.map", 1, info);
    EXPECT_TRUE(Follow({.map = "Here.map", .checksum = checksum}));
    EXPECT_FALSE(Follow({.map = "Here.map", .checksum = checksum + 1}));
    EXPECT_FALSE(Follow({.map = "Missing.map", .checksum = checksum}));
}

TEST_F(RemoteSetup, ASavedGameMustBeOfTheSameMoment) {
    fileformats::SaveSetup1AChunk game{};
    game.key = fileformats::ChunkKey(kGameChunk, 0);
    game.size = sizeof(game);
    game.local_player_id = 3;
    std::copy(std::begin(kGuid), std::end(kGuid), game.game_guid);
    game.tick = 9000;
    game.seed = 77;
    // The file has the game's number for its name: three parts lowest byte first, as Windows writes them.
    Write("Save/Multi/00112233-6677-4455-bbaa-9988ffeeddcc.mps", kGameChunk, game);
    EXPECT_FALSE(Follow({.savegame = true, .tick = 9001, .seed = 77}));
    EXPECT_FALSE(Follow({.savegame = true, .tick = 9000, .seed = 78}));
    EXPECT_EQ(0, g_gameSettings->is_savegame);
    EXPECT_TRUE(Follow({.savegame = true, .tick = 9000, .seed = 77}));
    EXPECT_EQ(1, g_gameSettings->is_savegame);
    EXPECT_EQ(3u, g_gameSettings->local_net_id);
}

TEST_F(RemoteSetup, WithoutTheSavedGameItFails) { EXPECT_FALSE(Follow({.savegame = true})); }

}  // namespace
}  // namespace s3re::game
