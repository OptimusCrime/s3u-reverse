#pragma once

// Our CLogicThread::Step (0x53db30), logic_step.cpp; called by the tooling's
// wrapper in logic_thread.cpp.

#include "game/logic/logic_thread_layout.h"

namespace s3re::game {

void CLogicThread_Step_Impl(CLogicThread* self);

}  // namespace s3re::game
