// The message queue's constructor and destructor (Dirk\eventqueue.cpp,
// wip/dialog-r11; RTTI class CEventQueue, our MessageQueue in
// logic_thread_layout.h, Pop / Push in message_queue.cpp). A
// Win32::CWaitable (vtable +0, its CWin32Handle part at +4) whose handle is
// the queue's event.
//
// CEventQueue::CEventQueue (0x00430780): (capacity) ret 4. CWaitable(0, 0)
//   0x60bf50 (unwind: ~CWin32Waitable 0x60bfe0 on +4); capacity +0x18;
//   buffer, read, write, count, event, lock, peak = 0; vtables 0x656b44 /
//   0x656b38; the buffer = operator new(capacity * 4) (null ->
//   Win32::ThrowOutOfMemory("lpaQueue", line 14)); the event = new
//   Win32::CEvent (0x14 bytes, 0x60c510; unwind while it runs: operator
//   delete; null -> "lpEvent", line 17), Create(0, 0, 0, 0) 0x60c530, its
//   handle (the folded getter 0x618250 on the event's +4 part) set as the
//   waitable's (CWin32Handle::Set 0x60bf00(handle, 0) on +4); the lock =
//   new Win32::CCriticalSection (0x18 bytes, 0x60d650; null ->
//   "lpCriticalSection", line 23). EAX = this.
// CEventQueue::~CEventQueue (0x004308e0): `this` is the +4 part (the
//   scalar deleting destructor 0x4308b0 passes it). Vtables; DebugLog
//   ("QUEUE: iMaxQueued: %u", peak); the lock destroyed (0x60d660) and
//   deleted; the event deleted through its +4 part's slot 0 (1); the buffer
//   deleted; ~CWin32Waitable (unwind too). EAX = its.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "game/ui/member_test_kit.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"
#include "test/fake_win32.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
void* __fastcall Win32_CWaitable_Construct(void* self, void*, std::uint32_t handle, std::uint32_t b);  // framework/win32_classes.cpp
std::uint32_t __fastcall Win32_CEvent_Construct(void* self, void*);  // framework/framework_small.cpp
std::uint32_t __fastcall Win32_CEvent_Create(void* self, void*, std::uint32_t security, std::uint32_t manualReset, std::uint32_t initialState, std::uint32_t name);  // framework/win32_synchronize.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);  // framework/folded_getters.cpp
std::uint32_t __fastcall Win32_CWin32Handle_Set(void* self, void*, std::uint32_t handle, std::uint32_t owned);  // framework/framework_small.cpp
void* __fastcall Win32_CCriticalSection_Construct(void* self, void*);  // framework/win32_synchronize.cpp
std::uint32_t __fastcall Win32_CWin32Waitable_Destroy(void* self, void*);  // framework/win32_thread_destructors.cpp
std::uint32_t __fastcall Win32_CCriticalSection_Destroy(void* self, void*);  // framework/win32_thread_destructors.cpp

namespace {

constexpr std::uintptr_t kWaitableConstruct = 0x0060bf50;  // Win32::CWaitable::CWaitable (ours)
constexpr std::uintptr_t kWaitableDestroy = 0x0060bfe0;    // Win32::CWin32Waitable::~CWin32Waitable (ours)
constexpr std::uintptr_t kEventConstruct = 0x0060c510;     // Win32::CEvent::CEvent (ours)
constexpr std::uintptr_t kEventCreate = 0x0060c530;        // Win32::CEvent::Create (ours)
constexpr std::uintptr_t kGetMember4 = 0x00618250;         // the folded getter of +4 (`mov eax,[ecx+4]; ret`)
constexpr std::uintptr_t kHandleSet = 0x0060bf00;          // Win32::CWin32Handle::Set (ours)
constexpr std::uintptr_t kLockConstruct = 0x0060d650;      // Win32::CCriticalSection::CCriticalSection (ours)
constexpr std::uintptr_t kLockDestroy = 0x0060d660;        // Win32::CCriticalSection::~CCriticalSection (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;   // Win32::ThrowOutOfMemory (ours)

constexpr std::uint32_t kEventBytes = 0x14;
constexpr std::uint32_t kLockBytes = 0x18;
constexpr std::uint32_t kLineBuffer = 14;
constexpr std::uint32_t kLineEvent = 17;
constexpr std::uint32_t kLineLock = 23;
constexpr std::ptrdiff_t kHandlePart = 4;  // the CWin32Handle part (the destructor's `this`)
constexpr std::uint32_t kDeleteFlag = 1;

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Thiscall2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Thiscall4 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c, std::uint32_t d);

template <typename Fn = Thiscall0>
Fn CallAt(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}

std::uintptr_t Address(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }

void ThrowIfNull(const void* p, const GameText& what, std::uint32_t line) {
    if (p == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(what, texts::kEventQueueFile, line);
    }
}

