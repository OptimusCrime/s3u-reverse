// cmy::impuls::Now (0x0059f2b0; Credits/cmy_scanning.cpp's range; s5): the
// clock of the credits' impulse timer, nothing but the linker's import
// thunk `jmp dword ptr [GetTickCount]` (0x6550b4). Its callers 0x5a3fc0
// and 0x5a4160 (credits_view.cpp) pass the value to the timer.
//
// Detours can't hook a `jmp [import slot]` (it would hook KERNEL32's
// GetTickCount itself); hooks.cpp patches such a hook itself
// (docs/reimplementation_notes.md, the import-thunk entry; stubs-s1).

#include "game/globals.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstdint>

namespace s3re::game {

namespace {

using NowFn = std::uint32_t(__stdcall*)();

}  // namespace

// Purpose: The milliseconds since Windows started (GetTickCount), the
// credits animation's clock.
std::uint32_t __stdcall CmyImpuls_Now() {
    return g_importGetTickCount.get()();  // jmp [0x6550b4]
}
S3RE_HOOK(0x0059f2b0, CmyImpuls_Now, NowFn, Original_CmyImpuls_Now, CmyImpuls_Now);

// ---------------------------------------------------------------------------
// Tests: the original thunk (the copy of `jmp [slot]` the hook made) and
// ours, with the import slot pointing at a recorder.

namespace {

unsigned g_clockCalls = 0;

std::uint32_t __stdcall ClockRecorder() {
    ++g_clockCalls;
    return 0x7105C000u + g_clockCalls * 17;
}

struct ClockOutcome {
    std::uint32_t eax;
    unsigned calls;
    bool operator==(const ClockOutcome& other) const { return eax == other.eax && calls == other.calls; }
};

ClockOutcome RunClock(NowFn fn) {
    g_clockCalls = 0;
    const std::uint32_t eax = fn();
    return {eax, g_clockCalls};
}

void CompareClock(test::Context& ctx, bool wrong) {
    const auto recorder = reinterpret_cast<std::uintptr_t>(&ClockRecorder);
    test::PatchBytes(g_importGetTickCount.address(), &recorder, 4);
    const ClockOutcome expected = RunClock(Original_CmyImpuls_Now);
    ClockOutcome actual = RunClock(&CmyImpuls_Now);
    if (wrong) {  // wrong: the clock read twice
        actual = RunClock(&CmyImpuls_Now);
        CmyImpuls_Now();
        actual.calls = g_clockCalls;
    }
    test::UnpatchBytes(g_importGetTickCount.address());
    if (!S3RE_EXPECT(expected == actual && expected.calls == 1)) {
        ctx.Fail(__FILE__, __LINE__, "  eax 0x%08x vs 0x%08x, %u vs %u calls", expected.eax, actual.eax,
                 expected.calls, actual.calls);
    }
}

}  // namespace

S3RE_TEST(CmyImpulsNow_MatchOriginal) {
    // Original_ is a copy of the thunk (FF 25 = jmp dword ptr [imm32]), not KERNEL32's code.
    const auto* original = reinterpret_cast<const std::uint8_t*>(Original_CmyImpuls_Now);
    S3RE_EXPECT(original[0] == 255 && original[1] == 37);  // FF 25: jmp dword ptr [slot]
    CompareClock(ctx, false);
}

S3RE_TEST(CmyImpulsNow_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareClock(probe, true);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game
