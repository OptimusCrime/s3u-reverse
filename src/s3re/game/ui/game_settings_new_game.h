#pragma once

// GameSettings::NewGame 0x431ab0 (game_settings_new_game.cpp) and the GUID
// helper it shares with GameSettings::LoadSaveGame (game_settings_load.cpp).
// The --random-map tooling (tooling/random_map_start.cpp) installs the hook
// on NewGame (S3RE_HOOK_ALWAYS) and calls GameSettings_NewGame from it.

#include "game/ui/game_settings_layout.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <cstdint>

namespace s3re::game {

// A new GUID for the game (+0xb0, CoCreateGuid through S3.EXE's import); a
// failure calls CoCreateGuid again and throws its result through
// Win32::ThrowHResult ("error check", GameParams.cpp, `line`) with a copy of
// "" as the message (NewGame line 171, LoadSaveGame line 495).
void CreateGameGuid(GameSettings* self, std::uint32_t line);

// thiscall, 13 stack arguments (ret 0x34); the arguments in
// game_settings_new_game.cpp and re/game_setup.md.
void __fastcall GameSettings_NewGame(GameSettings* self, void* edx, std::uint32_t multiplayer, std::uint32_t option2a,
                                     std::uint32_t byClan, watcom::VectorBase* playersPerParty,
                                     watcom::VectorBase* computersPerParty, fileformats::CMapFile* mapFile,
                                     const msvc6::String* mapName, std::int32_t setupIndex,
                                     std::uint32_t startGoods, std::uint32_t valueC8, std::uint32_t randomRaceAmazons,
                                     std::uint32_t goodsObjective, std::uint32_t ngoTimeout);

}  // namespace s3re::game
