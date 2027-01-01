// How many other thieves want the same pile. world->pile_claims holds the piles thieves have picked (ThiefChoosePile); the
// logic thread clears one entry per step, so a claim expires after 128 steps.

#include "game/replacements.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <iterator>

namespace s3re::game {

// 0x510800: Counts how many other thieves have recently picked a pile, so a thief (job ThiefChoosePile) does not head
// for a pile that others will already empty.
std::uint32_t CGameData::CountOtherPileClaims(std::uint32_t settler, std::uint32_t pile) {
    const auto pile16 = static_cast<std::uint16_t>(pile);
    const auto settler16 = static_cast<std::uint16_t>(settler);
    std::uint32_t count = 0;
    for (const auto& entry : pile_claims) {
        if (entry.pile == pile16 && entry.settler != settler16) {
            ++count;
        }
    }
    return count;
}

S3RE_METHOD(0x00510800, CGameData::CountOtherPileClaims);

}  // namespace s3re::game
