// The world object's (CGameData) destructors: its members own no memory.

#include "game/framework/thread_layout.h"
#include "game/call.h"
#include "game/world.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

S3RE_METHOD(0x004fce80, CGameData::~CGameData);

// 0x4fce80: Destructor of the world object (when a game ends).
CGameData::~CGameData() noexcept(false) = default;

}  // namespace s3re::game
