#pragma once

// What message_lines.cpp offers the other files.

#include "game/logic/logic_thread_layout.h"
#include "game/logic/message_line.h"

#include <cstdint>
#include <string>

namespace s3re::game {

void CLogicThread_ShowMessage(CLogicThread* self, std::u16string text, std::int32_t kind);
MessageLine* MessageLine_Assign(MessageLine* self, const MessageLine* x);

}  // namespace s3re::game
