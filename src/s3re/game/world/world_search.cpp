// Small helpers of the world's searches.
//
// TileDistance: the distance between two tiles in steps on the game's map grid, where the diagonal (+1, +1) / (-1, -1) is a
// single step and (+1, -1) / (-1, +1) are two.
//
// Searches mark visited tiles by writing the current generation into Tile::search_mark, so starting a search is just
// "generation + 1" instead of clearing the whole map. When the 8-bit generation wraps to 0, every tile's mark is cleared and
// the generation restarts at 1.

#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// 0x4ff320: The number of steps between two tiles on the six-neighbour grid. Used whenever the game needs 'how far away
// is this', e.g. to pick the nearest settler or to check a work radius.
int TileDistance(int x0, int y0, int x1, int y1) {
    // Compared without the sign, as the original does: a place below zero lies behind the map's far edge, and its
    // distance can come out negative.
    const bool right = static_cast<std::uint32_t>(x0) < static_cast<std::uint32_t>(x1);
    const bool down = static_cast<std::uint32_t>(y0) < static_cast<std::uint32_t>(y1);
    const int dx = right ? x1 - x0 : x0 - x1;
    const int dy = down ? y1 - y0 : y0 - y1;
    if (right != down) {
        return dx + dy;
    }
    return static_cast<std::uint32_t>(dy) > static_cast<std::uint32_t>(dx) ? dy : dx;
}

S3RE_FUNCTION(0x004ff320, TileDistance);

// 0x4ff3f0: Searches over the map mark the tiles they have visited. Instead of clearing all marks before every search,
// the game uses a new mark number per search; this starts the next one, and only clears the marks when the number runs
// out.
void CGameData::NextSearchGeneration() {
    auto& generation = search_generation;
    draw_call_counter = 0;
    ++generation;
    if (generation != 0) {
        return;
    }
    // Wrapped around: forget all marks. mapSize is a signed int in the
    // original's loop conditions.
    const auto mapSize = static_cast<int>(map_size);
    for (int y = 0; y < mapSize; ++y) {
        for (int x = 0; x < mapSize; ++x) {
            tiles[x][y].search_mark = 0;
        }
    }
    generation = 1;
}

S3RE_METHOD(0x004ff3f0, CGameData::NextSearchGeneration);

}  // namespace s3re::game
