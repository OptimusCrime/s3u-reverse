#pragma once

// The game's debug log (0x428720): its messages about unexpected states, in German or English. An empty function in the
// original's release build; ours writes the first few of each into s3re.log.

#include "game/global_access.h"

namespace s3re::game {

// printf's format and arguments; the formats are in game/texts.h.
void DebugLog(const char* format, ...);

template <typename... Args>
void DebugLog(const GameText& format, Args... args) {
    DebugLog(format.c_str(), args...);
}

}  // namespace s3re::game
