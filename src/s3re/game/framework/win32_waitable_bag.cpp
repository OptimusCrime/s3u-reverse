// The waits of Win32::CWin32WaitableBag<CWin32Waitable> (Win32\
// synchronize.ipp; wip/console-r13), the bag a CWin32Waitable builds for
// its message-dispatching waits (win32_waitable_wait.cpp). The bag is a
// CObject with a WCPtrSList<CWin32Waitable> at +4 (its count at +0x10).
//
// Both first collect the waitables' handles: an iterator over the list
// (WCPtrSListIter constructor 0x463be0 with the list, null for a null bag;
// vtable 0x65744c), an array of count * 4 bytes (operator new; null:
// ThrowOutOfMemory("lpHandles", synchronize.ipp, line 229)), then for each
// element (operator+= 0x60b5f0; the error hook 0x59f200 and null when the
// iterator has no list or link) the dword its +4 part's getter 0x618250
// returns (the waitable's +8, its handle); the iterator's destructor
// 0x499620 (also when a throw leaves).
//
// CWin32WaitableBag::WaitForDispatchingMessages (0x0060da30):
//   (CMessageQueue* queue, timeout, wakeMask) ret 0Ch -> the signalled
//   waitable. Until one is found: MsgWaitForMultipleObjects(count, handles,
//   FALSE, timeout, wakeMask) = r. r == count (a message): DebugLog
//   "MsgWaitFor: Message detected" and queue->ProcessMessage(&code)
//   (0x60d740); when it returns 1 (WM_QUIT) the code is kept and
//   PostQuitMessage(code) is called after the loop (the wait goes on).
//   r == WAIT_TIMEOUT: throws a CTimeout. r > count: if GetLastError() is
//   not 0, ThrowWin32Error("error check", synchronize.ipp, 260,
//   GetLastError(), "") (GetLastError called twice). Then the result is the
//   list's element r (WCPtrSList::find 0x463db0; null when there is none,
//   which waits again). The array is deleted at the end; the original's
//   catch(...) deletes it and rethrows when anything throws in the loop.
// CWin32WaitableBag::MsgWaitFor (0x0060dcd0): (timeout, wakeMask) ret 8 ->
//   0 when a message arrived (r == count), else the same checks and the
//   element r (one wait only).
// The CTimeout: new 0x18 bytes; when that works, a message string
//   (allocator byte: wakeMask's high byte) assigned from two temporaries
//   (string("CWin32Waitable::WaitForXYZ") 0x407a50 and string(that, 0,
//   npos) 0x4078a0; allocators: timeout's and queue's high bytes, in
//   MsgWaitFor timeout's and an uninitialized byte of the frame, ours 0),
//   CTimeout(message, 1) 0x615120; thrown (ThrowInfo 0x674f38) and the
//   message destroyed by the unwind. The original's unwind map also
//   deletes the new block if a string constructor throws (only out of
//   memory); ours doesn't.
//
// CWin32WaitableBag::WaitFor (0x00463100, Win32\synchronize.ipp; was the
//   passthrough of --fast until s5): (timeout, throwOnTimeout) ret 8 ->
//   the signalled waitable. WaitForMultipleObjects(count, handles, FALSE,
//   timeout) = r (no message case). r == WAIT_TIMEOUT: when the low byte of
//   throwOnTimeout is set, throws the CTimeout (allocators: throwOnTimeout's
//   and timeout's high bytes, the copy's an uninitialized frame byte, ours
//   0), else returns null. Otherwise the same checks as MsgWaitFor: r >=
//   count checks the last error, then the element r (this copy names the
//   file "Win32\synchronize.ipp", 0x698fa0, not the full path). The array is deleted
//   at the end (catch(...): deleted, rethrown). CLogicThread::Step waits
//   for its tick with it; the --fast tooling (tooling/fast.cpp) owns the
//   hook and calls this.
//
// WCPtrSList<CWin32Waitable>::find (0x00463db0): (index) ret 4 -> the
//   element of the link WCIsvSListBase::find 0x60b4e0 gives, null without
//   one. Was Menu_sub_463db0.

#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"

#include <windows.h>

#include <cstdint>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct SLink;
struct IsvSListIter;
struct SkipListIterBase;
SkipListIterBase* __fastcall ListIterConstructor_463be0(SkipListIterBase* self, void*,
                                                        std::uint32_t list);  // ../watcom/list_iterators.cpp
SLink* __fastcall WCIsvSListIter_Advance(IsvSListIter* self, void* /*edx*/,
                                         std::int32_t steps);      // ../watcom/isv_slist.cpp
