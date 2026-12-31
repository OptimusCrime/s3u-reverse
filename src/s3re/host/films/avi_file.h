// The game's films and voices as files: AVI (one Indeo 5 stream, one PCM stream) and WAV.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace s3re::films {

// Sound at the file's rate: 16-bit, one frame is two samples (the same one twice for a mono file).
struct Sound {
    std::uint32_t rate = 0;
    std::vector<std::int16_t> samples;
};

struct Film {
    std::vector<std::uint8_t> file;
    // Where each picture's data is in the file, in order.
    struct Part {
        std::size_t offset;
        std::size_t size;
    };
    std::vector<Part> frames;
    std::uint32_t microsecondsPerFrame = 0;
    int width = 0;
    int height = 0;
    Sound sound;

    std::span<const std::uint8_t> Frame(std::size_t k) const {
        return {file.data() + frames[k].offset, frames[k].size};
    }
};

// Null when the file isn't one of these.
std::optional<Film> ReadFilm(std::vector<std::uint8_t> file);
std::optional<Sound> ReadWave(std::span<const std::uint8_t> file);

}  // namespace s3re::films
