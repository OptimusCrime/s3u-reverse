// Menus::CDrawThread (Dirk\dialog.cpp): the draw thread's small helpers.
//
// CDrawThread::SignalFrameDone (0x0042c810): thiscall (): Win32::CEvent::Set
//   (0x42cf80) on the event at +0x64 (mov ecx, [ecx+0x64]; jmp Set): tells
//   the logic thread that the draw data was taken. EAX = Set's.

#include "game/graphics/draw_thread_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "msvc6/virtual_class.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CEvent_Set(framework::CEvent* self, void*);  // framework/win32_synchronize.cpp

namespace {

constexpr std::uintptr_t kEventSet = 0x0042cf80;  // Win32::CEvent::Set (thiscall)

using gfx::CDrawThread;

}  // namespace

void __fastcall CDrawThread_SignalFrameDone(gfx::CDrawThread* self, void* edx);
using SignalFrameDoneFn = decltype(&CDrawThread_SignalFrameDone);

S3RE_HOOK(0x0042c810, CDrawThread_SignalFrameDone, decltype(&CDrawThread_SignalFrameDone), Original_CDrawThread_SignalFrameDone,
          CDrawThread_SignalFrameDone);

// Purpose: tells the logic thread that the draw thread has taken the
// current draw data (so it may fill the next one).
void __fastcall CDrawThread_SignalFrameDone(gfx::CDrawThread* self, void* /*edx*/) {
    self->frame_done->Set();
}

}  // namespace s3re::game
