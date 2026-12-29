#pragma once

// The configuration's registry code (g_config 0x7a7af0, struct GameConfig
// in game/globals.h; Dirk\ConsoleInit.cpp): the hooked functions of
// game_config_registry.cpp and what its tests (game_config_registry_tests.cpp)
// share with them.

#include "game/call.h"
#include "game/globals.h"

#include <cstdint>

namespace s3re::game::config_registry {

// The campaign progress values: 54-byte binary values (REG_BINARY), 53 of
// them coded, holding one bit per mission.
constexpr std::uint32_t kCampaignBufferBytes = 54;
constexpr std::uint32_t kCampaignCodedBytes = 53;
constexpr std::uint32_t kMissionsPerValue = 48;

void GameConfig_ReadSerial(GameConfig* self, void* edx);
void GameConfig_WriteSerial(GameConfig* self, void* edx);
void GameConfig_ReadCampaigns(GameConfig* self, void* edx);
void GameConfig_WriteSettings(GameConfig* self, void* edx);
void GameConfig_WriteCampaigns(GameConfig* self, void* edx);
// r20-part1 (console_config_read_settings.cpp).
void GameConfig_ReadSettings(GameConfig* self, void* edx);

}  // namespace s3re::game::config_registry
