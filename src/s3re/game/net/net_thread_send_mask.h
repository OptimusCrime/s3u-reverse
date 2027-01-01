#pragma once

#include "game/class_types.h"
#include "game/net/net_thread_layout.h"

namespace s3re::game {

void CNetThread_SendToPlayerMask(net::NetThread* self, const net::NetMessageHead* message);

}  // namespace s3re::game