// operator new + a constructor, the block freed when the constructor
// throws (the unwind state of the original's new expression).
void* NewObject(std::uint32_t bytes, std::uintptr_t constructor) {
    void* volatile block = msvc6::GameOperatorNew(bytes);
    if (block == nullptr) {
        return nullptr;
    }
    std::uint32_t object = 0;
    __try {
        object = CallAt(constructor)(reinterpret_cast<std::uintptr_t>(block), nullptr);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(block);
        }
    }
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(object));
}

}  // namespace

// Purpose: Builds a message queue (the ring of command dwords between the
// logic and network threads) with its event and lock.
MessageQueue* __fastcall CEventQueue_Construct(MessageQueue* self, void*, std::uint32_t capacity) {
    CallAt<Thiscall2>(CallAddress(S3RE_CALL(kWaitableConstruct, Win32_CWaitable_Construct)))(Address(self), nullptr, 0, 0);
    __try {
        self->capacity = capacity;
        self->buffer = nullptr;
        self->read = 0;
        self->write = 0;
        self->count = 0;
        self->event = nullptr;
        self->lock = nullptr;
        self->peak = 0;
        *reinterpret_cast<std::uint32_t*>(self) = vtables::kCEventQueue;
        *reinterpret_cast<std::uint32_t*>(Address(self) + kHandlePart) = vtables::kCEventQueue_handle;
        self->buffer = static_cast<std::uint32_t*>(msvc6::GameOperatorNew(capacity * 4));
        ThrowIfNull(self->buffer, texts::kLpaQueue, kLineBuffer);
        self->event = NewObject(kEventBytes, CallAddress(S3RE_CALL(kEventConstruct, Win32_CEvent_Construct)));
        ThrowIfNull(self->event, texts::kLpEvent, kLineEvent);
        const auto event = Address(self->event);
        CallAt<Thiscall4>(CallAddress(S3RE_CALL(kEventCreate, Win32_CEvent_Create)))(event, nullptr, 0, 0, 0, 0);
        const std::uint32_t handle = CallAt(CallAddress(S3RE_CALL(kGetMember4, Folded_GetMember4)))(Address(self->event) + kHandlePart, nullptr);
        CallAt<Thiscall2>(CallAddress(S3RE_CALL(kHandleSet, Win32_CWin32Handle_Set)))(Address(self) + kHandlePart, nullptr, handle, 0);
        self->lock = NewObject(kLockBytes, CallAddress(S3RE_CALL(kLockConstruct, Win32_CCriticalSection_Construct)));
        ThrowIfNull(self->lock, texts::kLpCriticalSection, kLineLock);
    } __finally {
        if (AbnormalTermination()) {
            CallAt(CallAddress(S3RE_CALL(kWaitableDestroy, Win32_CWin32Waitable_Destroy)))(Address(self) + kHandlePart, nullptr);
        }
    }
    return self;
}

// Purpose: Destroys a message queue: logs its peak fill, frees the lock,
// the event and the ring.
std::uint32_t __fastcall CEventQueue_Destroy(std::uintptr_t part, void*) {
    auto* self = reinterpret_cast<MessageQueue*>(part - kHandlePart);
    __try {
        *reinterpret_cast<std::uint32_t*>(self) = vtables::kCEventQueue;
        *reinterpret_cast<std::uint32_t*>(part) = vtables::kCEventQueue_handle;
        GameDebugLog(texts::kQueueMaxQueued, self->peak);
        void* lock = self->lock;
        if (lock != nullptr) {
            CallAt(CallAddress(S3RE_CALL(kLockDestroy, Win32_CCriticalSection_Destroy)))(Address(lock), nullptr);
            msvc6::GameOperatorDelete(lock);
        }
        if (self->event != nullptr) {
            const std::uintptr_t eventPart = Address(self->event) + kHandlePart;
            const auto* vtable = *reinterpret_cast<const std::uintptr_t* const*>(eventPart);
            reinterpret_cast<Thiscall1>(vtable[0])(eventPart, nullptr, kDeleteFlag);
        }
        msvc6::GameOperatorDelete(self->buffer);
    } __finally {
        if (AbnormalTermination()) {
            CallAt(CallAddress(S3RE_CALL(kWaitableDestroy, Win32_CWin32Waitable_Destroy)))(part, nullptr);
        }
    }
    return CallAt(CallAddress(S3RE_CALL(kWaitableDestroy, Win32_CWin32Waitable_Destroy)))(part, nullptr);
}

using ConstructFn = MessageQueue*(__fastcall*)(MessageQueue* self, void* edx, std::uint32_t capacity);
using DestroyFn = std::uint32_t(__fastcall*)(std::uintptr_t part, void* edx);

