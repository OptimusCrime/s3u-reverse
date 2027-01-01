#pragma once

// The player's ten selection groups (not in the world): the number of settlers and a list of up to 100 settler numbers
// each.

#include "game/globals.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

struct SettlerGroups {
    static constexpr std::size_t kGroups = 10;
    static constexpr std::size_t kWords = 100;

    std::uint16_t counts[kGroups];         // 0x7ad620
    std::uint16_t lists[kGroups][kWords];  // 0x7ad634
};
static_assert(sizeof(SettlerGroups) == 0x7e4);  // 0x7ad620
static_assert(offsetof(SettlerGroups, lists) == 0x14);

// g_settlerGroups (game/globals.h).
inline SettlerGroups& GlobalSettlerGroups() { return g_settlerGroups; }

// The number of settlers in a group; -1 is "no group" and has none.
inline std::uint16_t SettlersInGroup(std::int32_t group) {
    return group < 0 ? std::uint16_t{0} : GlobalSettlerGroups().counts[group];
}

}  // namespace s3re::game
