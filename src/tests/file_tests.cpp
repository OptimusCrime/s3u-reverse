// File formats: the files of maps and savegames with their scrambled chunks and checksum, sound files.

#include "containers/vector.h"
#include "game/fileformats/map_file.h"
#include "host/films/avi_file.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

namespace s3re {
namespace {

namespace fileformats = game::fileformats;

TEST(MapFile, DecodingUndoesEncoding) {
    // The chunk's header stays readable. After about 10.9 million bytes the counter has its highest bit set, and
    // the key changes in another way.
    constexpr std::uint32_t kHeader = sizeof(fileformats::ChunkHeader);
    constexpr std::uint32_t kCounterAtHeader = 0x628;
    for (const std::uint32_t size : {1000u, 11000000u}) {
        std::vector<std::uint8_t> plain(size);
        for (std::uint32_t i = 0; i < size; ++i) {
            plain[i] = static_cast<std::uint8_t>(i * 37 + i / 7);
        }
        for (const std::uint8_t type : {std::uint8_t{1}, std::uint8_t{6}, std::uint8_t{0xff}}) {
            auto data = plain;
            fileformats::EncodeChunkData(data.data(), kHeader, size, type, kCounterAtHeader);
            EXPECT_NE(data, plain);
            EXPECT_TRUE(std::equal(data.begin(), data.begin() + kHeader, plain.begin()));
            fileformats::DecodeChunkData(data.data(), size, type);
            EXPECT_EQ(plain, data);
        }
    }
}

TEST(MapFile, ChecksumRotatesAndMixes) {
    EXPECT_EQ(5u, fileformats::ChecksumStep(0, 5));
    EXPECT_EQ(3u, fileformats::ChecksumStep(0x80000001, 0));
    EXPECT_EQ(1u, fileformats::ChecksumStep(0x80000000, 1));  // the carried bit is or-ed in after the word
    EXPECT_EQ(0x00020001u, fileformats::ChunkKey(0x50001, 0x70002));
}

void Append(std::vector<std::uint8_t>* file, std::string_view text) {
    file->insert(file->end(), text.begin(), text.end());
}
void Append(std::vector<std::uint8_t>* file, std::uint32_t value, int bytes) {
    for (int i = 0; i < bytes; ++i) {
        file->push_back(static_cast<std::uint8_t>(value >> 8 * i));
    }
}

std::vector<std::uint8_t> WaveFile(std::uint32_t channels, std::initializer_list<std::int16_t> samples) {
    std::vector<std::uint8_t> file;
    const auto size = static_cast<std::uint32_t>(samples.size() * 2);
    Append(&file, "RIFF");
    Append(&file, 36 + size, 4);
    Append(&file, "WAVEfmt ");
    Append(&file, 16, 4);
    Append(&file, 1, 2);
    Append(&file, channels, 2);
    Append(&file, 22050, 4);
    Append(&file, 22050 * 2 * channels, 4);
    Append(&file, 2 * channels, 2);
    Append(&file, 16, 2);
    Append(&file, "data");
    Append(&file, size, 4);
    for (const std::int16_t sample : samples) {
        Append(&file, static_cast<std::uint16_t>(sample), 2);
    }
    return file;
}

TEST(Wave, MonoIsDoubled) {
    const auto sound = films::ReadWave(WaveFile(1, {100, -200, 32767}));
    EXPECT_TRUE(sound.has_value());
    if (sound) {
        EXPECT_EQ(22050u, sound->rate);
        EXPECT_TRUE((sound->samples == std::vector<std::int16_t>{100, 100, -200, -200, 32767, 32767}));
    }
}

TEST(Wave, StereoAsItIs) {
    const auto sound = films::ReadWave(WaveFile(2, {1, 2, 3, 4}));
    EXPECT_TRUE(sound && (sound->samples == std::vector<std::int16_t>{1, 2, 3, 4}));
}

TEST(Wave, OtherFilesAreRefused) {
    EXPECT_FALSE(films::ReadWave({}));
    auto file = WaveFile(2, {1, 2});
    file[8] = 'X';
    EXPECT_FALSE(films::ReadWave(file));
    EXPECT_FALSE(films::ReadFilm(WaveFile(2, {1, 2})));
}

TEST(MapFile, AChunkStaysUntilItsLastReference) {
    struct {
        fileformats::ChunkHeader header;
        std::uint32_t value;
    } chunk{};
    chunk.header.key = fileformats::ChunkKey(5, 0);
    chunk.header.size = sizeof(chunk);
    chunk.value = 77;

    fileformats::CMapFile file(0);
    file.SetMemoryOnly();
    EXPECT_EQ(nullptr, file.GetChunk(5, 0));
    file.AddChunk(5, 0, &chunk.header);  // one reference
    const fileformats::ChunkHeader* const kept = file.GetChunk(5, 0);
    ASSERT_NE(nullptr, kept);
    EXPECT_NE(&chunk.header, kept);
    EXPECT_EQ(0, std::memcmp(&chunk, kept, sizeof(chunk)));
    EXPECT_TRUE(file.ReleaseChunk(5, 0));
    EXPECT_EQ(kept, file.GetChunk(5, 0));
    file.ReleaseChunk(5, 0);
    file.ReleaseChunk(5, 0);
    EXPECT_EQ(nullptr, file.GetChunk(5, 0));
    EXPECT_FALSE(file.ReleaseChunk(5, 0));
}

// A savegame of the test's own in the system's folder for temporary files.
class MapFileOnDisk : public testing::Test {
protected:
    static constexpr std::uint32_t kInvalidFile = 0x80070057;  // E_INVALIDARG
    static constexpr std::uint32_t kNotFound = 2;              // ERROR_FILE_NOT_FOUND

