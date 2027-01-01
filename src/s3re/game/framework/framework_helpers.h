#pragma once

// What framework_helpers.cpp offers the other files.

#include "game/class_types.h"

namespace s3re::game {

void Lobby_FreeBlock_601250(framework::CMemoryBlock* block);
framework::CMemoryBlock* Lobby_CMemoryBlock_Construct(framework::CMemoryBlock* block);

}  // namespace s3re::game
