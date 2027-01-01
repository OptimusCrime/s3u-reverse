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

S3RE_METHOD(0x00430980, MessageQueue::Pop);

// Takes the next dword out of a logic/network message queue (the caller reads it through the returned address).
std::uint32_t* MessageQueue::Pop() {
    Enter(this);
    const std::uint32_t index = read;
    read = (capacity - 1) & (index + 1);
    --count;
    Leave(this);
    return &buffer[index];
}

// Appends a message (a few dwords) to a logic/network message queue and, if asked, wakes the thread waiting for it.
void MessageQueue::Push(const void* data, std::int32_t count, std::uint32_t signal) {
    const auto* const dwords = static_cast<const std::uint32_t*>(data);
    Enter(this);
    if (this->count + count > static_cast<std::int32_t>(capacity)) {
        ThrowOverflow();
    }
    for (std::int32_t i = 0; i < count; ++i) {
        buffer[write] = dwords[i];
        write = (capacity - 1) & (write + 1);
    }
    this->count += count;
    if (peak > this->count) {
        // (the peak stays)
    } else {
        peak = this->count;
    }
    const auto signalByte = static_cast<std::uint8_t>(signal);
    if (signalByte != 0) {
        SetEventVerified(&event);
    }
    Leave(this);
}

S3RE_METHOD(0x00430ca0, MessageQueue::WaitForMessage);

// Blocks until a message queue holds something (the logic and network threads wait on their queues this way). Quirk
// kept: with throwOnTimeout clear it doesn't wait at all.
void MessageQueue::WaitForMessage(std::uint32_t timeout, bool throwOnTimeout) {
    if (count != 0 || !throwOnTimeout) {
        return;
    }
    while (count == 0) {
        Wait(timeout, throwOnTimeout);
    }
}

}  // namespace s3re::game
