// Maps whose chunks have impossible sizes, are missing or shorter than their own counts say (fileformats/map_file.cpp,
// fileformats/file_check.cpp). Savegames: savegame_tests.cpp.

#include "game/fileformats/file_check.h"
#include "game/fileformats/map_file.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace s3re::game::fileformats {
namespace {

using Bytes = std::vector<std::uint8_t>;

void Append(Bytes& bytes, std::uint32_t value) {
    for (int shift = 0; shift < 32; shift += 8) {
        bytes.push_back(static_cast<std::uint8_t>(value >> shift));
    }
}

// --- sizes no chunk can have

// A file with chunk headers alone: in front of chunk 2 and its four bytes stands chunk 1 with the size to be tried.
class ChunkSizes : public testing::Test {
protected:
    ChunkSizes()
        : path_((std::filesystem::temp_directory_path() /
                 (std::string("s3re-") + testing::UnitTest::GetInstance()->current_test_info()->name() + ".map"))
                    .string()) {}
    ~ChunkSizes() noexcept override {
        file_.Close();  // (Windows deletes no open file)
        std::filesystem::remove(path_);
    }

    void OpenWithSize(std::uint32_t size) {
        Bytes bytes;
        for (const std::uint32_t word : {0u, kFileTypeMap, 1u, size, 2u, 12u, 0u}) {
            Append(bytes, word);
        }
        {
            std::ofstream to(path_, std::ios::binary | std::ios::trunc);
            to.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        }
        file_.Open(&path_, kOpenRead | kOpenNoChecksum);
    }

    std::string path_;
    CMapFile file_{0};
};

TEST_F(ChunkSizes, TheNextChunkIsFoundBehindAWholeOne) {
    OpenWithSize(8);
    EXPECT_NE(nullptr, file_.GetChunk(1, 0));
    EXPECT_NE(nullptr, file_.GetChunk(2, 0));
    EXPECT_EQ((std::map<std::uint32_t, std::uint32_t>{{1, 8}, {2, 12}}), file_.ChunkSizes());
}

// S3.EXE looks at the same place for ever with 0, and goes from chunk to chunk and back with -8.
TEST_F(ChunkSizes, TheSearchEndsAtAnImpossibleSize) {
    for (const std::uint32_t size : {0u, 1u, 7u, 0xfffffff8u, 0x80000000u}) {
        OpenWithSize(size);
        EXPECT_EQ(nullptr, file_.GetChunk(2, 0)) << size;
        EXPECT_EQ(nullptr, file_.GetChunk(1, 0)) << size;  // (not a chunk without its header)
        EXPECT_TRUE(file_.ChunkSizes().empty()) << size;
        file_.Close();
    }
}

// The lists of saved games ask this before they read a game's header.
TEST_F(ChunkSizes, AChunkIsWholeWithAllOfItsFields) {
    OpenWithSize(8);
    const auto* const first = file_.GetChunk(1, 0);
    EXPECT_TRUE(IsWholeChunk(first));
    EXPECT_FALSE(IsWholeChunk(static_cast<const MapInfoChunk*>(first)));
    EXPECT_FALSE(IsWholeChunk(file_.GetChunk(3, 0)));  // (there is none)
}

TEST_F(ChunkSizes, AChunkLargerThanTheFileIsNotThere) {
    for (const std::uint32_t size : {21u, 1000u, 0x7fffffffu}) {
        OpenWithSize(size);
        EXPECT_EQ(nullptr, file_.GetChunk(1, 0)) << size;
        EXPECT_EQ(nullptr, file_.GetChunk(2, 0)) << size;
        EXPECT_TRUE(file_.ChunkSizes().empty()) << size;
        file_.Close();
    }
}

// --- what a map needs

// A map of 4 x 4 tiles with two places; the chunks' data without the headers. The sizes: re/file_formats.md.
class WholeMap : public testing::Test {
protected:
    WholeMap() {
        chunks_[1] = Bytes(0x18);
        chunks_[1][4] = 2;  // places
        chunks_[2] = Bytes(std::size_t{2} * 0x2d);
        chunks_[3] = Bytes(0x21 + 2 * 2);  // a name, two places
        chunks_[6] = Bytes(4 + 4 * 4 * 6);
        chunks_[6][0] = 4;  // tiles in one direction
    }
    ~WholeMap() noexcept override = default;

