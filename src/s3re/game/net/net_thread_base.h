#pragma once

// What net_thread_base.cpp offers the other files.

#include "game/class_types.h"
#include "game/net/net_thread_layout.h"

#include <cstdint>

namespace s3re::game {

void CNetThreadBase_SetConnections(net::NetThreadBase* self, net::NetSession* session, MessageQueue* toNetQueue,
                                   MessageQueue* fromNetQueue, std::uint32_t gameCounter);

}  // namespace s3re::game
