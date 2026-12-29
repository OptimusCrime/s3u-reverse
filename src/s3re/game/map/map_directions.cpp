// The six directions of the map grid and tile neighbours.
//
// Directions 0..5 go round the six neighbours of a tile; as (dx, dy):
//   0: (+1, 0)   1: (+1, +1)   2: (0, +1)   3: (-1, 0)   4: (-1, -1)   5: (0, -1)
// (consistent with TileDistance, where (+1, +1) is one step).
//
// NeighbourX (0x00503700) and NeighbourY (0x00503730): (coordinate,
// direction) -> the neighbour's coordinate. Any other direction leaves the
// coordinate unchanged. 32-bit arithmetic, no range checks.
// PreviousDirection (0x005038a0) and NextDirection (0x005038c0): turn by one
// direction with wrap-around (0 <-> 5); other values just -1 / +1.
// DirectionFromDelta (0x005037f0): (dx, dy) -> the direction 0..5 closest
// to that vector (signed 32-bit compares). The six sectors are split by the
// lines |dy| = 2|dx|-ish ratios exactly as in the original; see the code.
// All five: two or one stack arguments, callee pops (ret 8 / ret 4), ECX not
// used, the full EAX is the result.

#include "hooks.h"

#include <cstdint>

namespace s3re::game {

using NeighbourFn = std::uint32_t(__stdcall*)(std::uint32_t coordinate, std::uint32_t direction);
using TurnFn = std::uint32_t(__stdcall*)(std::uint32_t direction);

// Purpose: The map is a grid where every tile has six neighbours. Given a tile's x coordinate and one of
// the six directions, this returns the neighbour's x coordinate. Used everywhere settlers walk or
// the game looks around a tile.
std::uint32_t __stdcall NeighbourX(std::uint32_t x, std::uint32_t direction) {
    if (direction == 0 || direction == 1) {
        ++x;
    }
    if (direction == 3 || direction == 4) {
        --x;
    }
    return x;
}

// Purpose: The y counterpart of NeighbourX: the neighbour's y coordinate in one of the six directions.
std::uint32_t __stdcall NeighbourY(std::uint32_t y, std::uint32_t direction) {
    if (direction == 1 || direction == 2) {
        ++y;
    }
    if (direction == 4 || direction == 5) {
        --y;
    }
    return y;
}

// Purpose: Turns one step counter-clockwise among the six directions (wrapping around). Used when settlers
// turn or search around themselves.
std::uint32_t __stdcall PreviousDirection(std::uint32_t direction) {
    return direction == 0 ? 5 : direction - 1;
}

// Purpose: Turns one step clockwise among the six directions (wrapping around).
std::uint32_t __stdcall NextDirection(std::uint32_t direction) {
    return direction == 5 ? 0 : direction + 1;
}

// Purpose: Given how far apart two tiles are, picks which of the six directions points most closely from
// one to the other. Used to decide which way a settler should step towards a goal.
std::uint32_t __stdcall DirectionFromDelta(std::int32_t dx, std::int32_t dy) {
    // Comparisons are signed; negations and doublings wrap like the
    // original's 32-bit registers.
    auto neg = [](std::int32_t v) {
        return static_cast<std::int32_t>(0u - static_cast<std::uint32_t>(v));
    };
    auto twice = [](std::int32_t v) {
        return static_cast<std::int32_t>(static_cast<std::uint32_t>(v) * 2u);
    };
    if (dx > 0) {
        if (dy < 0) {
            return dx >= neg(dy) ? 0 : 5;  // setge, dec, and 5
        }
        if (dx > dy) {
            return twice(dy) >= dx ? 1 : 0;
        }
        return twice(dx) < dy ? 2 : 1;
    }
    const std::int32_t mx = neg(dx);
    if (dy > 0) {
        return mx > dy ? 3 : 2;
    }
    const std::int32_t my = neg(dy);
    if (mx > my) {
        return mx <= twice(my) ? 4 : 3;
    }
    return my > twice(mx) ? 5 : 4;
}

S3RE_HOOK(0x00503700, NeighbourX, decltype(&NeighbourX), Original_NeighbourX, NeighbourX);
S3RE_HOOK(0x00503730, NeighbourY, decltype(&NeighbourY), Original_NeighbourY, NeighbourY);
S3RE_HOOK(0x005038a0, PreviousDirection, decltype(&PreviousDirection), Original_PreviousDirection, PreviousDirection);
S3RE_HOOK(0x005038c0, NextDirection, decltype(&NextDirection), Original_NextDirection, NextDirection);
using DirectionFromDeltaFn = decltype(&DirectionFromDelta);
S3RE_HOOK(0x005037f0, DirectionFromDelta, DirectionFromDeltaFn, Original_DirectionFromDelta,
          DirectionFromDelta);

}  // namespace s3re::game