void __fastcall WCIterExcept_Destroy(std::uint32_t* self, void*);  // ../watcom/list_iterators.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void NoOp();  // ai/ai_constant_slots.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);      // framework/win32_errors.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);  // framework/folded_getters.cpp
void* __fastcall Win32_CTimeout_Construct(void* self, void* /*edx*/, const msvc6::String* msg,
                                          std::uint32_t mostDerived);  // framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp
std::uint32_t __fastcall WCPtrSList_CWin32Waitable_Find(framework::PtrSList* self, void*,
                                                        std::uint32_t index);  // framework/win32_waitable_bag.cpp
std::uint32_t __fastcall Win32_CMessageQueue_ProcessMessage(void* self, void*,
                                                            std::uint32_t* quitCode);  // framework/win32_timer.cpp
std::uint32_t __fastcall WCIsvSListBase_Find(void* self, void* /*edx*/,
                                             std::uint32_t index);  // net/protocol_players.cpp

using framework::PtrSList;
using framework::PtrSListIter;
using msvc6::String;

namespace {

constexpr std::uintptr_t kIterConstruct = 0x00463be0;   // WCPtrSListIter<CWin32Waitable>::WCPtrSListIter (verified)
constexpr std::uintptr_t kIterAdvance = 0x0060b5f0;     // WCIsvSListIter::operator+= (verified)
constexpr std::uintptr_t kIterDestroy = 0x00499620;     // WCIterExcept::~WCIterExcept (verified)
constexpr std::uintptr_t kErrorHook = 0x0059f200;       // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kGetMember4 = 0x00618250;      // Folded_GetMember4 (verified)
constexpr std::uintptr_t kListFindLink = 0x0060b4e0;    // WCIsvSListBase::find
constexpr std::uintptr_t kListFind = 0x00463db0;        // WCPtrSList<CWin32Waitable>::find (ours)
constexpr std::uintptr_t kProcessMessage = 0x0060d740;  // Win32::CMessageQueue::ProcessMessage (verified)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (verified)
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;   // Win32::ThrowWin32Error (verified)
constexpr std::uintptr_t kTimeoutConstruct = 0x00615120;  // Win32::CTimeout::CTimeout (verified)
constexpr std::uintptr_t kCxxThrowException = 0x0061f027;

constexpr std::uint32_t kTimeoutBytes = 0x18;
constexpr std::uint32_t kWaitTimeout = 0x102;  // WAIT_TIMEOUT
constexpr std::uint32_t kLineHandles = 229;    // Win32\synchronize.ipp
constexpr std::uint32_t kLineErrorCheck = 260;
constexpr std::uint32_t kProcessMessageQuit = 1;  // ProcessMessage: WM_QUIT came

struct WaitableBag {
    std::uint32_t vtable;  // +0x00
    PtrSList list;         // +0x04 WCPtrSList<CWin32Waitable>
};
static_assert(sizeof(WaitableBag) == 0x1c);

struct Link {
    Link* next;
    void* element;
};

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Arg1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

template <typename Fn>
Fn CallAt(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

// The iterator's current waitable (the error hook and null without a list
// or a current link).
std::uintptr_t CurrentWaitable(PtrSListIter* iterator) {
    if (iterator->list != nullptr && iterator->current != nullptr) {
        return reinterpret_cast<std::uintptr_t>(static_cast<Link*>(iterator->current)->element);
    }
    S3RE_CALL_AS(kErrorHook, NoOp, ThisFn)(iterator, nullptr);
    return 0;
}

// 0x60da61..0x60daf8: the array of the waitables' handles.
// `file`: the source file name the inlined copy names (two copies).
std::uint32_t* CollectHandles(WaitableBag* bag, const char* file) {
    PtrSListIter iterator;
    using IterCtorFn = void*(__fastcall*)(PtrSListIter* self, void* edx, PtrSList* list);
    S3RE_CALL_AS(kIterConstruct, watcom::ListIterConstructor_463be0, IterCtorFn)(&iterator, nullptr,
                                                                                 bag != nullptr ? &bag->list : nullptr);
    iterator.vtable = vtables::kWaitablePtrSListIter;
    std::uint32_t* handles = nullptr;
    __try {
        handles = static_cast<std::uint32_t*>(
            msvc6::GameOperatorNew(static_cast<std::uint32_t>(bag->list.count) * 4));
        if (handles == nullptr) {
            using ThrowFn = void(__fastcall*)(const char* what, const char* file, std::uint32_t line);
            S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, ThrowFn)(texts::kLpHandles.c_str(), file,
                                                                             kLineHandles);
        }
        std::uint32_t* out = handles;
        while (S3RE_CALL_AS(kIterAdvance, watcom::WCIsvSListIter_Advance, Arg1Fn)(&iterator, nullptr, 1) != 0) {
            const std::uintptr_t waitable = CurrentWaitable(&iterator);
            *out++ =
                S3RE_CALL_AS(kGetMember4, Folded_GetMember4, ThisFn)(reinterpret_cast<void*>(waitable + 4), nullptr);
        }
    } __finally {
        S3RE_CALL_AS(kIterDestroy, watcom::WCIterExcept_Destroy, ThisFn)(&iterator, nullptr);
    }
    return handles;
}

// 0x60db66..0x60dc0e: throws a CTimeout ("CWin32Waitable::WaitForXYZ"); the
// message string is destroyed while the throw unwinds.
[[noreturn]] void ThrowWaitTimeout(std::uint8_t messageAllocator, std::uint8_t textAllocator,
                                   std::uint8_t copyAllocator) {
    void* const block = msvc6::GameOperatorNew(kTimeoutBytes);
    void* thrown = nullptr;
    String message;
    bool messageLive = false;
    __try {
        if (block != nullptr) {
            msvc6::String_Default(&message, nullptr, &messageAllocator);
            String text;
            msvc6::String_FromText(&text, nullptr, texts::kWaitForXYZ.c_str(), &textAllocator);
            String copy;
            msvc6::String_FromSubstr(&copy, nullptr, &text, 0, 0xFFFFFFFFu, &copyAllocator);
            msvc6::String_AssignSubstr(&message, nullptr, &copy, 0, msvc6::detail::Npos());
            msvc6::String_Tidy(&copy, nullptr, 1);
            msvc6::String_Tidy(&text, nullptr, 1);
            messageLive = true;
            using CtorFn = void*(__fastcall*)(void* self, void* edx, const String* message, std::uint32_t most);
            thrown = S3RE_CALL_AS(kTimeoutConstruct, Win32_CTimeout_Construct, CtorFn)(block, nullptr, &message, 1);
        }
        using CxxThrowFn = void(__stdcall*)(void* object, const void* info);
        S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, CxxThrowFn)(
            &thrown, reinterpret_cast<const void*>(throw_info::kCTimeoutPointer));
    } __finally {
        if (messageLive) {
            msvc6::String_Destroy(&message, nullptr);
        }
    }
    __assume(0);
}

