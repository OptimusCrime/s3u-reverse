#pragma once

// What net_thread_tick_message.cpp offers the other files.

#include "game/class_types.h"
#include "game/net/net_thread_layout.h"

namespace s3re::game {

void CNetThread_OnLogicCurrentStep(net::NetThread* self, const net::TickMessage* message);

}  // namespace s3re::game
