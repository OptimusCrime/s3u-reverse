#pragma once

// What ai_state.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

bool AI_LoadState(fileformats::CMapFile* file);
void AI_SaveState(fileformats::CMapFile* file);

}  // namespace s3re::game
