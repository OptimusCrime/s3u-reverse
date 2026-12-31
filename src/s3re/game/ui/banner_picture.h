#pragma once

// The lobby's banner as a picture in memory, read from its PNG file.

#include <cstdint>
#include <memory>
#include <vector>

namespace s3re::game {

struct BannerPicture {
    enum class Result {
        kRead,
        kNoFile,  // it isn't there, can't be opened or is empty
        kBroken,  // it is no PNG or a damaged one
    };

    Result Read(const char* path);
    Result Decode(const std::vector<std::uint8_t>& file);  // the file's bytes

    // The pixels of a row, four bytes each: red, green, blue, alpha.
    const std::uint8_t* Row(std::uint32_t y) const { return pixels.get() + std::size_t{y} * width * 4; }

    struct FreePixels {
        void operator()(std::uint8_t* pixels) const;
    };

    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::unique_ptr<std::uint8_t[], FreePixels> pixels;
};

}  // namespace s3re::game
