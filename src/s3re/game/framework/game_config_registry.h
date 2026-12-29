#pragma once

// The configuration's registry code (g_config 0x7a7af0, struct GameConfig
// in game/globals.h; Dirk\ConsoleInit.cpp): the hooked functions of
// game_config_registry.cpp and what its tests (game_config_registry_tests.cpp)
// share with them.

#include "game/call.h"
#include "game/globals.h"

#include <cstdint>

namespace s3re::game::config_registry {

S3RE_CODE_CONSTANT std::uintptr_t kKeyConstruct = S3RE_CODE(0x00616430, Win32_CRegistryKey_Construct);    // Win32::CRegistryKey::CRegistryKey (verified)
S3RE_CODE_CONSTANT std::uintptr_t kKeyDestroy = S3RE_CODE(0x00616490, Win32_CRegistryKey_Destroy);      // ~CRegistryKey (verified)
S3RE_CODE_CONSTANT std::uintptr_t kKeyQueryValue = S3RE_CODE(0x00617810, Win32_CRegistryKey_QueryValue);   // CRegistryKey::QueryValue (verified)

// The campaign progress values: 54-byte binary values (REG_BINARY), 53 of
// them coded, holding one bit per mission.
constexpr std::uint32_t kCampaignBufferBytes = 54;
constexpr std::uint32_t kCampaignCodedBytes = 53;
constexpr std::uint32_t kMissionsPerValue = 48;

using ConfigFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx);

void __fastcall GameConfig_ReadSerial(GameConfig* self, void* edx);
void __fastcall GameConfig_WriteSerial(GameConfig* self, void* edx);
void __fastcall GameConfig_ReadCampaigns(GameConfig* self, void* edx);
void __fastcall GameConfig_WriteSettings(GameConfig* self, void* edx);
void __fastcall GameConfig_WriteCampaigns(GameConfig* self, void* edx);
// r20-part1 (console_config_read_settings.cpp).
void __fastcall GameConfig_ReadSettings(GameConfig* self, void* edx);
extern decltype(&GameConfig_ReadSerial) Original_GameConfig_ReadSerial;
extern decltype(&GameConfig_WriteSerial) Original_GameConfig_WriteSerial;
extern decltype(&GameConfig_ReadCampaigns) Original_GameConfig_ReadCampaigns;
extern decltype(&GameConfig_WriteSettings) Original_GameConfig_WriteSettings;
extern decltype(&GameConfig_WriteCampaigns) Original_GameConfig_WriteCampaigns;
extern decltype(&GameConfig_ReadSettings) Original_GameConfig_ReadSettings;

}  // namespace s3re::game::config_registry
