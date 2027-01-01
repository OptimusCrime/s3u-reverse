#include "game/graphics/gfx_spans.h"

#include <algorithm>
#include <cstddef>
#include <cstring>

namespace s3re::game {

namespace {

ShadeMasks g_masks = kShadeMasks565;
bool g_ditheredShadows = false;

constexpr std::uint32_t kWhole = 32;

}  // namespace

void SetShadeMasks(const ShadeMasks& masks) { g_masks = masks; }

Shading::Shading(std::uint32_t thirtySeconds) : copy_(thirtySeconds == kWhole), parts_{} {
    for (std::size_t i = 0; i < parts_.size(); ++i) {
        if ((thirtySeconds & (16u >> i)) != 0) {
            parts_[i] = g_masks[i];
        }
    }
}

std::uint16_t Shading::Of(std::uint16_t pixel) const {
    if (copy_) {
        return pixel;
    }
    std::uint32_t sum = 0;
    for (std::size_t i = 0; i < parts_.size(); ++i) {
        sum += (pixel >> (i + 1)) & parts_[i];
    }
    return static_cast<std::uint16_t>(sum);
}

void Shading::Draw(std::uint16_t* to, const std::uint8_t* from, std::int32_t count) const {
    if (copy_) {
        std::memcpy(to, from, static_cast<std::size_t>(count) * sizeof(*to));
        return;
    }
    for (std::int32_t i = 0; i < count; ++i) {
        std::uint16_t pixel;
        std::memcpy(&pixel, from + static_cast<std::size_t>(i) * sizeof(pixel), sizeof(pixel));
        to[i] = Of(pixel);
    }
}

Shading ShadingOf(std::uint32_t brightness) {
    const std::uint32_t level = brightness / 8;
    return Shading(level == 0 ? 0 : level + 1);
}

Shading DissolvingShadingOf(std::uint32_t brightness) {
    const std::uint32_t level = brightness / 32;
    return Shading(level == 0 ? 0 : (level + 1) * 4);
}

void SetDitheredShadows(bool dithered) { g_ditheredShadows = dithered; }

void DrawShadowSpan(std::uint16_t* pixels, std::int32_t count, std::int32_t phase) {
    if (g_ditheredShadows) {
        for (std::int32_t i = 0; i < count; ++i) {
            if (((phase + i) & 1) != 0) {
                pixels[i] = 0;
            }
        }
        return;
    }
    std::transform(pixels, pixels + count, pixels,
                   [](std::uint16_t pixel) { return static_cast<std::uint16_t>((pixel >> 1) & g_masks[0]); });
}

}  // namespace s3re::game
