#pragma once

// MessageQueue::Pop (0x00430980) and Push (0x004309c0), implemented in
// message_queue.cpp. The command recorder goes around Push
// (tooling/replay/command_log.cpp).

#include "game/class_types.h"
#include "game/logic/logic_thread_layout.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t* MessageQueue_Pop(MessageQueue* self);
void MessageQueue_Push(MessageQueue* self, const void* dwords, std::int32_t count, std::uint32_t signal);

}  // namespace s3re::game
