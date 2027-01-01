// File formats: the scrambled chunks of maps and savegames, their checksum, sound files.

#include "game/fileformats/map_file.h"
#include "host/films/avi_file.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <initializer_list>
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
    EXPECT_EQ(1u, file.ReleaseChunk(5, 0));
    EXPECT_EQ(kept, file.GetChunk(5, 0));
    file.ReleaseChunk(5, 0);
    file.ReleaseChunk(5, 0);
    EXPECT_EQ(nullptr, file.GetChunk(5, 0));
    EXPECT_EQ(0u, file.ReleaseChunk(5, 0));
}

}  // namespace
}  // namespace s3re
