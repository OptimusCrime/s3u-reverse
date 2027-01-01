#pragma once

// What gfx_spans.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

void SelectBrightnessSpans(std::uint32_t brightness);
void SetShadowSpan(std::uint32_t halfMask16, std::uint32_t halfMask32, std::uint32_t mask18, std::uint32_t mask1c,
                   std::uint32_t method);

}  // namespace s3re::game
