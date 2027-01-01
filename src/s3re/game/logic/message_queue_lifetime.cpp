// The message queue's constructor and destructor.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "game/framework/thread_layout.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Builds a message queue (the ring of command dwords between the logic and network threads) with its event and lock.
MessageQueue::MessageQueue(std::uint32_t capacity_)
    : CWin32Waitable(nullptr, 0), buffer(capacity_), capacity(capacity_), read(0), write(0), count(0), peak(0) {
    event.Create(nullptr, 0, 0, nullptr);
    Set(event.GetHandle(), 0);
}

MessageQueue::~MessageQueue() noexcept(false) { DebugLog(texts::kQueueMaxQueued, peak); }

S3RE_METHOD(0x00430780, MessageQueue::MessageQueue);

}  // namespace s3re::game
