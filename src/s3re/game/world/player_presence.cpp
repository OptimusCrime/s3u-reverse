// Coarse map of which teams are present where: blocks of 16 x 16 tiles with one byte per team (Player::team), non-zero where
// it is present. warmap_max_player is the highest index the scans look at.

#include "game/replacements.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

// warmap_a[bx][by]: 48 blocks per row of 0x300 tiles.
static_assert(sizeof(CGameData::warmap_a[0]) == 960);

}  // namespace

// 0x510650: Whether any other player is present near a tile, using a coarse map of who is where. Probably used for
// military or territory decisions.
std::uint32_t CGameData::IsOtherPlayerNear(std::uint32_t x, std::uint32_t y, std::uint32_t radius,
                                           std::uint32_t player) {
    if (!this->IsOnMap(x, y)) {
        return 0;
    }
    const std::uint32_t size = map_size;
    const std::uint32_t x0 = x >= radius ? x - radius : 0;
    const std::uint32_t x1 = x < size - radius ? x + radius : size - 1;
    const std::uint32_t y0 = y >= radius ? y - radius : 0;
    const std::uint32_t y1 = y < size - radius ? y + radius : size - 1;
    const auto own = static_cast<std::uint32_t>(players[player].team);
    // The original walks the blocks with y outermost and checks for a find
    // before each block; the scan has no side effects, so any order gives
    // the same answer.
    for (std::uint32_t by = y0 >> 4; by <= y1 >> 4; ++by) {
        for (std::uint32_t bx = x0 >> 4; bx <= x1 >> 4; ++bx) {
            // index runs up to warmap_max_player, which may lie past the block's 20 bytes.
            const std::uint8_t* block = warmap_a[bx][by].player;
            for (std::uint32_t index = 0; index <= warmap_max_player; ++index) {
                if (index != own && block[index] != 0) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

S3RE_METHOD(0x00510650, CGameData::IsOtherPlayerNear);

}  // namespace s3re::game
