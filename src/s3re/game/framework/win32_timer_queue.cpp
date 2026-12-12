// Small members of Win32::CMessageQueue and Win32::CTimer (Win32\Classes.cpp,
// Win32\Synchronize.cpp; RTTI class names). All thiscall.
//
// Win32::CMessageQueue::Run (0x0060d6b0): () -> the result ProcessMessage
//   0x60d740 leaves in its out slot: calls ProcessMessage(&slot) until it
//   returns 1. The slot starts as `this` (the original reserves it with
//   `push ecx`).
// Win32::CMessageQueue::RunWithIdle (0x0060d6d0): () -> the same, but
//   only when PeekMessageA(&msg, 0, 0, 0, PM_NOREMOVE) sees a message;
//   otherwise the queue's virtual slot 1 (the idle work) runs first. The
//   out slot is an uninitialized local in the original (ProcessMessage
//   writes it before it returns 1), 0 in ours.
// Win32::CTimer::Create (0x0060d040): (a, b, c) ret 0xc: with a creator
//   callback at +0x20: handle = callback(a, b, c) (stdcall) and
//   CWin32Handle::Set(this + 4, handle, 1); else CEvent::Create(a, b, 0, c)
//   on the event +0x1c and Set(this + 4, the event's handle (its +4 part's
//   +4, Folded_GetMember4), 0). EAX: Set's.
// Win32::CTimer::StartPeriodic (0x0060d3a0): (ms) ret 4 -> CTimer::Start
//   0x60d0a0(&due, ms, 0) with due = ms * 10000 (a 32-bit product, sign
//   extended to 64 bits: 100 ns units).

#include "game/globals.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CMessageQueue_ProcessMessage(void* self, void*,
                                                            std::uint32_t* quitCode);  // framework/win32_timer.cpp
std::uint32_t __fastcall Win32_CWin32Handle_Set(void* self, void* /*edx*/, std::uint32_t handle,
                                                std::uint32_t owned);  // framework/framework_small.cpp
std::uint32_t __fastcall Win32_CEvent_Create(void* self, void* /*edx*/, std::uint32_t security,
                                             std::uint32_t manualReset, std::uint32_t initialState,
                                             std::uint32_t name);  // framework/win32_synchronize.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);     // framework/folded_getters.cpp
std::uint32_t __fastcall Win32_CTimer_Start(framework::CTimer* self, void*, const std::int64_t* due,
                                            std::uint32_t period, std::uint32_t resume);  // framework/win32_timer.cpp