    MapFileOnDisk()
        : path_((std::filesystem::temp_directory_path() /
                 (std::string("s3re-") + testing::UnitTest::GetInstance()->current_test_info()->name() + ".sav"))
                    .string()) {}
    ~MapFileOnDisk() noexcept override { std::filesystem::remove(path_); }

    std::vector<std::uint8_t> Bytes() const {
        std::ifstream file(path_, std::ios::binary);
        return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    }
    void Replace(const std::vector<std::uint8_t>& bytes) const {
        std::ofstream file(path_, std::ios::binary | std::ios::trunc);
        file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    }
    void Write(std::initializer_list<std::uint8_t> data, std::uint32_t type, std::uint32_t subIndex) const {
        fileformats::CMapFile file(0);
        file.Open(&path_, fileformats::kOpenWrite);
        file.WriteChunkData(type, subIndex, static_cast<std::uint32_t>(data.size()), std::data(data));
        file.Close();
    }
    std::uint32_t ErrorOnOpening(std::uint32_t mode = fileformats::kOpenRead) const {
        fileformats::CMapFile file(0);
        file.Open(&path_, mode);
        return file.GetError();
    }

    std::string path_;
};

// Worked out by hand from the format (re/file_formats.md): the key starts as the type, 6, and becomes twice itself xor the
// byte before; the checksum is rotated left and mixed with the three words behind the file type.
TEST_F(MapFileOnDisk, ASavegameByteByByte) {
    Write({1, 2, 3, 4}, 6, 5);
    const std::vector<std::uint8_t> expected = {0x07, 0x0f, 0x0f, 0x37,   // the checksum
                                                11,   0,    0,    0,      // a savegame
                                                6,    0,    5,    0,      // the chunk's type and number
                                                12,   0,    0,    0,      // its size
                                                0x07, 0x0f, 0x1b, 0x37};  // 1 ^ 6, 2 ^ 0xd, 3 ^ 0x18, 4 ^ 0x33
    EXPECT_EQ(expected, Bytes());
}

TEST_F(MapFileOnDisk, ChunksAreReadBackInAnyOrder) {
    struct Chunk {
        fileformats::ChunkHeader header;
        std::uint8_t data[6];
    };
    const Chunk whole{{fileformats::ChunkKey(7, 0), 14}, {1, 2, 3, 4, 5, 6}};
    const Chunk head{{fileformats::ChunkKey(8, 0), 14}, {9, 8}};
    const std::uint8_t tail[] = {70, 60, 50, 40};
    const std::uint8_t row0[] = {11};
    const std::uint8_t row1[] = {22, 33};
    {
        fileformats::CMapFile file(0);
        file.Open(&path_, fileformats::kOpenWrite);
        file.WriteChunk(7, 0, &whole.header);
        file.WriteChunkWithTail(8, 0, &head.header, sizeof(tail), tail);
        file.WriteChunkData(3, 0, sizeof(row0), row0);
        file.WriteChunkData(3, 1, sizeof(row1), row1);
        EXPECT_EQ(0u, file.GetError());
    }  // (closed by its destructor)
    fileformats::CMapFile file(0);
    file.Open(&path_, fileformats::kOpenRead);
    ASSERT_EQ(0u, file.GetError());
    const auto expect = [&](std::uint32_t type, std::uint32_t number, const std::vector<std::uint8_t>& data) {
        const fileformats::ChunkHeader* const chunk = file.GetChunk(type, number);
        ASSERT_NE(nullptr, chunk) << type << ", " << number;
        ASSERT_EQ(sizeof(*chunk) + data.size(), chunk->size);
        const auto* const bytes = reinterpret_cast<const std::uint8_t*>(chunk + 1);
        EXPECT_EQ(data, std::vector<std::uint8_t>(bytes, bytes + data.size()));
        file.ReleaseChunk(type, number);
    };
    expect(3, 1, {22, 33});
    expect(8, 0, {9, 8, 70, 60, 50, 40});
    expect(3, 0, {11});
    expect(7, 0, {1, 2, 3, 4, 5, 6});
    EXPECT_EQ(nullptr, file.GetChunk(3, 2));
    EXPECT_EQ(nullptr, file.GetChunk(9, 0));
    EXPECT_EQ(0u, file.GetError());
}

TEST_F(MapFileOnDisk, ADamagedFileIsRefused) {
    Write({1, 2, 3, 4}, 6, 0);
    EXPECT_EQ(0u, ErrorOnOpening());
    const std::vector<std::uint8_t> good = Bytes();
    for (std::size_t k = 0; k < good.size(); ++k) {
        std::vector<std::uint8_t> damaged = good;
        damaged[k] ^= 0x10;
        Replace(damaged);
        EXPECT_EQ(kInvalidFile, ErrorOnOpening()) << "byte " << k;
    }
    // Some lists open files without looking at the checksum; the kind of file counts there too.
    std::vector<std::uint8_t> damaged = good;
    damaged[0] ^= 1;
    Replace(damaged);
    EXPECT_EQ(0u, ErrorOnOpening(fileformats::kOpenRead | fileformats::kOpenNoChecksum));
    damaged[4] = 12;
    Replace(damaged);
    EXPECT_EQ(kInvalidFile, ErrorOnOpening(fileformats::kOpenRead | fileformats::kOpenNoChecksum));
}

TEST_F(MapFileOnDisk, AMissingFileIsAnError) {
    fileformats::CMapFileStream stream(0);
    stream.Open(&path_, fileformats::kOpenRead);
    EXPECT_EQ(kNotFound, stream.error);
    std::uint32_t value = 0;
    EXPECT_EQ(-1, stream.Read(&value, 4));
    // The map file then finds no kind of file either, and that is the error that stays.
    EXPECT_EQ(kInvalidFile, ErrorOnOpening(fileformats::kOpenRead | fileformats::kOpenNoChecksum));
}

TEST_F(MapFileOnDisk, AChunkCutOffIsNotThere) {
    Write({1, 2, 3, 4}, 6, 0);
    std::vector<std::uint8_t> bytes = Bytes();
    bytes.pop_back();
    Replace(bytes);
    fileformats::CMapFile file(0);
    file.Open(&path_, fileformats::kOpenRead | fileformats::kOpenNoChecksum);
    EXPECT_EQ(nullptr, file.GetChunk(6, 0));
}

// Six places: a party of two, one of them a computer player, one of three, and a place nobody takes.
TEST(MapFile, TeamSetupCountsThePlacesOfEachParty) {
    fileformats::MapInfoChunk info{};
    info.key = fileformats::ChunkKey(1, 0);
    info.size = sizeof(info);
    info.slot_count = 6;
    constexpr std::uint8_t kPerson = 0;
    constexpr std::uint8_t kComputer = 2;
    const fileformats::TeamSetupSlot slots[] = {{0, kPerson}, {2, kPerson},      {0, kComputer},
                                                {2, kPerson}, {0xff, kComputer}, {2, kPerson}};
    std::vector<std::uint8_t> bytes(offsetof(fileformats::MapTeamSetupChunk, slots) + sizeof(slots));
    std::memcpy(bytes.data() + offsetof(fileformats::MapTeamSetupChunk, slots), slots, sizeof(slots));
    const fileformats::ChunkHeader header{fileformats::ChunkKey(3, 1), static_cast<std::uint32_t>(bytes.size())};
    std::memcpy(bytes.data(), &header, sizeof(header));

    fileformats::CMapFile file(0);
    file.SetMemoryOnly();
    file.AddChunk(1, 0, &info);
    file.AddChunk(3, 1, reinterpret_cast<const fileformats::ChunkHeader*>(bytes.data()));
    containers::Vector<int> parties;
    containers::Vector<int> computers;
    std::uint8_t hasComputer = 0;
    parties.Append(99);  // what was there before goes
    file.ReadPartySetup(1, parties, computers, &hasComputer);
    ASSERT_EQ(3u, parties.size());  // the empty parties behind the last one are left out
    ASSERT_EQ(3u, computers.size());
    EXPECT_EQ(2, parties[0]);
    EXPECT_EQ(0, parties[1]);
    EXPECT_EQ(3, parties[2]);
    EXPECT_EQ(1, computers[0]);
    EXPECT_EQ(0, computers[2]);
    EXPECT_EQ(1, hasComputer);
}

}  // namespace
}  // namespace s3re
