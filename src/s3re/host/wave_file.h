#pragma once

// The mix of our own DirectSound written to a WAV file as it is played, to look at it and to compare
// runs (S3RE_SOUND_DUMP=file.wav).

#include "host/sound_mixer.h"
#include "msvc6/system_c.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace s3re::host {

inline constexpr std::uint32_t kFrameBytes = 4;  // 16-bit stereo

class WaveFile {
public:
    // An empty path: no file.
    explicit WaveFile(const char* path) {
        file_ = path[0] != '\0' ? system_c::OpenFile(path, "wb") : nullptr;
        WriteHeader();
    }
    ~WaveFile() {
        if (file_ != nullptr) {
            std::fseek(file_, 0, SEEK_SET);
            WriteHeader();
            std::fclose(file_);
        }
    }
    WaveFile(const WaveFile&) = delete;
    WaveFile& operator=(const WaveFile&) = delete;

    void Add(const std::int16_t* samples, std::size_t frames) {
        if (file_ != nullptr) {
            std::fwrite(samples, kFrameBytes, frames, file_);
            bytes_ += static_cast<std::uint32_t>(frames * kFrameBytes);
        }
    }

private:
    void WriteHeader() {
        if (file_ == nullptr) {
            return;
        }
        const std::uint32_t header[11] = {0x46464952, 36 + bytes_, 0x45564157, 0x20746d66,
                                          16,         0x00020001,  kMixRate,   kMixRate * kFrameBytes,
                                          0x00100004, 0x61746164,  bytes_};
        std::fwrite(header, sizeof(header), 1, file_);
    }

    std::FILE* file_ = nullptr;
    std::uint32_t bytes_ = 0;
};

}  // namespace s3re::host