// 0x60dc13..0x60dc79: a failed wait (r beyond the handles) throws the last
// error, if there is one.
void CheckLastError(const char* file) {
    if (g_importGetLastError.get()() == 0) {
        return;
    }
    String location{};  // (its padding bytes are compared by the emulator spec)
    msvc6::String_FromChars(&location, nullptr, texts::kEmpty.c_str(), 0xFFFFFFFFu);
    __try {
        using ThrowFn = void(__fastcall*)(const char* text, const char* file, std::uint32_t line, std::uint32_t error,
                                          const String* location);
        S3RE_CALL_AS(kThrowWin32Error, Win32_ThrowWin32Error, ThrowFn)(
            texts::kErrorCheck.c_str(), file, kLineErrorCheck, g_importGetLastError.get()(), &location);
    } __finally {
        msvc6::String_Destroy(&location, nullptr);
    }
}

// The checks after a wait that was not a message: the element r, or null.
std::uint32_t WaitableAt(WaitableBag* bag, std::uint32_t r, std::uint8_t messageAllocator,
                         std::uint8_t textAllocator, std::uint8_t copyAllocator,
                         const char* file = texts::kSynchronizeIppFile.c_str()) {
    if (r == kWaitTimeout) {
        ThrowWaitTimeout(messageAllocator, textAllocator, copyAllocator);
    }
    if (r >= static_cast<std::uint32_t>(bag->list.count)) {
        CheckLastError(file);
    }
    return S3RE_CALL_AS(kListFind, WCPtrSList_CWin32Waitable_Find, Arg1Fn)(&bag->list, nullptr, r);
}

std::uint32_t WaitForAny(WaitableBag* bag, const std::uint32_t* handles, std::uint32_t timeout,
                         std::uint32_t wakeMask) {
    return g_importMsgWaitForMultipleObjects.get()(static_cast<std::uint32_t>(bag->list.count), handles, 0, timeout,
                                                   wakeMask);
}

std::uint8_t HighByte(std::uint32_t value) {
    return static_cast<std::uint8_t>(value >> 24);
}

}  // namespace

