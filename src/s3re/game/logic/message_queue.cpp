// MessageQueue: the ring buffer of dwords between the logic thread and the
// network thread (logic_thread_layout.h; re/commands_lockstep.md). Both ends
// lock the queue's critical section (+0x2c, Win32::CCriticalSection).
//
// MessageQueue::Pop (0x00430980): thiscall (): under the lock the read index
//   moves on by one (wrapping with capacity - 1) and the count drops by one;
//   after the lock is left, EAX = buffer + the old read index (the address of
//   the dword taken; the caller reads it, so a message's dwords are popped
//   one by one).
// MessageQueue::Push (0x004309c0): thiscall (const dword* dwords, count,
//   bool signal) ret 0Ch: under the lock: when count + the queued dwords
//   exceed the capacity (signed), the queue overflows: `throw new
//   CEventQueueOverflow(string(""), 1)` (operator new 0x18 bytes, the
//   constructor 0x430410, _CxxThrowException with the throw info 0x66ed88;
//   a null object is thrown as null), and the lock stays entered. Otherwise
//   the dwords go into the ring (write index wrapping), the count grows, the
//   peak (+0x30) is the larger of it and the count (signed). With `signal`
//   (its low byte) the inlined Win32::CEvent::Set of the event (+0x28, its
//   handle at +8): SetEvent, and on failure VERIFY's
//   Win32::ThrowWin32Error("SetEvent (hHandle)", "Win32\synchronize.ipp",
//   271, GetLastError(), location). Then the lock is left. EAX is not used
//   by the callers.
//
// Strings of the throws: the overflow's text and VERIFY's location are ""
// (0x7a7868) built through temporaries, exactly as the original (no
// allocation; the bytes are only on the stack). The allocator bytes: the
// overflow's three strings get the low byte of the new object's address
// (the compiler reused the stack slot of the `signal` argument for it), the
// location strings the `signal` byte itself.

#include "game/logic/event_queue_overflow.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/logic/message_queue.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "system/program.h"
#include "system/threads.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_class.h"
#include "system/compiler.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
s3re::game::CEventQueueOverflow* __fastcall CEventQueueOverflow_Construct(s3re::game::CEventQueueOverflow* self, void*, const msvc6::String* msg, std::uint32_t mostDerived);  // logic/event_queue_overflow.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error, const msvc6::String* location);  // framework/win32_throwers.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kOverflowConstruct = 0x00430410;  // CEventQueueOverflow::CEventQueueOverflow
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;

constexpr std::uint32_t kOverflowBytes = sizeof(CEventQueueOverflow);  // 0x18
constexpr std::uint32_t kOverflowFlag = 1;         // the constructor's second argument
constexpr std::uint32_t kLineSetEvent = 271;        // Win32\synchronize.ipp
constexpr std::uint32_t kStringNpos = 0xFFFFFFFFu;  // the literal -1 of the temporaries

void Enter(const MessageQueue* queue) {
    (queue->lock)->Enter();
}

void Leave(const MessageQueue* queue) {
    (queue->lock)->Leave();
}

// The empty string of the compiler: allocator byte, _Tidy(false).
void MakeEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    msvc6::String_Tidy(s, nullptr, 0);
}

// The queue is full: throw new CEventQueueOverflow(string(""), 1).
[[noreturn]] void ThrowOverflow() {
    void* object = msvc6::GameOperatorNew(kOverflowBytes);
    if (object != nullptr) {
        const auto allocator = msvc6::AllocatorByteFrom(object);
        String text;
        MakeEmpty(&text, allocator);
        String fromText;
        MakeEmpty(&fromText, allocator);
        const char* empty = texts::kEmpty.c_str();
        msvc6::String_AssignChars(&fromText, nullptr, empty, static_cast<std::uint32_t>(std::strlen(empty)));
        String copy;
        MakeEmpty(&copy, allocator);
        msvc6::String_AssignSubstr(&copy, nullptr, &fromText, 0, kStringNpos);
        msvc6::String_AssignSubstr(&text, nullptr, &copy, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&copy, nullptr, 1);
        msvc6::String_Tidy(&fromText, nullptr, 1);
        S3RE_CALL(kOverflowConstruct, CEventQueueOverflow_Construct)(static_cast<CEventQueueOverflow*>(object), nullptr, &text, kOverflowFlag);
    }
    msvc6::ThrowObject(&object, throw_info::kCEventQueueOverflowPointer);
    S3RE_UNREACHABLE();
}