namespace {

constexpr std::uintptr_t kProcessMessage = 0x0060d740;  // Win32::CMessageQueue::ProcessMessage (original)
constexpr std::uintptr_t kHandleSet = 0x0060bf00;       // Win32::CWin32Handle::Set (verified)
constexpr std::uintptr_t kEventCreate = 0x0060c530;     // Win32::CEvent::Create (verified)
constexpr std::uintptr_t kGetMember4 = 0x00618250;      // Folded_GetMember4 (the handle of a CWin32Handle)
constexpr std::uintptr_t kTimerStart = 0x0060d0a0;      // Win32::CTimer::Start (original)
constexpr std::uint32_t kQuit = 1;                      // ProcessMessage's result that ends the loop
constexpr std::uint32_t kSlotIdle = 1;
constexpr std::uint32_t kHundredNsPerMs = 10000;

template <typename Target, typename... Args>
std::uint32_t CallThis(Target address, std::uint32_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uint32_t, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

std::uint32_t AddressOf(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

#pragma pack(push, 1)
struct TimerFields {
    std::uint32_t vtable;    // +0x00
    std::uint32_t handle_part[6];  // +0x04 the CWin32Handle part (Set's this)
    std::uint32_t event;     // +0x1c the CEvent the timer signals without a callback
    std::uint32_t creator;   // +0x20 a callback that creates the timer's handle (stdcall (a, b, c)), or 0
};
#pragma pack(pop)
static_assert(offsetof(TimerFields, event) == 0x1c);
static_assert(offsetof(TimerFields, creator) == 0x20);

}  // namespace

// Purpose: The message loop: handles messages until the quit message
// comes; returns its exit code.
std::uint32_t __fastcall Win32_CMessageQueue_Run(void* self, void*) {
    std::uint32_t result = AddressOf(self);
    while (CallThis(S3RE_CALL(kProcessMessage, Win32_CMessageQueue_ProcessMessage), AddressOf(self),
                    AddressOf(&result)) != kQuit) {
    }
    return result;
}

// Purpose: The message loop of a thread with idle work: runs the idle work
// whenever no message is waiting.
std::uint32_t __fastcall Win32_CMessageQueue_RunWithIdle(void* self, void*) {
    std::uint32_t result = 0;
    for (;;) {
        MSG message;
        if (g_importPeekMessageA.get()(&message, nullptr, 0, 0, PM_NOREMOVE) != 0) {
            if (CallThis(S3RE_CALL(kProcessMessage, Win32_CMessageQueue_ProcessMessage), AddressOf(self),
                         AddressOf(&result)) == kQuit) {
                return result;
            }
        } else {
            const auto* vtable = *static_cast<const std::uint32_t* const*>(self);
            CallThis(vtable[kSlotIdle], AddressOf(self));
        }
    }
}

// Purpose: Creates the timer's Windows object: through its creator callback
// if it has one, else as its event.
std::uint32_t __fastcall Win32_CTimer_Create(TimerFields* self, void*, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c) {
    const std::uint32_t handlePart = AddressOf(self->handle_part);
    if (self->creator != 0) {
        using CreatorFn = std::uint32_t(__stdcall*)(std::uint32_t, std::uint32_t, std::uint32_t);
        const std::uint32_t handle = reinterpret_cast<CreatorFn>(static_cast<std::uintptr_t>(self->creator))(a, b, c);
        return CallThis(S3RE_CALL(kHandleSet, Win32_CWin32Handle_Set), handlePart, handle, 1);
    }
    CallThis(S3RE_CALL(kEventCreate, Win32_CEvent_Create), self->event, a, b, 0, c);
    const std::uint32_t handle = CallThis(S3RE_CALL(kGetMember4, Folded_GetMember4), self->event + 4);
    return CallThis(S3RE_CALL(kHandleSet, Win32_CWin32Handle_Set), handlePart, handle, 0);
}

// Purpose: Starts the timer to fire every `ms` milliseconds (the first time
// after `ms`).
std::uint32_t __fastcall Win32_CTimer_StartPeriodic(TimerFields* self, void*, std::uint32_t ms) {
    const auto product = static_cast<std::int32_t>(ms * kHundredNsPerMs);
    const std::int64_t due = product;
    return CallThis(S3RE_CALL(kTimerStart, Win32_CTimer_Start), AddressOf(self), AddressOf(&due), ms, 0);
}

using LoopFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using TimerCreateFn = std::uint32_t(__fastcall*)(TimerFields* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                 std::uint32_t c);
using StartPeriodicFn = std::uint32_t(__fastcall*)(TimerFields* self, void* edx, std::uint32_t ms);

S3RE_HOOK(0x0060d6b0, Win32_CMessageQueue_Run, LoopFn, Original_Win32_CMessageQueue_Run, Win32_CMessageQueue_Run);
S3RE_HOOK(0x0060d6d0, Win32_CMessageQueue_RunWithIdle, LoopFn, Original_Win32_CMessageQueue_RunWithIdle,
          Win32_CMessageQueue_RunWithIdle);
S3RE_HOOK(0x0060d040, Win32_CTimer_Create, TimerCreateFn, Original_Win32_CTimer_Create, Win32_CTimer_Create);
S3RE_HOOK(0x0060d3a0, Win32_CTimer_StartPeriodic, StartPeriodicFn, Original_Win32_CTimer_StartPeriodic,
          Win32_CTimer_StartPeriodic);

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// On a fake object (a buffer): ProcessMessage, Start, CWin32Handle::Set,
// CEvent::Create and the handle getter are recording stubs (ProcessMessage
// writes a value into its out slot and returns 1 after a random number of
// calls; Start records the due time it is passed by value), PeekMessageA's
// import slot points at a fake that answers from a script, the idle slot
// and the creator callback record. Compared: EAX, the buffer, the stub
// calls (out-slot and due-time pointers left out) and the fake calls. Run's
// original is called at its address with its bytes put back (see
// OriginalRunBytes).

namespace {

// Run's loop jumps back to 0x60d6b4, inside the five bytes the hook's jump
// overwrote, so its Detours trampoline can't run the original: for the
// test the original eight bytes (push ecx; push esi; mov esi, ecx; lea eax,
// [esp+4]) are put back and the function is called at its address.
class OriginalRunBytes {
public:
    OriginalRunBytes() {
        std::memcpy(saved_, reinterpret_cast<const void*>(kRunAddress), sizeof(saved_));
        test::WriteCode(kRunAddress, kOriginal, sizeof(kOriginal));
    }
    ~OriginalRunBytes() { test::WriteCode(kRunAddress, saved_, sizeof(saved_)); }
    OriginalRunBytes(const OriginalRunBytes&) = delete;
    OriginalRunBytes& operator=(const OriginalRunBytes&) = delete;
    static LoopFn Function() { return reinterpret_cast<LoopFn>(kRunAddress); }

private:
    static constexpr std::uintptr_t kRunAddress = 0x0060d6b0;
    static constexpr std::uint8_t kOriginal[8] = {0x51, 0x56, 0x8b, 0xf1, 0x8d, 0x44, 0x24, 0x04};
    std::uint8_t saved_[8] = {};
};

std::vector<std::uint32_t>* g_timerLog = nullptr;
std::uint32_t g_peekScript = 0;  // bit n: the n-th PeekMessageA sees a message
std::uint32_t g_peekCount = 0;
std::uint32_t g_processLeft = 0;

int __stdcall FakePeek(void* message, void* window, std::uint32_t first, std::uint32_t last, std::uint32_t remove) {
    g_timerLog->insert(g_timerLog->end(), {0x9eeu, AddressOf(window), first, last, remove, message != nullptr});
    const std::uint32_t n = g_peekCount++;
    return (n >= 31 || (g_peekScript >> n & 1) != 0) ? TRUE : FALSE;
}
std::uint32_t __fastcall FakeIdle(void*, void*) {
    g_timerLog->push_back(0x1d1eu);
    return 0;
}
std::uint32_t __stdcall FakeCreator(std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    g_timerLog->insert(g_timerLog->end(), {0xc7eu, a, b, c});
    return a ^ b ^ c ^ 0x5a5a;
}
const std::uintptr_t kFakeQueueVtable[2] = {0, reinterpret_cast<std::uintptr_t>(&FakeIdle)};

struct TimerOutcome {
    std::uint32_t eax = 0;
    std::vector<std::uint8_t> image;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
};

TimerOutcome RunTimer(const std::vector<std::uint8_t>& start, std::uint32_t which, std::uint32_t processCalls,
                      const std::uint32_t* args, LoopFn run, LoopFn runIdle, TimerCreateFn create,
                      StartPeriodicFn periodic) {
    TimerOutcome out;
    out.image = start;
    std::uint8_t* image = out.image.data();
    const auto base = reinterpret_cast<std::uintptr_t>(image);
    g_timerLog = &out.log;
    g_peekCount = 0;
    g_processLeft = processCalls;
    auto* timer = reinterpret_cast<TimerFields*>(image);
    timer->vtable = AddressOf(kFakeQueueVtable);
    if (timer->creator != 0) {
        timer->creator = AddressOf(reinterpret_cast<const void*>(&FakeCreator));
    }
    const PeekMessageAImport fake = &FakePeek;
    test::PatchBytes(g_importPeekMessageA.address(), &fake, sizeof(fake));
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(image));
        std::vector<std::uint32_t>* log = &out.log;
        stubs.Install<1, kProcessMessage>([log](CGameData*, std::uint32_t, const std::uint32_t* a) {
            auto* slot = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(a[0]));
            if (g_processLeft == 0) {
                *slot = 0x51075107u;
                return 1u;
            }
            --g_processLeft;
            log->push_back(0x9900u + g_processLeft);
            return g_processLeft % 3 == 0 ? 2u : 0u;
        });
        stubs.Install<3, kTimerStart>([log](CGameData*, std::uint32_t, const std::uint32_t* a) {
            std::uint32_t due[2];
            std::memcpy(due, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(a[0])), sizeof(due));
            log->insert(log->end(), {0x57a7u, due[0], due[1]});
            return 0x57a7u;
        });
        stubs.Install<2, kHandleSet>([](CGameData*, std::uint32_t, const std::uint32_t* a) { return a[0] + 1; });
        stubs.Install<4, kEventCreate>();
        stubs.Install<0, kGetMember4>([](CGameData* world, std::uint32_t self, const std::uint32_t*) {
            return (AddressOf(world) + self) * 3 + 7;  // from the absolute ECX (the event is outside the buffer)
        });
        switch (which) {
        case 0:
            if (run == nullptr) {
                OriginalRunBytes original;
                out.eax = OriginalRunBytes::Function()(image, nullptr);
            } else {
                out.eax = run(image, nullptr);
            }
            break;
        case 1:
            out.eax = runIdle(image, nullptr);
            break;
        case 2:
            out.eax = create(timer, nullptr, args[0], args[1], args[2]);
            break;
        default:
            out.eax = periodic(timer, nullptr, args[0]);
            break;
        }
        out.calls = stubs.Take();
    }
    test::UnpatchBytes(g_importPeekMessageA.address());
    for (test::StubCall& c : out.calls) {
        if (c.callee == kProcessMessage || c.callee == kTimerStart) {
            c.args[0] = 0;  // a local's address (its contents are in the log)
        }
        const std::uintptr_t self = base + c.self;
        if (self < base || self >= base + out.image.size()) {
            c.self = static_cast<std::uint32_t>(self);
        }
    }
    if (which == 0 && out.eax == static_cast<std::uint32_t>(base)) {
        out.eax = 0x7415;  // `this` (each run's own buffer)
    }
    std::uint32_t vtable = 0;
    std::memcpy(image, &vtable, 4);
    std::memcpy(image + offsetof(TimerFields, creator), &vtable, 4);
    g_timerLog = nullptr;
    return out;
}

