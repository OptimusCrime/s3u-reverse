// The ring buffer of dwords between the logic thread and the network thread (re/commands_lockstep.md).

#include "game/framework/win32_throwers.h"
#include "game/strings.h"
#include "game/logic/event_queue_overflow.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/logic/message_queue.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/program.h"
#include "system/threads.h"
#include "msvc6/virtual_class.h"
#include "system/compiler.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kLineSetEvent = 271;  // Win32\synchronize.ipp

void Enter(MessageQueue* queue) { queue->lock.Enter(); }

void Leave(MessageQueue* queue) { queue->lock.Leave(); }

[[noreturn]] void ThrowOverflow() { throw new CEventQueueOverflow(texts::kEmpty.c_str()); }

void SetEventVerified(const framework::CEvent* event) {
    if (RaiseSignal(event->handle) != 0) {
        return;
    }
    std::string location;
    std::string fromText;
    const char* empty = texts::kEmpty.c_str();
    fromText = empty;
    location = fromText;
    const std::uint32_t error = LastSystemError();
    Win32_ThrowWin32Error(texts::kVerifySetEvent.c_str(), texts::kSynchronizeIpp.c_str(), kLineSetEvent, error,
                          &location);
}

}  // namespace

S3RE_FUNCTION(0x00430980, MessageQueue_Pop);

// Takes the next dword out of a logic/network message queue (the caller reads it through the returned address).
std::uint32_t* MessageQueue_Pop(MessageQueue* self) {
    Enter(self);
    const std::uint32_t index = self->read;
    self->read = (self->capacity - 1) & (index + 1);
    --self->count;
    Leave(self);
    return &self->buffer[index];
}

// Appends a message (a few dwords) to a logic/network message queue and, if asked, wakes the thread waiting for it.
void MessageQueue_Push(MessageQueue* self, const void* data, std::int32_t count, std::uint32_t signal) {
    const auto* const dwords = static_cast<const std::uint32_t*>(data);
    Enter(self);
    if (self->count + count > static_cast<std::int32_t>(self->capacity)) {
        ThrowOverflow();
    }
    for (std::int32_t i = 0; i < count; ++i) {
        self->buffer[self->write] = dwords[i];
        self->write = (self->capacity - 1) & (self->write + 1);
    }
    self->count += count;
    if (self->peak > self->count) {
        // (the peak stays)
    } else {
        self->peak = self->count;
    }
    const auto signalByte = static_cast<std::uint8_t>(signal);
    if (signalByte != 0) {
        SetEventVerified(&self->event);
    }
    Leave(self);
}

S3RE_METHOD(0x00430ca0, MessageQueue::WaitForMessage);

// Blocks until a message queue holds something (the logic and network threads wait on their queues this way). Quirk
// kept: with throwOnTimeout clear it doesn't wait at all.
std::int32_t MessageQueue::WaitForMessage(std::uint32_t timeout, std::uint32_t throwOnTimeout) {
    if (count != 0 || static_cast<std::uint8_t>(throwOnTimeout) == 0) {
        return count;
    }
    while (count == 0) {
        Wait(timeout, throwOnTimeout);
    }
    return count;
}

}  // namespace s3re::game
