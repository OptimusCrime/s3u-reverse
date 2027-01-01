// The waits of a waitable that let window messages through. The first of them gives it a bag with itself in it.

#include "game/framework/win32_errors.h"
#include "game/framework/win32_waitable_bag.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "game/call.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include <memory>

namespace s3re::game {

namespace {

using framework::CWaitableBag;

}  // namespace

namespace {

using framework::CWin32Waitable;

// The waitable's bag, made the first time.
void EnsureBag(CWin32Waitable* self) {
    if (self->bag != nullptr) {
        return;
    }
    self->bag = std::make_unique<CWaitableBag>();
    self->bag->Append(self);
}

}  // namespace

// Waits for the waitable (an event, a timer, a thread) while still handing window messages to the given message queue.
framework::CWin32Waitable* framework::CWin32Waitable::WaitForDispatchingMessages(CMessageQueue* queue,
                                                                                 std::uint32_t timeout,
                                                                                 std::uint32_t wakeMask) {
    EnsureBag(this);
    return Win32_CWin32WaitableBag_WaitForDispatchingMessages(bag.get(), queue, timeout, wakeMask);
}

// Waits until either the waitable is signalled or a window message arrives; tells which (1: a message).
std::uint32_t framework::CWin32Waitable::MsgWaitFor(std::uint32_t timeout, std::uint32_t wakeMask) {
    EnsureBag(this);
    return Win32_CWin32WaitableBag_MsgWaitFor(bag.get(), timeout, wakeMask) == nullptr ? 1u : 0u;
}

S3RE_METHOD(0x0060c2c0, framework::CWin32Waitable::WaitForDispatchingMessages);
S3RE_METHOD(0x0060c3e0, framework::CWin32Waitable::MsgWaitFor);

}  // namespace s3re::game
