// CLogicThread::PublishDrawData (0x0051f0e0; Volker\LogicDraw.cpp): ()
//   thiscall; the end of PrepareDrawData 0x51f110 (which returns its EAX).
//   Exchanges the filled draw-data buffer (+0x3d0) into the shared slot
//   (*(+0x3cc), InterlockedExchange through S3.EXE's import), keeps the
//   buffer that was there as the next one to fill, and sets the draw event
//   (+0x3d4, Win32::CEvent::Set 0x42cf80); EAX is Set's.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/draw_data_slot.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CEvent_Set(framework::CEvent* self, void*);  // framework/win32_synchronize.cpp

namespace {

constexpr std::uintptr_t kEventSet = 0x0042cf80;  // Win32::CEvent::Set (thiscall)

}  // namespace

// Purpose: Hands the draw data the logic thread just filled to the draw
// thread (swapping buffers with it) and wakes the draw thread up.
std::uint32_t __fastcall CLogicThread_PublishDrawData(CLogicThread* self, void*) {
    self->draw_data = ExchangeDrawData(static_cast<DrawDataView**>(self->draw_slot), self->draw_data);
    return self->draw_event->Set();
}

using PublishFn = decltype(&CLogicThread_PublishDrawData);
S3RE_HOOK(0x0051f0e0, CLogicThread_PublishDrawData, PublishFn, Original_CLogicThread_PublishDrawData,
          CLogicThread_PublishDrawData);

}  // namespace s3re::game
