// The logic thread's destructor.

#include "game/layout.h"
#include "game/framework/thread_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/call.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "game/graphics/draw_data_slot.h"
#include "game/ai/ai_layout.h"
#include "game/world.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>
#include <memory>

namespace s3re::game {

// (The timer and the world go with the members.)
CLogicThread::~CLogicThread() noexcept(false) = default;

}  // namespace s3re::game
