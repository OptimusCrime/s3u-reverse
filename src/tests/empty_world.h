#pragma once

#include "game/world.h"

#include <cstdlib>
#include <memory>

namespace s3re::game {

struct FreeWorld {
    void operator()(void* block) const { std::free(block); }
};
using World = std::unique_ptr<CGameData, FreeWorld>;

// A world of zeros (22 MB): enough for functions that only read and write its fields.
inline World EmptyWorld() { return World(static_cast<CGameData*>(std::calloc(1, sizeof(CGameData)))); }

}  // namespace s3re::game
