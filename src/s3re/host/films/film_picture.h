// A film's picture as the screen takes it.
#pragma once

#include "host/films/indeo5.h"

#include <cstdint>
#include <vector>

namespace s3re::films {

// 16-bit pixels (5 bits red, 6 green, 5 blue), twice as wide and high as the picture.
void DrawDoubled(const Picture& picture, std::vector<std::uint16_t>& pixels);

}  // namespace s3re::films
