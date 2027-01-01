#pragma once

// The coding of the campaign progress in the registry (game_config_registry.cpp).

#include "game/call.h"
#include "game/globals.h"

#include <cstdint>

namespace s3re::game::config_registry {

// The campaign progress values: 54-byte binary values (REG_BINARY), 53 of
// them coded, holding one bit per mission.
constexpr std::uint32_t kCampaignBufferBytes = 54;
constexpr std::uint32_t kCampaignCodedBytes = 53;
constexpr std::uint32_t kMissionsPerValue = 48;

void GameConfig_ReadSettings(GameConfig* self);

}  // namespace s3re::game::config_registry
