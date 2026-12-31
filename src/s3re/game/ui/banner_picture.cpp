// Reads the lobby's banner (Banner\Banner.png) with stb_image. The original has PaintLib (CPNGDecoder::DoDecode
// 0x5a4680) with libpng 1.0.2 and zlib 1.1.3 for it. The colours are the same for every kind of PNG: 16 bits are cut to
// their upper 8, grey of fewer bits is spread to 0..255, transparency doesn't change a colour.
//
// stb_image is given only the chunks that make the picture, with their checksums compared, which it doesn't do itself:
// libpng refuses a file with a damaged chunk of these, and passes over the others.

#include "game/ui/banner_picture.h"

#include "system/c_library.h"

#include <array>
#include <cstddef>
#include <cstring>
#include <optional>
#include <vector>

#include <stb_image.h>

namespace s3re::game {
namespace {

constexpr std::array<std::uint8_t, 8> kSignature = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
constexpr std::size_t kNumberBytes = 4;
constexpr std::size_t kChunkFrame = 3 * kNumberBytes;  // length, name, (data,) checksum
constexpr std::uint8_t kOptionalChunk = 0x20;          // in the name's first letter: a small one
constexpr int kColourBytes = 4;                        // red, green, blue, alpha

// PNG's checksum (CRC-32).
std::uint32_t Checksum(const std::uint8_t* data, std::size_t size) {
    std::uint32_t sum = 0xffffffff;
    for (std::size_t i = 0; i < size; ++i) {
        sum ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            sum = (sum & 1) != 0 ? 0xedb88320 ^ sum >> 1 : sum >> 1;
        }
    }
    return ~sum;
}

std::uint32_t BigEndian(const std::uint8_t* bytes) {
    return std::uint32_t{bytes[0]} << 24 | std::uint32_t{bytes[1]} << 16 | std::uint32_t{bytes[2]} << 8 | bytes[3];
}

// The file with only the chunks that make the picture; nothing if one of them is damaged or the end is missing.
std::optional<std::vector<std::uint8_t>> PictureChunks(const std::vector<std::uint8_t>& file) {
    if (file.size() < kSignature.size() || std::memcmp(file.data(), kSignature.data(), kSignature.size()) != 0) {
        return std::nullopt;
    }
    std::vector<std::uint8_t> kept(kSignature.begin(), kSignature.end());
    std::size_t at = kSignature.size();
    while (file.size() - at >= kChunkFrame) {
        const std::uint8_t* const chunk = file.data() + at;
        const std::uint8_t* const name = chunk + kNumberBytes;
        const std::size_t length = BigEndian(chunk);
        if (length > file.size() - at - kChunkFrame) {
            return std::nullopt;
        }
        const std::size_t whole = kChunkFrame + length;
        at += whole;
        if ((name[0] & kOptionalChunk) != 0) {
            continue;
        }
        if (Checksum(name, kNumberBytes + length) != BigEndian(name + kNumberBytes + length)) {
            return std::nullopt;
        }
        kept.insert(kept.end(), chunk, chunk + whole);
        if (std::memcmp(name, "IEND", kNumberBytes) == 0) {
            return kept;
        }
    }
    return std::nullopt;
}

}  // namespace

void BannerPicture::FreePixels::operator()(std::uint8_t* pixels) const { stbi_image_free(pixels); }

BannerPicture::Result BannerPicture::Read(const char* path) { return Decode(ReadWholeFile(path)); }

BannerPicture::Result BannerPicture::Decode(const std::vector<std::uint8_t>& file) {
    if (file.empty()) {
        return Result::kNoFile;
    }
    const auto chunks = PictureChunks(file);
    if (!chunks) {
        return Result::kBroken;
    }
    int columns = 0;
    int rows = 0;
    pixels.reset(stbi_load_from_memory(chunks->data(), static_cast<int>(chunks->size()), &columns, &rows, nullptr,
                                       kColourBytes));
    if (pixels == nullptr) {
        return Result::kBroken;
    }
    width = static_cast<std::uint32_t>(columns);
    height = static_cast<std::uint32_t>(rows);
    return Result::kRead;
}

}  // namespace s3re::game
