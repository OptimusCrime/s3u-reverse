// Small helpers of the world's searches.
//
// TileDistance (0x004ff320): distance between two tiles in steps on the
// game's map grid, where the diagonal (+1, +1) / (-1, -1) is a single step
// and (+1, -1) / (-1, +1) are two. All four arguments are compared and
// subtracted as unsigned 32-bit values (callers pass valid coordinates).
// __stdcall-compatible: four stack arguments, ret 0x10, ECX not used.
//
//   x0 <  x1, y0 <  y1:  max(x1 - x0, y1 - y0)
//   x0 <  x1, y0 >= y1:  (x1 - x0) + (y0 - y1)
//   x0 >= x1, y0 <  y1:  (x0 - x1) + (y1 - y0)
//   x0 >= x1, y0 >= y1:  max(x0 - x1, y0 - y1)
//
// CGameData::NextSearchGeneration (0x004ff3f0): searches mark visited tiles
// by writing the current generation into tile byte 15 (counted from a tile
// base of 0x67440; Tile::search_mark at the real base), so starting a search
// is just "generation + 1" instead of clearing the whole map. When the 8-bit
// generation wraps to 0, every tile's mark is cleared and the generation
// restarts at 1. Also resets the byte after the generation (a counter that
// CLogicThread::PrepareDrawData increments). thiscall (ECX = world), no
// arguments, plain ret; callers don't use EAX.

#include "game/world.h"
#include "hooks.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Purpose: The number of steps between two tiles on the six-neighbour grid. Used whenever the game needs
// 'how far away is this', e.g. to pick the nearest settler or to check a work radius.
std::uint32_t __stdcall TileDistance(std::uint32_t x0, std::uint32_t y0, std::uint32_t x1,
                                     std::uint32_t y1) {
    if (x0 < x1) {
        const std::uint32_t dx = x1 - x0;
        if (y0 < y1) {
            const std::uint32_t dy = y1 - y0;
            return dy > dx ? dy : dx;
        }
        return dx + (y0 - y1);
    }
    const std::uint32_t dx = x0 - x1;
    if (y0 < y1) {
        return dx + (y1 - y0);
    }
    const std::uint32_t dy = y0 - y1;
    return dy > dx ? dy : dx;
}

using TileDistanceFn = decltype(&TileDistance);
S3RE_HOOK(0x004ff320, TileDistance, TileDistanceFn, Original_TileDistance, TileDistance);

// Purpose: Searches over the map mark the tiles they have visited. Instead of clearing all marks before
// every search, the game uses a new mark number per search; this starts the next one, and only
// clears the marks when the number runs out.
void __fastcall CGameData_NextSearchGeneration(CGameData* world, void* /*edx*/) {
    auto& generation = world->search_generation;
    world->draw_call_counter = 0;
    ++generation;
    if (generation != 0) {
        return;
    }
    // Wrapped around: forget all marks. mapSize is a signed int in the
    // original's loop conditions.
    const auto mapSize = static_cast<std::int32_t>(world->map_size);
    for (std::int32_t y = 0; y < mapSize; ++y) {
        for (std::int32_t x = 0; x < mapSize; ++x) {
            world->tiles[x][y].search_mark = 0;
        }
    }
    generation = 1;
}

using NextSearchGenerationFn = decltype(&CGameData_NextSearchGeneration);
S3RE_HOOK(0x004ff3f0, CGameData_NextSearchGeneration, NextSearchGenerationFn,
          Original_CGameData_NextSearchGeneration, CGameData_NextSearchGeneration);

}  // namespace s3re::game
