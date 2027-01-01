// Hands over the draw data that CLogicThread::PrepareDrawData filled.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/draw_data_slot.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <utility>

namespace s3re::game {

// Hands the draw data the logic thread just filled to the draw thread (swapping buffers with it) and wakes the draw
// thread up.
std::uint32_t CLogicThread::PublishDrawData() {
    draw_data = draw_slot->Exchange(std::move(draw_data));
    return draw_event->Set();
}

S3RE_METHOD(0x0051f0e0, CLogicThread::PublishDrawData);

}  // namespace s3re::game