// The inlined Win32::CEvent::Set: VERIFY(SetEvent(hHandle)).
void SetEventVerified(const framework::CEvent* event, std::uint8_t signal) {
    if (RaiseSignal(event->handle) != 0) {
        return;
    }
    String location;
    MakeEmpty(&location, signal);
    String fromText;
    MakeEmpty(&fromText, signal);
    const char* empty = texts::kEmpty.c_str();
    msvc6::String_AssignChars(&fromText, nullptr, empty, static_cast<std::uint32_t>(std::strlen(empty)));
    String copy;
    msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, kStringNpos, &signal);
    msvc6::String_AssignSubstr(&location, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
    const std::uint32_t error = LastSystemError();
    S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(texts::kVerifySetEvent.c_str(),
                                                          texts::kSynchronizeIpp.c_str(), kLineSetEvent, error,
                                                          &location);
    // Not reached: ThrowWin32Error throws (the original destroys the
    // location after it).
}

}  // namespace

using PushFn = void(__fastcall*)(MessageQueue* self, void* edx, const void* dwords, std::int32_t count,
                                 std::uint32_t signal);

using PopFn = decltype(&MessageQueue_Pop);
S3RE_HOOK(0x00430980, MessageQueue_Pop, PopFn, Original_MessageQueue_Pop, MessageQueue_Pop);
// Push: no hook here; the command recorder's S3RE_HOOK_ALWAYS on 0x4309c0
// (tooling/replay/command_log.cpp) calls MessageQueue_Push outside original
// mode.

// Purpose: takes the next dword out of a logic/network message queue (the
// caller reads it through the returned address).
std::uint32_t* __fastcall MessageQueue_Pop(MessageQueue* self, void* /*edx*/) {
    Enter(self);
    const std::uint32_t index = self->read;
    self->read = (self->capacity - 1) & (index + 1);
    --self->count;
    Leave(self);
    return self->buffer + index;
}

// Purpose: appends a message (a few dwords) to a logic/network message
// queue and, if asked, wakes the thread waiting for it.
void __fastcall MessageQueue_Push(MessageQueue* self, void* /*edx*/, const void* data, std::int32_t count,
                                  std::uint32_t signal) {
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
        SetEventVerified(self->event, signalByte);
    }
    Leave(self);
}

// ---------------------------------------------------------------------------
// CEventQueue::Wait (0x00430ca0, vtable slot 3; console-r11, was
// CEventQueue::vf03): thiscall (timeout, throwOnTimeout) ret 8. When the
// queue is empty (+0x24 count 0) and the flag's low byte is set, it calls
// vtable slot 0 (Win32::CWin32Waitable::Wait 0x60c060, the event's wait:
// throws a CTimeout when the time runs out) with the same two arguments
// until the count is no longer 0. EAX = the count read last. Quirk kept:
// with the flag clear it doesn't wait at all.
// ---------------------------------------------------------------------------

std::int32_t __fastcall CEventQueue_Wait(MessageQueue* self, void* edx, std::uint32_t timeout, std::uint32_t flag);

using WaitFn = decltype(&CEventQueue_Wait);
S3RE_HOOK(0x00430ca0, CEventQueue_Wait, WaitFn, Original_CEventQueue_Wait, CEventQueue_Wait);

// Purpose: blocks until a message queue holds something (the logic and
// network threads wait on their queues this way).
std::int32_t __fastcall CEventQueue_Wait(MessageQueue* self, void* /*edx*/, std::uint32_t timeout,
                                         std::uint32_t flag) {
    return self->MessageQueue::WaitForMessage(timeout, flag);
}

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
