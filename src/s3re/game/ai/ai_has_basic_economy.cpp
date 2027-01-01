// AI::HasBasicEconomy (0x005720b0; Rainer\compGlobs.cpp, wip/dialog-r11):
// () -> g_aiPlayerData->basic_economy (+0xc, set by AI::CheckBasicEconomy
// 0x5720c0). 9 bytes (mov eax,[0x7e2eb0]; mov eax,[eax+0xc]; ret), hooked
// through the nop padding after it. Caller: T_ECONOMY_AGENT::
// UpdateMaterialShortages 0x56aa60.

#include "game/ai/ai_has_basic_economy.h"
#include "game/ai/ai_layout.h"
#include "game/globals.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

// Purpose: Whether the computer player's current economy area already has
// its basic buildings (woodcutter, sawmill, small tower and the race's
// basics).
std::uint32_t AI_HasBasicEconomy() { return g_aiPlayerData->basic_economy; }

S3RE_FUNCTION(0x005720b0, AI_HasBasicEconomy);

}  // namespace s3re::game