S3RE_HOOK(0x00430780, CEventQueue_Construct, ConstructFn, Original_CEventQueue_Construct, CEventQueue_Construct);
S3RE_HOOK(0x004308e0, CEventQueue_Destroy, DestroyFn, Original_CEventQueue_Destroy, CEventQueue_Destroy);


#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (the UI's game/ui/member_test_kit.h): the queue at kThis (random
// bytes), every callee a recording stub (operator new null now and then:
// the out-of-memory throws, real, are caught), the event's +4 part a fake
// object; one case in three makes the n-th recorded call throw a game
// exception (the unwinding is compared through the destructor stubs).
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uint32_t kOperatorNewId = 0x0061efb9;
constexpr std::uint32_t kDebugLogAddress = 0x00428720;

struct ThrowPlan {
    int calls = 0;
    int throwAt = -1;
};
ThrowPlan g_plan;
int g_thrown = 0;

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    if (g_plan.calls++ == g_plan.throwAt) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpaQueue, texts::kEventQueueFile, 1);
    }
    std::uint32_t hash = call.callee * 2654435761u;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    hash ^= hash >> 9;
    if (call.callee == kOperatorNewId) {
        return (hash & 7) == 0 ? 0 : static_cast<std::uint32_t>(kit::Current().base + 0x3000 + (hash & 0x3f0));
    }
    return hash & 0xffff;
}

template <typename Fn>
std::uint32_t Catching(test::Rng& r, int calls, Fn fn) {
    g_plan = ThrowPlan{};
    g_plan.throwAt = r.Chance(1, 3) ? static_cast<int>(r.Below(static_cast<std::uint32_t>(calls))) : -1;
    test::CaughtException caught;
    __try {
        return fn();
    } __except (test::CatchGameException(GetExceptionInformation(), &caught)) {
        ++g_thrown;
        return 0xdead;
    }
}

void SetUpQueue(test::Rng& r, std::uint8_t* b) {
    for (const std::size_t at : {std::size_t{0x28}, std::size_t{0x2c}}) {  // the event and the lock
        if (r.Chance(1, 4)) {
            kit::Put(b, kThis + at, 0);
        } else {
            kit::Link(b, kThis + at, 0x0800 + 0x40 * at);
            kit::FakeObject(b, 0x0800 + 0x40 * at + 4);
        }
    }
}

void Stub(kit::Stubs& stubs) {
    stubs.This<kWaitableConstruct, 2>()
        .This<kWaitableDestroy, 0>()
        .This<kEventConstruct, 0>()
        .This<kEventCreate, 4>()
        .This<kGetMember4, 0>()
        .This<kHandleSet, 2>()
        .This<kLockConstruct, 0>()
        .This<kLockDestroy, 0>()
        .Cdecl<kOperatorNewId, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>()
        .Cdecl<kDebugLogAddress, 2>();
}

void CompareAll(test::Context& ctx, ConstructFn construct, DestroyFn destroy, int cases) {
    kit::Stubs stubs;
    Stub(stubs);
    auto build = [](ConstructFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t capacity = r.Chance(1, 8) ? r.Next32() : 1u << r.Below(12);
            return Catching(r, 12, [&] {
                return static_cast<std::uint32_t>(
                    Address(fn(reinterpret_cast<MessageQueue*>(base + kThis), nullptr, capacity)));
            });
        };
    };
    kit::Compare(ctx, "CEventQueue::CEventQueue", cases, [](test::Rng&, std::uint8_t*) {},
                 build(Original_CEventQueue_Construct), build(construct), 0xffffffffu, &Effect);
    auto tear = [](DestroyFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            return Catching(r, 7, [&] { return fn(base + kThis + kHandlePart, nullptr); });
        };
    };
    kit::Compare(ctx, "CEventQueue::~CEventQueue", cases, &SetUpQueue, tear(Original_CEventQueue_Destroy),
                 tear(destroy), 0xffffffffu, &Effect);
}

MessageQueue* __fastcall WrongConstruct(MessageQueue* self, void* edx, std::uint32_t capacity) {
    return CEventQueue_Construct(self, edx, capacity + 1);
}
std::uint32_t __fastcall WrongDestroy(std::uintptr_t part, void*) {
    return CallAt(kWaitableDestroy)(part, nullptr);  // leaks everything
}

}  // namespace

S3RE_TEST(EventQueueLifetime_MatchOriginal) {
    g_thrown = 0;
    CompareAll(ctx, &CEventQueue_Construct, &CEventQueue_Destroy, 2000);
    S3RE_EXPECT(g_thrown > 500);
}

S3RE_TEST(EventQueueLifetime_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 2; ++k) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, k == 0 ? &WrongConstruct : &CEventQueue_Construct,
                   k == 1 ? &WrongDestroy : &CEventQueue_Destroy, 300);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong queue function %d not caught", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
