// Menus::CDrawThread (Dirk\dialog.cpp): the draw thread's small helpers.
//
// CDrawThread::SignalFrameDone (0x0042c810): thiscall (): Win32::CEvent::Set
//   (0x42cf80) on the event at +0x64 (mov ecx, [ecx+0x64]; jmp Set): tells
//   the logic thread that the draw data was taken. EAX = Set's.

#include "game/graphics/draw_thread_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "msvc6/virtual_class.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CEvent_Set(framework::CEvent* self, void*);  // framework/win32_synchronize.cpp

namespace {

constexpr std::uintptr_t kEventSet = 0x0042cf80;  // Win32::CEvent::Set (thiscall)

using gfx::CDrawThread;


}  // namespace

void __fastcall CDrawThread_SignalFrameDone(gfx::CDrawThread* self, void* edx);
using SignalFrameDoneFn = decltype(&CDrawThread_SignalFrameDone);

S3RE_HOOK(0x0042c810, CDrawThread_SignalFrameDone, decltype(&CDrawThread_SignalFrameDone), Original_CDrawThread_SignalFrameDone,
          CDrawThread_SignalFrameDone);

// Purpose: tells the logic thread that the draw thread has taken the
// current draw data (so it may fill the next one).
void __fastcall CDrawThread_SignalFrameDone(gfx::CDrawThread* self, void* /*edx*/) {
    self->frame_done->Set();
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: CEvent::Set stubbed (records its ECX, returns a value of it).
// ---------------------------------------------------------------------------

namespace {

struct SetCall {
    std::uint32_t eax;
    std::vector<test::StubCall> calls;
};

SetCall RunSignal(SignalFrameDoneFn fn, CDrawThread* thread) {
    test::CalleeStubs stubs;
    stubs.SetWorld(nullptr);
    stubs.Install<0, kEventSet>([](game::CGameData*, std::uint32_t self, const std::uint32_t*) {
        return self ^ 0x5e7u;
    });
    SetCall out;
    out.eax = (fn(thread, nullptr), 0u);
    out.calls = stubs.Take();
    return out;
}

void CompareSignal(test::Context& ctx, SignalFrameDoneFn candidate, int cases) {
    msvc6::ObjectBytes<CDrawThread> thread{};
    for (int n = 0; n < cases; ++n) {
        ctx.rng().Fill(thread.get(), sizeof(thread));
        const SetCall a = RunSignal(Original_CDrawThread_SignalFrameDone, thread.get());
        const SetCall b = RunSignal(candidate, thread.get());
        if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT(a.calls == b.calls)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", n);
            break;
        }
    }
}

// Wrong: sets the event at +0x60.
std::uint32_t __fastcall WrongSignalFrameDone(void* self, void* /*edx*/) {
    void* const event = *reinterpret_cast<void**>(static_cast<std::uint8_t*>(self) + 0x60);  // raw-ok: deliberately wrong
    return S3RE_CALL(kEventSet, Win32_CEvent_Set)(reinterpret_cast<framework::CEvent*>(event), nullptr);
}

}  // namespace

S3RE_TEST(DrawThreadSignal_MatchesOriginal) {
    CompareSignal(ctx, test::AnyFunction(&CDrawThread_SignalFrameDone), 200);
}

S3RE_TEST(DrawThreadSignal_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareSignal(probe, reinterpret_cast<SignalFrameDoneFn>(&WrongSignalFrameDone), 50);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