    CMapFile& File() {
        file_.Close();
        file_.SetMemoryOnly();
        for (const auto& [type, data] : chunks_) {
            Bytes chunk;
            Append(chunk, type);
            Append(chunk, static_cast<std::uint32_t>(sizeof(ChunkHeader) + data.size()));
            chunk.insert(chunk.end(), data.begin(), data.end());
            file_.AddChunk(type, 0, reinterpret_cast<const ChunkHeader*>(chunk.data()));
        }
        return file_;
    }
    bool IsWhole() { return IsWholeMap(File()); }
    // Whether the map counts as whole with `data` as chunk `type`; afterwards it is as before.
    bool IsWholeWith(std::uint32_t type, const Bytes& data) {
        const auto before = chunks_;
        chunks_[type] = data;
        const bool whole = IsWhole();
        chunks_ = before;
        return whole;
    }

    std::map<std::uint32_t, Bytes> chunks_;
    CMapFile file_{0};
};

TEST_F(WholeMap, EveryNeededChunkWithEveryByte) {
    ASSERT_TRUE(IsWhole());
    for (const std::uint32_t type : {1u, 2u, 3u, 6u}) {
        Bytes shorter = chunks_[type];
        shorter.pop_back();
        EXPECT_FALSE(IsWholeWith(type, shorter)) << type;
    }
    for (const std::uint32_t type : {1u, 2u, 6u}) {
        const auto before = chunks_;
        chunks_.erase(type);
        EXPECT_FALSE(IsWhole()) << type;
        chunks_ = before;
    }
}

TEST_F(WholeMap, OnlyAMissionNeedsATeamSetup) {
    EXPECT_TRUE(IsWholeMission(File()));
    chunks_.erase(3);
    EXPECT_TRUE(IsWhole());
    EXPECT_FALSE(IsWholeMission(File()));
}

TEST_F(WholeMap, OneToTwentyPlaces) {
    chunks_.erase(3);
    chunks_[2] = Bytes(std::size_t{21} * 0x2d);
    for (const std::uint8_t places : {std::uint8_t{1}, std::uint8_t{20}}) {
        chunks_[1][4] = places;
        EXPECT_TRUE(IsWhole()) << int{places};
    }
    for (const std::uint8_t places : {std::uint8_t{0}, std::uint8_t{21}}) {
        chunks_[1][4] = places;
        EXPECT_FALSE(IsWhole()) << int{places};
    }
}

// Without a landscape it must be a random map's file.
TEST_F(WholeMap, ARandomMapHasNoLandscape) {
    chunks_.erase(6);
    chunks_[5] = Bytes(0x10);
    EXPECT_TRUE(IsWhole());
    chunks_[5].pop_back();
    EXPECT_FALSE(IsWhole());
}

// Two records: settlers of 6 bytes, buildings of 12, piles of 8.
TEST_F(WholeMap, TheListsHoldWhatTheyCount) {
    const std::map<std::uint32_t, std::size_t> recordBytes = {{7, 6}, {8, 12}, {9, 8}};
    for (const auto& [type, bytes] : recordBytes) {
        Bytes list(4 + 2 * bytes);
        list[0] = 2;
        EXPECT_TRUE(IsWholeWith(type, list)) << type;
        list.pop_back();
        EXPECT_FALSE(IsWholeWith(type, list)) << type;
        list[3] = 0x80;  // a count whose bytes don't fit into 32 bits
        EXPECT_FALSE(IsWholeWith(type, list)) << type;
        EXPECT_FALSE(IsWholeWith(type, {})) << type;
    }
}

TEST_F(WholeMap, AMapLargerThanTheWorldIsRefused) {
    Bytes landscape(4 + 769 * 769 * 6);
    landscape[1] = 3;  // 768, the largest
    EXPECT_TRUE(IsWholeWith(6, landscape));
    landscape[0] = 1;
    EXPECT_FALSE(IsWholeWith(6, landscape));
}

}  // namespace
}  // namespace s3re::game::fileformats
