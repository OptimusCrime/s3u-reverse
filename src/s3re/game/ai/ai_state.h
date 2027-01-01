#pragma once

// What ai_state.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

bool AI_LoadGlobals(fileformats::CMapFile* file);
std::uint32_t AI_SaveGlobals(fileformats::CMapFile* file);

}  // namespace s3re::game