// Purpose: Waits until one of the waitables in the bag is signalled while
// handing the window messages that arrive meanwhile to the message queue;
// returns that waitable.
std::uint32_t __fastcall Win32_CWin32WaitableBag_WaitForDispatchingMessages(void* bag, void*, std::uint32_t queue,
                                                                            std::uint32_t timeout,
                                                                            std::uint32_t wakeMask) {
    WaitableBag* const self = static_cast<WaitableBag*>(bag);
    std::uint32_t* const handles = CollectHandles(self, texts::kSynchronizeIppFile.c_str());
    std::uint32_t result = 0;
    bool quit = false;
    std::int32_t exitCode = 0;  // (only read after a WM_QUIT)
    __try {
        while (result == 0) {
            const std::uint32_t r = WaitForAny(self, handles, timeout, wakeMask);
            if (r == static_cast<std::uint32_t>(self->list.count)) {
                GameDebugLog(texts::kMsgWaitForMessageDetected);
                std::int32_t code = 0;
                using ProcessFn = std::uint32_t(__fastcall*)(std::uint32_t queue, void* edx, std::int32_t* code);
                if (S3RE_CALL_AS(kProcessMessage, Win32_CMessageQueue_ProcessMessage, ProcessFn)(
                        queue, nullptr, &code) == kProcessMessageQuit) {
                    quit = true;
                    exitCode = code;
                }
                continue;
            }
            result = WaitableAt(self, r, HighByte(wakeMask), HighByte(timeout), HighByte(queue));
        }
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(handles);
        }
    }
    msvc6::GameOperatorDelete(handles);
    if (quit) {
        g_importPostQuitMessage.get()(exitCode);
    }
    return result;
}

// Purpose: Waits once until one of the waitables in the bag is signalled
// (returns it) or a window message arrives (returns 0).
std::uint32_t __fastcall Win32_CWin32WaitableBag_MsgWaitFor(void* bag, void*, std::uint32_t timeout,
                                                            std::uint32_t wakeMask) {
    WaitableBag* const self = static_cast<WaitableBag*>(bag);
    std::uint32_t* const handles = CollectHandles(self, texts::kSynchronizeIppFile.c_str());
    std::uint32_t result = 0;
    __try {
        const std::uint32_t r = WaitForAny(self, handles, timeout, wakeMask);
        if (r != static_cast<std::uint32_t>(self->list.count)) {
            result = WaitableAt(self, r, HighByte(wakeMask), HighByte(timeout), 0);
        }
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(handles);
        }
    }
    msvc6::GameOperatorDelete(handles);
    return result;
}

// Purpose: Waits until one of the waitables in the bag is signalled and
// returns it; on a timeout throws a CTimeout or returns null. The logic
// thread waits for its next tick with it.
std::uint32_t __fastcall Win32_CWin32WaitableBag_WaitFor(void* bag, void*, std::uint32_t timeout,
                                                         std::uint32_t throwOnTimeout) {
    WaitableBag* const self = static_cast<WaitableBag*>(bag);
    std::uint32_t* const handles = CollectHandles(self, texts::kSynchronizeIpp.c_str());
    std::uint32_t result = 0;
    __try {
        const std::uint32_t r = g_importWaitForMultipleObjects.get()(
            static_cast<std::uint32_t>(self->list.count), handles, 0, timeout);
        if (r == kWaitTimeout) {
            if (static_cast<std::uint8_t>(throwOnTimeout) != 0) {
                ThrowWaitTimeout(HighByte(throwOnTimeout), HighByte(timeout), 0);
            }
        } else {
            result = WaitableAt(self, r, 0, 0, 0, texts::kSynchronizeIpp.c_str());
        }
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(handles);
        }
    }
    msvc6::GameOperatorDelete(handles);
    return result;
}

// Purpose: The waitable at a position of the bag's list (null when there is
// none).
std::uint32_t __fastcall WCPtrSList_CWin32Waitable_Find(PtrSList* self, void*, std::uint32_t index) {
    const auto* link = reinterpret_cast<const Link*>(
        static_cast<std::uintptr_t>(S3RE_CALL_AS(kListFindLink, WCIsvSListBase_Find, Arg1Fn)(self, nullptr, index)));
    return link != nullptr ? Word(link->element) : 0;
}

using WaitDispatchingFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t queue,
                                                     std::uint32_t timeout, std::uint32_t wakeMask);
using MsgWaitForFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t timeout,
                                                std::uint32_t wakeMask);
using FindFn = std::uint32_t(__fastcall*)(PtrSList* self, void* edx, std::uint32_t index);
S3RE_HOOK(0x0060da30, Win32_CWin32WaitableBag_WaitForDispatchingMessages, WaitDispatchingFn,
          Original_Win32_CWin32WaitableBag_WaitForDispatchingMessages,
          Win32_CWin32WaitableBag_WaitForDispatchingMessages);
S3RE_HOOK(0x0060dcd0, Win32_CWin32WaitableBag_MsgWaitFor, MsgWaitForFn, Original_Win32_CWin32WaitableBag_MsgWaitFor,
          Win32_CWin32WaitableBag_MsgWaitFor);
S3RE_HOOK(0x00463db0, WCPtrSList_CWin32Waitable_Find, FindFn, Original_WCPtrSList_CWin32Waitable_Find,
          WCPtrSList_CWin32Waitable_Find);

}  // namespace s3re::game
