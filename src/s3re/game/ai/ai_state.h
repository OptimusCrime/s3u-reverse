#pragma once

// What ai_state.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t AI_LoadGlobals(ai::ComputerPlayer* self, fileformats::CMapFile* file);
std::uint32_t AI_SaveGlobals(ai::ComputerPlayer* self, fileformats::CMapFile* file);

}  // namespace s3re::game
