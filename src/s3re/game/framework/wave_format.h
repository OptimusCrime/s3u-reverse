#pragma once

// The format of a sound's samples.

#include <cstdint>

namespace s3re::game::framework {

// WAVEFORMATEX as the game copies it (0x12 bytes, cbSize included).
#pragma pack(push, 1)
struct WaveFormat {
    std::uint16_t formatTag;       // +0x00 1 = PCM
    std::uint16_t channels;        // +0x02
    std::uint32_t samplesPerSec;   // +0x04
    std::uint32_t avgBytesPerSec;  // +0x08
    std::uint16_t blockAlign;      // +0x0c
    std::uint16_t bitsPerSample;   // +0x0e
    std::uint16_t extraSize;       // +0x10 cbSize
};
#pragma pack(pop)
static_assert(sizeof(WaveFormat) == 0x12);

}  // namespace s3re::game::framework
