// Small helpers of the settler and economy updates (UpdateSettlers,
// UpdateEconomy).
//
// CGameData::CountOtherPileClaims (0x00510800): (settler, pile) -> how many
//   of the 128 entries of world->pile_claims (world+0x1195dd4) have word 0
//   == pile and word 1 != settler (both compared as 16-bit values). The only
//   writer of that list is CGameData::AddPileClaim (0x510770; was
//   AddToRecentPositions), called once, by UpdateSettlers job
//   ThiefChoosePile (338, 0x152), as (settler, pile): it stores {pile,
//   settler} (layout::PileClaim). So the list holds the piles thieves have
//   picked (the logic thread clears one slot per step, so a claim expires
//   after 128 steps); the same job compares this count with the pile's
//   amount. ECX = world, ret 8, EAX = the count.
// thiscall. Name ours. (0x50e200 is economy.cpp's SetTowerSoldierAnimation.)

#include "game/replacements.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <iterator>

namespace s3re::game {

// Purpose: Counts how many other thieves have recently picked a pile, so a thief (job ThiefChoosePile)
// does not head for a pile that others will already empty.
std::uint32_t __fastcall CGameData_CountOtherPileClaims(CGameData* world, void*, std::uint32_t settler,
                                                        std::uint32_t pile) {
    const auto pile16 = static_cast<std::uint16_t>(pile);
    const auto settler16 = static_cast<std::uint16_t>(settler);
    std::uint32_t count = 0;
    for (const auto& entry : world->pile_claims) {
        if (entry.pile == pile16 && entry.settler != settler16) {
            ++count;
        }
    }
    return count;
}

using ClaimsFn = decltype(&CGameData_CountOtherPileClaims);
S3RE_HOOK(0x00510800, CGameData_CountOtherPileClaims, ClaimsFn, Original_CGameData_CountOtherPileClaims,
          CGameData_CountOtherPileClaims);

}  // namespace s3re::game
