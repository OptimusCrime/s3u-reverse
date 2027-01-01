#include "game/framework/thread_layout.h"
#include "game/call.h"
#include "game/strings.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "game/logic/event_queue_overflow.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {}  // namespace

S3RE_METHOD(0x00430410, CEventQueueOverflow::CEventQueueOverflow);
S3RE_METHOD(0x00430560, CEventQueueOverflow::Describe);

// Constructor of the exception thrown when the message queue between the logic and the network thread overflows.
CEventQueueOverflow::CEventQueueOverflow(const std::string& text) : CRunTimeError(text) {}

// The text of the queue-overflow exception ("CEventQueueOverflow Die Queue ist voll at: <message>", "the queue is
// full"), for the error report.
std::string CEventQueueOverflow::Describe() { return texts::kEventQueueOverflowAt.c_str() + message; }

}  // namespace s3re::game
