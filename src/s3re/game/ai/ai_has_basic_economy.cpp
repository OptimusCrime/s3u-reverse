#include "game/ai/ai_has_basic_economy.h"
#include "game/ai/ai_layout.h"
#include "game/globals.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

// 0x5720b0: Whether the computer player's current economy area already has its basic buildings (woodcutter, sawmill,
// small tower and the race's basics).
std::uint32_t AI_HasBasicEconomy() { return g_aiPlayerData->basic_economy; }

S3RE_FUNCTION(0x005720b0, AI_HasBasicEconomy);

}  // namespace s3re::game
