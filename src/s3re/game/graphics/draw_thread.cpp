// Menus::CDrawThread (Dirk\dialog.cpp): the draw thread's small helpers.
//
// CDrawThread::SignalFrameDone (0x0042c810): thiscall (): Win32::CEvent::Set
//   (0x42cf80) on the event at +0x64 (mov ecx, [ecx+0x64]; jmp Set): tells
//   the logic thread that the draw data was taken. EAX = Set's.

#include "game/graphics/draw_thread_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "msvc6/virtual_class.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

// Our replacements called here.

namespace {

using gfx::CDrawThread;

}  // namespace

S3RE_METHOD(0x0042c810, gfx::CDrawThread::SignalFrameDone);

// Purpose: tells the logic thread that the draw thread has taken the
// current draw data (so it may fill the next one).
void gfx::CDrawThread::SignalFrameDone() {
    frame_done->Set();
}

}  // namespace s3re::game
