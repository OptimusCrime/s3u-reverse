// CEventQueueOverflow: the exception MessageQueue::Push (message_queue.cpp)
// throws when the ring buffer between the logic and the network thread is
// full (RTTI name; source Dirk/DrawInitSurfaces.cpp by the code range). A
// Win32::CRunTimeError with no members of its own (0x18 bytes: vtable
// 0x656b24, virtual-base pointer 0x656b2c, the message at +8). Slot 0 is the
// scalar deleting destructor 0x430440 (already ours), slot 1 Describe.
//
// CEventQueueOverflow::CEventQueueOverflow (0x00430410): (msg, mostDerived)
//   ret 8: if mostDerived, +4 = the vbtable 0x656b2c; CRunTimeError(msg, 0)
//   (0x614c60); +0 = the vtable 0x656b24. EAX = this. (The shape of
//   CTimeout's constructor, win32_throwers.cpp.)
// ~CEventQueueOverflow (0x00430460): the message destroyed (split when
//   shared, erase(0, npos), free; inlined), then ~CObject (0x610330). EAX is
//   ~CObject's (not used by the callers). (The shape of the message
//   destructors in win32_throwers.cpp.)
// CEventQueueOverflow::Describe (0x00430560, slot 1; was ::Message):
//   (string* result) ret 4: result = string("CEventQueueOverflow Die Queue
//   ist voll at: ") + message: the text through two temporaries (_Tidy +
//   assign(text, n), assign(that, 0, -1), assign(that, 0, npos)), operator+
//   (0x4077f0) into a temporary, result _Tidy(false) + assign(it, 0, -1),
//   the temporary and the text destroyed (inlined erase + free). EAX =
//   result.
//
// Allocator bytes: every string Describe builds (the result included) gets
// the low byte of the result pointer: the compiler reads the allocator
// argument from the stack slot of `result`.

#include "game/framework/thread_layout.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "game/logic/event_queue_overflow.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).

// win32_exceptions.cpp

namespace {

using msvc6::String;

constexpr std::uint32_t kWholeString = 0xFFFFFFFFu;    // the literal -1 of assign(that, 0, -1)

}  // namespace

using OverflowDestroyFn = std::uint32_t(__fastcall*)(CEventQueueOverflow* self, void* edx);

s3re::game::CEventQueueOverflow* __fastcall CEventQueueOverflow_Construct(s3re::game::CEventQueueOverflow* self, void* edx, const String* msg, std::uint32_t mostDerived);
void __fastcall CEventQueueOverflow_Destroy(s3re::game::CEventQueueOverflow* self, void* edx);
String* __fastcall CEventQueueOverflow_Describe(s3re::game::CEventQueueOverflow* self, void* edx, String* result);

using OverflowConstructFn = decltype(&CEventQueueOverflow_Construct);
// The constructors under their second names, with the most-derived flag
// (S3RE_PART_FUNCTION).
extern "C" {
S3RE_CONSTRUCT_PART(CEventQueueOverflow, CEventQueueOverflow_ConstructPart, const String* msg,
                    std::uint32_t mostDerived);
}

S3RE_HOOK(0x00430410, CEventQueueOverflow_Construct, OverflowConstructFn, Original_CEventQueueOverflow_Construct,
          CEventQueueOverflow_Construct);
S3RE_HOOK(0x00430460, CEventQueueOverflow_Destroy, decltype(&CEventQueueOverflow_Destroy), Original_CEventQueueOverflow_Destroy,
          CEventQueueOverflow_Destroy);
using OverflowDescribeFn = decltype(&CEventQueueOverflow_Describe);
S3RE_HOOK(0x00430560, CEventQueueOverflow_Describe, OverflowDescribeFn, Original_CEventQueueOverflow_Describe,
          CEventQueueOverflow_Describe);

// Purpose: Constructor of the exception thrown when the message queue
// between the logic and the network thread overflows.
CEventQueueOverflow* __fastcall CEventQueueOverflow_Construct(CEventQueueOverflow* self, void* edx, const String* msg, std::uint32_t mostDerived) {
    return CEventQueueOverflow_ConstructPart(self, S3RE_PART_EDX(edx) msg, mostDerived);
}

CEventQueueOverflow::CEventQueueOverflow(const String* text)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCEventQueueOverflow)), CRunTimeError(text) {
    S3RE_PART_FUNCTION(CEventQueueOverflow_ConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(this, kCEventQueueOverflow);
}

// Purpose: Destructor of the queue-overflow exception (frees its message).
void __fastcall CEventQueueOverflow_Destroy(s3re::game::CEventQueueOverflow* self, void* /*edx*/) {
    self->CEventQueueOverflow::~CEventQueueOverflow();
}

// Purpose: The text of the queue-overflow exception ("CEventQueueOverflow
// Die Queue ist voll at: <message>", "the queue is full"), for the error
// report.
String* __fastcall CEventQueueOverflow_Describe(CEventQueueOverflow* self, void* /*edx*/, String* result) {
    return self->CEventQueueOverflow::Describe(result);
}

String* CEventQueueOverflow::Describe(String* result) {
    // deliberate: the low byte of `result` (see the header)
    const auto allocator = msvc6::AllocatorByteFrom(result);
    String head;
    framework::MakeEmpty(&head, allocator);
    framework::AssignThroughAssigns(&head, texts::kEventQueueOverflowAt.c_str(), allocator);
    String whole;
    msvc6::String_ConcatString(&whole, &head, &message);
    framework::MakeEmpty(result, allocator);
    msvc6::String_AssignSubstr(result, nullptr, &whole, 0, kWholeString);
    framework::EraseAndFree(&whole);
    framework::EraseAndFree(&head);
    return result;
}

}  // namespace s3re::game
