#pragma once

// What the files of the computer players' soldiers share: the world's and their own records by number (unchecked, as in the
// original), a player's groups by player * 10 + group, and the log.

#include "game/ai/ai_layout.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/texts.h"
#include "msvc6/format.h"
#include "system/program.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::ai {

constexpr int kGroupSlots = 100;  // settlers per group
constexpr std::size_t kLogLineBytes = 256;

// Writes a line to the debug output.
template <typename... Args>
void LogDebugString(const GameText& format, Args... args) {
    char text[kLogLineBytes];
    msvc6::Sprintf(text, format.c_str(), args...);
    TellDebugger(text);
}

inline int Random() { return g_aiMapWorld->Random(); }

// A random number's low word, which the original logs.
inline int LoggedRandom() {
    const int draw = Random() & 0xffff;
    char text[kLogLineBytes];
    msvc6::Sprintf(text, texts::kRandom55.c_str(), draw);
    DebugLog(text);
    return draw;
}

inline const layout::Building& BuildingAt(int id) { return (&g_aiMapWorld.get()->buildings[0])[id]; }
inline const layout::Settler& SettlerAt(int id) { return (&g_aiMapWorld.get()->settlers[0])[id]; }

inline std::int32_t& ListLength(int index) { return (&g_aiMapWorld.get()->active_settler_counts[0][0])[index]; }
inline std::uint16_t Member(int index, int k) {
    return (&g_aiMapWorld.get()->active_settlers[0][0][0])[index * kGroupSlots + k];
}
inline std::uint16_t& GroupTargetBuilding(int index) { return (&g_aiCensus.get().group_target_buildings[0][0])[index]; }
inline std::uint32_t& AttackDelay(int index) { return (&g_aiArmyState.get().attack_delays[0][0])[index]; }
inline AiGroupTarget& GroupTarget(int index) { return (&g_aiGroupOrders.get().group_targets[0][0])[index]; }

// The soldiers of a player by the census, 0 if not playing.
inline int CensusSoldiers(int player) {
    if (g_aiMapWorld.get()->players[player].active == 0) {
        return 0;
    }
    int sum = 0;
    for (int kind = 0; kind < 9; ++kind) {
        sum += g_aiCensus.get().soldiers[player][kind];
    }
    return sum;
}

}  // namespace s3re::game::ai
