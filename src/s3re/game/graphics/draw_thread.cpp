#include "game/graphics/draw_thread_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "msvc6/virtual_class.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

S3RE_METHOD(0x0042c810, gfx::CDrawThread::SignalFrameDone);

// Tells the logic thread that the draw thread has taken the current draw data (so it may fill the next one).
void gfx::CDrawThread::SignalFrameDone() { frame_done->Set(); }

}  // namespace s3re::game
