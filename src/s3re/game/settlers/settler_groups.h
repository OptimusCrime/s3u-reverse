#pragma once

// The ten settler groups in S3.EXE's data (not in the world): uint16 counts
// at 0x7ad620 and lists of 100 settler numbers each at 0x7ad634 (probably
// the player's selection groups). Used by CGameData::RemoveSettlerFromLists
// (settler_queries.cpp) and CLogicThread::RemoveSettlerFromGroups
// (logic_helpers.cpp).

#include "game/globals.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

struct SettlerGroups {
    static constexpr std::size_t kGroups = 10;
    static constexpr std::size_t kWords = 100;

    std::uint16_t counts[kGroups];        // 0x7ad620
    std::uint16_t lists[kGroups][kWords];  // 0x7ad634
};
static_assert(sizeof(SettlerGroups) == 0x7e4);  // 0x7ad620..0x7ade04
static_assert(offsetof(SettlerGroups, lists) == 0x14);

// g_settlerGroups (game/globals.h).
inline SettlerGroups& GlobalSettlerGroups() {
    return g_settlerGroups;
}

// The number of settlers in a group; -1 is "no group" and has none. The
// original doesn't check: it reads the word before the counts, the high half
// of the last g_settlerGroupChanged flag (0 or 1), which is always 0.
inline std::uint16_t SettlersInGroup(std::int32_t group) {
    return group < 0 ? std::uint16_t{0} : GlobalSettlerGroups().counts[group];
}

}  // namespace s3re::game
