// Coarse map of which players are present where.
//
// The map is divided into blocks of 16 x 16 tiles; block (bx, by) has a
// 20-byte record at world+0xde7448 + bx*960 + by*20 (48 blocks per row of
// 0x300 tiles) with one byte per player, non-zero where that player is
// present. The uint32 at world+0xde7444 is the highest player index the
// scans look at. Player records (0x148 bytes at world+0x11943dc): int32
// +0xc is the player's own index in these bytes (or a team index; see
// CGameData::FindPlayerByField0C).
//
// CGameData::IsOtherPlayerNear (0x00510650): (x, y, radius, player) -> 1 if
//   (x, y) is on the map (CGameData::IsOnMap) and some block overlapping
//   [x-radius, x+radius] x [y-radius, y+radius] (clamped to the map, unsigned
//   arithmetic: x - radius only if x >= radius, x + radius only if x <
//   mapSize - radius) has a non-zero byte for an index 0..max other than
//   the player's +0xc value; else 0. Callers 0x50e9f0 (twice). ret 0x10.
// thiscall (ECX = world).

#include "game/replacements.h"
#include "game/world.h"
#include "hooks.h"

#include <cstdint>

namespace s3re::game {

namespace {

// warmap_a[bx][by]: 48 blocks per row of 0x300 tiles.
static_assert(sizeof(CGameData::warmap_a[0]) == 960);

}  // namespace

// Purpose: Whether any other player is present near a tile, using a coarse map of who is where. Probably
// used for military or territory decisions.
std::uint32_t __fastcall CGameData_IsOtherPlayerNear(CGameData* world, void*, std::uint32_t x, std::uint32_t y,
                                                     std::uint32_t radius, std::uint32_t player) {
    if (!CGameData_IsOnMap(world, nullptr, x, y)) {
        return 0;
    }
    const std::uint32_t size = world->map_size;
    const std::uint32_t x0 = x >= radius ? x - radius : 0;
    const std::uint32_t x1 = x < size - radius ? x + radius : size - 1;
    const std::uint32_t y0 = y >= radius ? y - radius : 0;
    const std::uint32_t y1 = y < size - radius ? y + radius : size - 1;
    const auto own = static_cast<std::uint32_t>(world->players[player].team);
    // The original walks the blocks with y outermost and checks for a find
    // before each block; the scan has no side effects, so any order gives
    // the same answer.
    for (std::uint32_t by = y0 >> 4; by <= y1 >> 4; ++by) {
        for (std::uint32_t bx = x0 >> 4; bx <= x1 >> 4; ++bx) {
            // index runs up to warmap_max_player (re-read each step), which
            // may lie past the block's 20 bytes; the original reads on.
            const std::uint8_t* block = world->warmap_a[bx][by].player;
            for (std::uint32_t index = 0; index <= world->warmap_max_player; ++index) {
                if (index != own && block[index] != 0) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

using NearFn = decltype(&CGameData_IsOtherPlayerNear);
S3RE_HOOK(0x00510650, CGameData_IsOtherPlayerNear, NearFn, Original_CGameData_IsOtherPlayerNear,
          CGameData_IsOtherPlayerNear);

}  // namespace s3re::game
