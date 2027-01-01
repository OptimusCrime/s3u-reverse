#pragma once

// The format of a sound's samples.

#include <cstdint>

namespace s3re::game::framework {

// WAVEFORMATEX as the game copies it (0x12 bytes, cbSize included).
#pragma pack(push, 1)
struct WaveFormat {
    std::uint16_t formatTag;  // 1 = PCM
    std::uint16_t channels;
    std::uint32_t samplesPerSec;
    std::uint32_t avgBytesPerSec;
    std::uint16_t blockAlign;
    std::uint16_t bitsPerSample;
    std::uint16_t extraSize;  // cbSize
};
#pragma pack(pop)
static_assert(sizeof(WaveFormat) == 0x12);

}  // namespace s3re::game::framework