int CompareTimers(test::Context& ctx, LoopFn run, LoopFn runIdle, TimerCreateFn create, StartPeriodicFn periodic,
                  int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        std::vector<std::uint8_t> start(0x40);
        rng.Fill(start.data(), start.size());
        auto* timer = reinterpret_cast<TimerFields*>(start.data());
        timer->creator = rng.Chance(1, 2) ? 0 : 1;
        timer->event = rng.Next32() | 0x80000000u;
        const std::uint32_t which = rng.Below(4);
        const std::uint32_t processCalls = rng.Below(6);
        g_peekScript = rng.Next32();
        const std::uint32_t ms = rng.Chance(1, 2) ? rng.Below(2000) : rng.Next32();
        const std::uint32_t args[3] = {which == 3 ? ms : rng.Next32(), rng.Next32(), rng.Next32()};
        const TimerOutcome expected =
            RunTimer(start, which, processCalls, args, nullptr,
                     Original_Win32_CMessageQueue_RunWithIdle, Original_Win32_CTimer_Create,
                     Original_Win32_CTimer_StartPeriodic);
        const TimerOutcome actual = RunTimer(start, which, processCalls, args, run, runIdle, create, periodic);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same = S3RE_EXPECT(expected.image == actual.image) && same;
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        same = S3RE_EXPECT(expected.calls == actual.calls) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: function %u", i, which);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: the due time without the sign extension.
std::uint32_t __fastcall WrongStartPeriodic(TimerFields* self, void*, std::uint32_t ms) {
    const std::int64_t due = static_cast<std::uint32_t>(ms * kHundredNsPerMs);
    return CallThis(kTimerStart, AddressOf(self), AddressOf(&due), ms, 0);
}

// Wrong: Set's last argument always 1.
std::uint32_t __fastcall WrongCreate(TimerFields* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    if (self->creator != 0) {
        return Win32_CTimer_Create(self, edx, a, b, c);
    }
    CallThis(kEventCreate, self->event, a, b, 0, c);
    return CallThis(kHandleSet, AddressOf(self->handle_part), CallThis(kGetMember4, self->event + 4), 1);
}

}  // namespace

S3RE_TEST(Win32TimerQueue_MatchOriginal) {
    CompareTimers(ctx, &Win32_CMessageQueue_Run, &Win32_CMessageQueue_RunWithIdle, &Win32_CTimer_Create,
                  &Win32_CTimer_StartPeriodic, 2000);
}

S3RE_TEST(Win32TimerQueue_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareTimers(probe, &Win32_CMessageQueue_Run, &Win32_CMessageQueue_RunWithIdle, &WrongCreate,
                              &WrongStartPeriodic, 400) > 0);
}

}  // namespace s3re::game
