// The waits of Win32::CWin32Waitable that let window messages through
// (Win32\Synchronize.cpp; vtable slots 1 and 2 of every waitable).
//
// Both first make sure the waitable has its bag (+0x10, "lpBag"): when
// there is none, a Win32::CWin32WaitableBag<CWin32Waitable> (0x1c bytes,
// operator new; null: ThrowOutOfMemory("lpBag", Synchronize.cpp, line 129
// resp. 146)) is built as CLogicThread's constructor builds its own:
// CObject (0x610320), the list's base constructor (0x53ea60), list +0x10 /
// +0x14 = 0, the vtables (list 0x657344, bag 0x65733c, list 0x65732c), list
// +4 = 0x7f; then a list node {0, this} (8 bytes from the list's allocator
// +0x10 if set, called with ECX = 8, else operator new; null: the error
// hook 0x59f200) goes in through WCIsvList::insert 0x60b430 and list +8 =
// the node. (The list's allocator was just cleared, so the allocator call
// is never made.) An existing bag is used as it is.
//
// Win32::CWin32Waitable::WaitForDispatchingMessages (0x0060c2c0):
//   (CMessageQueue* queue, timeout, wakeMask) ret 0Ch -> the bag's
//   WaitForDispatchingMessages 0x60da30 (its EAX).
// Win32::CWin32Waitable::MsgWaitFor (0x0060c3e0): (timeout, wakeMask) ret 8
//   -> 1 when the bag's MsgWaitFor 0x60dcd0 returns 0 (a message arrived),
//   else 0.
//
// The original's unwind map deletes the new bag if a constructor throws
// (none can).

#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "game/framework/waitable_bag.h"
#include "game/call.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct IsvListBase;
IsvListBase* __fastcall IsvListConstructor_53ea60(IsvListBase* self, void*);  // ../watcom/list_iterators.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
s3re::game::framework::CObject* __fastcall Win32_CObject_Construct(s3re::game::framework::CObject* self, void* /*edx*/);  // framework/win32_classes.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // framework/win32_errors.cpp
void NoOp();                                                // ai/ai_constant_slots.cpp
std::uint32_t __fastcall WCIsvList_Insert(s3re::watcom::IsvSList* self, void* /*edx*/,
                                          s3re::watcom::SLink* node);  // framework/framework_small.cpp
framework::CWin32Waitable* __fastcall Win32_CWin32WaitableBag_WaitForDispatchingMessages(
    framework::CWaitableBag* self, void*, framework::CMessageQueue* queue, std::uint32_t timeout,
    std::uint32_t wakeMask);  // framework/win32_waitable_bag.cpp
framework::CWin32Waitable* __fastcall Win32_CWin32WaitableBag_MsgWaitFor(
    framework::CWaitableBag* self, void*, std::uint32_t timeout, std::uint32_t wakeMask);  // framework/win32_waitable_bag.cpp

namespace {

constexpr std::uintptr_t kOperatorNew = 0x0061efb9;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;       // Win32::ThrowOutOfMemory (verified)
constexpr std::uintptr_t kBagWaitDispatching = 0x0060da30;     // CWin32WaitableBag::WaitForDispatchingMessages
constexpr std::uintptr_t kBagMsgWaitFor = 0x0060dcd0;          // CWin32WaitableBag::MsgWaitFor

constexpr std::uint32_t kLineDispatchingBag = 129;  // Win32\Synchronize.cpp
constexpr std::uint32_t kLineMsgWaitBag = 146;

using framework::CWaitableBag;

}  // namespace

namespace {

using framework::CWin32Waitable;

using MemberFn = std::uint32_t(__fastcall*)(void* self, void* edx);

// 0x60c2db..0x60c3a9 (0x60c3fb..0x60c4c9 in MsgWaitFor).
void EnsureBag(CWin32Waitable* self, std::uint32_t line) {
    if (self->bag != nullptr) {
        return;
    }
    void* const memory = S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(sizeof(CWaitableBag));
    CWaitableBag* const bag = memory != nullptr ? ::new (memory) CWaitableBag : nullptr;
    self->bag = bag;
    if (bag == nullptr) {
        using ThrowFn = void(__fastcall*)(const char* what, const char* file, std::uint32_t line);
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpBag.c_str(),
                                                                         texts::kSynchronizeFile.c_str(), line);
    }
    framework::AppendWaitable(self->bag, self);
}

}  // namespace

// Purpose: Waits for the waitable (an event, a timer, a thread) while still
// handing window messages to the given message queue.
framework::CWin32Waitable* __fastcall Win32_CWin32Waitable_WaitForDispatchingMessages(framework::CWin32Waitable* self, void*, framework::CMessageQueue* queue,
                                                                         std::uint32_t timeout,
                                                                         std::uint32_t wakeMask) {
    return self->CWin32Waitable::WaitForDispatchingMessages(queue, timeout, wakeMask);
}

framework::CWin32Waitable* framework::CWin32Waitable::WaitForDispatchingMessages(CMessageQueue* queue, std::uint32_t timeout,
                                                               std::uint32_t wakeMask) {
    EnsureBag(this, kLineDispatchingBag);
    return S3RE_CALL(kBagWaitDispatching, Win32_CWin32WaitableBag_WaitForDispatchingMessages)(bag, nullptr, queue, timeout,
                                                                                          wakeMask);
}

// Purpose: Waits until either the waitable is signalled or a window message
// arrives; tells which (1: a message).
std::uint32_t __fastcall Win32_CWin32Waitable_MsgWaitFor(framework::CWin32Waitable* self, void*, std::uint32_t timeout,
                                                         std::uint32_t wakeMask) {
    return self->CWin32Waitable::MsgWaitFor(timeout, wakeMask);
}

std::uint32_t framework::CWin32Waitable::MsgWaitFor(std::uint32_t timeout, std::uint32_t wakeMask) {
    EnsureBag(this, kLineMsgWaitBag);
    return S3RE_CALL(kBagMsgWaitFor, Win32_CWin32WaitableBag_MsgWaitFor)(bag, nullptr, timeout, wakeMask) == nullptr ? 1u : 0u;
}

using WaitDispatchingFn = decltype(&Win32_CWin32Waitable_WaitForDispatchingMessages);
S3RE_HOOK(0x0060c2c0, Win32_CWin32Waitable_WaitForDispatchingMessages, WaitDispatchingFn,
          Original_Win32_CWin32Waitable_WaitForDispatchingMessages, Win32_CWin32Waitable_WaitForDispatchingMessages);
using MsgWaitForFn = decltype(&Win32_CWin32Waitable_MsgWaitFor);
S3RE_HOOK(0x0060c3e0, Win32_CWin32Waitable_MsgWaitFor, MsgWaitForFn, Original_Win32_CWin32Waitable_MsgWaitFor,
          Win32_CWin32Waitable_MsgWaitFor);

}  // namespace s3re::game
