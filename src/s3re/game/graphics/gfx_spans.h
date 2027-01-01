#pragma once

// How a run of a sprite's or shadow's pixels is drawn into a 16-bit surface.

#include <array>
#include <cstdint>

namespace s3re::game {

// Which bits a pixel has after a shift to the right by 1 to 5, by which each of its colour channels is halved.
using ShadeMasks = std::array<std::uint16_t, 5>;
inline constexpr ShadeMasks kShadeMasks565 = {0x7bef, 0x39e7, 0x18e3, 0x0861, 0x0020};
inline constexpr ShadeMasks kShadeMasks555 = {0x3def, 0x1ce7, 0x0c63, 0x0421, 0x0000};

// Chooses the masks of the screen's pixel format.
void SetShadeMasks(const ShadeMasks& masks);

// A brightness: each colour channel scaled by some 32nds, which the original does by adding a pixel's half, quarter,
// eighth, 16th and 32nd part as needed, each of them rounded down.
class Shading {
public:
    explicit Shading(std::uint32_t thirtySeconds);

    std::uint16_t Of(std::uint16_t pixel) const;

    // Draws `count` pixels, two bytes each.
    void Draw(std::uint16_t* to, const std::uint8_t* from, std::int32_t count) const;

private:
    bool copy_;
    ShadeMasks parts_;  // all 0 for a part that isn't added
};

// The shading for a brightness of 0 to 255: one of 32 levels, the lowest black and the highest a copy.
Shading ShadingOf(std::uint32_t brightness);
// The same in 8 levels, for the dissolving rows of a building under construction.
Shading DissolvingShadingOf(std::uint32_t brightness);

// How shadows are drawn: by halving the brightness of what is on the surface (the default) or as a black checkerboard
// (a setting, probably for slow machines).
void SetDitheredShadows(bool dithered);

// Draws a run of a shadow; a checkerboard starts with black when `phase` is odd.
void DrawShadowSpan(std::uint16_t* pixels, std::int32_t count, std::int32_t phase);

}  // namespace s3re::game
