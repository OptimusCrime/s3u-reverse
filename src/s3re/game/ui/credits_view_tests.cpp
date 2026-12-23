// In-process tests of CreditsView::Init and Draw (credits_view.cpp): a fake
// DirectDraw surface interface (GetSurfaceDesc, GetDC, ReleaseDC record
// their calls and return scripted HRESULTs) and recording stubs for
// CSurface::CheckResult, cmy::impuls::Now (a fixed time), Timer::Update /
// Restart, _t_Scroller::Draw and CreditsText::Load (the file name by
// contents). The original and ours run on identical views; compared: the
// call logs and the view's fields.

#include "game/framework/framework_layout.h"
#include "game/ui/credits_text.h"
#include "msvc6/virtual_class.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game::credits {

using framework::CSurface;

using InitFn = std::uint32_t(__fastcall*)(CreditsView* self, void* edx, CSurface* surface);
using ViewFn = void(__fastcall*)(CreditsView* self, void* edx);
void __fastcall Credits_CreditsView_Init(CreditsView* self, void* edx, CSurface* surface);
extern decltype(&Credits_CreditsView_Init) Original_Credits_CreditsView_Init;
extern ViewFn Original_Credits_CreditsView_Draw;
void __fastcall Credits_CreditsView_Draw(CreditsView* self, void* edx);

namespace {

constexpr std::int32_t kSurfaceLost = static_cast<std::int32_t>(0x887601c2);
constexpr std::int32_t kWasStillDrawing = static_cast<std::int32_t>(0x8876021c);

// The scripted interface: results drawn from its own Rng, calls logged.
struct FakeSurface {
    const void* const* vtable;
    test::Rng* rng;
    std::vector<std::uint32_t>* log;
};

std::int32_t Result(FakeSurface* self) {
    const std::int32_t results[] = {0, 0, 0, kWasStillDrawing, kSurfaceLost, 0x88760005};
    return results[self->rng->Below(6)];
}

std::int32_t __stdcall FakeGetSurfaceDesc(FakeSurface* self, std::uint8_t* desc) {
    self->log->push_back(0x58);
    self->log->insert(self->log->end(), reinterpret_cast<std::uint32_t*>(desc),
                      reinterpret_cast<std::uint32_t*>(desc) + 0x6c / 4);
    const std::uint32_t size[2] = {self->rng->Below(2048), self->rng->Below(2048)};
    std::memcpy(desc + 8, size, sizeof(size));
    return Result(self);
}

std::int32_t __stdcall FakeGetDC(FakeSurface* self, void** dc) {
    self->log->push_back(0x44);
    *dc = reinterpret_cast<void*>(static_cast<std::uintptr_t>(self->rng->Next32()));
    return Result(self);
}

std::int32_t __stdcall FakeReleaseDC(FakeSurface* self, void* dc) {
    self->log->push_back(0x68);
    self->log->push_back(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(dc)));
    return Result(self);
}

const void* const* FakeVtable() {
    static const void* vtable[0x70 / 4] = {};
    vtable[0x44 / 4] = reinterpret_cast<const void*>(&FakeGetDC);
    vtable[0x58 / 4] = reinterpret_cast<const void*>(&FakeGetSurfaceDesc);
    vtable[0x68 / 4] = reinterpret_cast<const void*>(&FakeReleaseDC);
    return vtable;
}

struct Outcome {
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    std::string loadedName;
    std::uint8_t view[sizeof(CreditsView)];
    std::uint8_t timer[sizeof(cmy::Timer)];
    std::uint32_t eax;
};

void Run(bool init, InitFn initFn, ViewFn drawFn, std::uint64_t seed, const msvc6::ObjectBytes<CreditsView>& start, Outcome& out) {
    test::Rng rng(seed);
    FakeSurface iface{FakeVtable(), &rng, &out.log};
    msvc6::ObjectBytes<CSurface> surface{};
    surface->surface = reinterpret_cast<ddraw::Surface*>(&iface);
    msvc6::ObjectBytes<Scroller> scroller{};
    msvc6::ObjectBytes<CreditsView> bytes = start;
    CreditsView& view = *bytes;
    view.surface = surface.get();
    view.text.scroller = scroller.get();
    test::Rng checkRng(seed ^ 0x5eed);
    test::CalleeStubs stubs;
    // CheckResult: 0, the HRESULT itself or DDERR_SURFACELOST.
    stubs.Install<2, 0x005bf2e0>([&](CGameData*, std::uint32_t, const std::uint32_t* args) {
        const std::uint32_t pick = checkRng.Below(3);
        return pick == 0 ? 0u : pick == 1 ? args[0] : static_cast<std::uint32_t>(kSurfaceLost);
    });
    stubs.Install<0, 0x0059f2b0>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 123456u; });
    stubs.Install<1, 0x0059f250>();
    stubs.Install<1, 0x0059f2a0>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 77u; });
    stubs.Install<2, 0x005a1bf0>();
    stubs.Install<4, 0x005a1f70>([&](CGameData*, std::uint32_t, const std::uint32_t* args) {
        out.loadedName = reinterpret_cast<const char*>(args[0]);
        return 1u;
    });
    out.eax = init ? initFn(&view, nullptr, surface.get()) : (drawFn(&view, nullptr), 0u);
    out.calls = stubs.Take();
    for (test::StubCall& call : out.calls) {
        // Pointers to each run's own objects: ECX relative to the view.
        call.self -= static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&view));
        if (call.callee == 0x005a1f70 || call.callee == 0x005bf2e0) {
            call.args[0] = call.callee == 0x005a1f70 ? 0 : call.args[0];  // the name: by contents above
        }
        if (call.callee == 0x0059f2b0) {
            call.self = 0;  // Now takes no ECX (GetTickCount)
        }
        if (call.callee == 0x005a1bf0) {
            call.args[1] = 0;  // the rectangle: a stack array of each frame
        }
    }
    view.surface = nullptr;
    view.text.scroller = nullptr;
    std::memcpy(out.view, &view, sizeof(view));
    std::memcpy(out.timer, &scroller->timer, sizeof(scroller->timer));
}

void CompareView(test::Context& ctx, InitFn initFn, ViewFn drawFn, int cases) {
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        msvc6::ObjectBytes<CreditsView> start;
        rng.Fill(&start, sizeof(start));
        const std::uint64_t seed = rng.Next64();
        const bool init = rng.Chance(1, 2);
        Outcome a{}, b{};
        Run(init, test::AnyFunction(Original_Credits_CreditsView_Init), Original_Credits_CreditsView_Draw, seed, start, a);
        Run(init, initFn, drawFn, seed, start, b);
        bool same = S3RE_EXPECT(a.log == b.log) && S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT_EQ(a.loadedName, b.loadedName) && S3RE_EXPECT_MEM_EQ(a.view, b.view, sizeof(a.view));
        same &= S3RE_EXPECT_MEM_EQ(a.timer, b.timer, sizeof(a.timer));
        if (init) {
            same &= S3RE_EXPECT_EQ(a.eax, b.eax);
        }
        if (!same) {
            for (std::size_t k = 0; k < a.calls.size() || k < b.calls.size(); ++k) {
                const test::StubCall none{};
                const test::StubCall& x = k < a.calls.size() ? a.calls[k] : none;
                const test::StubCall& y = k < b.calls.size() ? b.calls[k] : none;
                ctx.Fail(__FILE__, __LINE__, "  call %u: %06x %08x %08x %08x / %06x %08x %08x %08x",
                         static_cast<unsigned>(k), static_cast<unsigned>(x.callee), x.self, x.args[0], x.args[1],
                         static_cast<unsigned>(y.callee), y.self, y.args[0], y.args[1]);
            }
            ctx.Fail(__FILE__, __LINE__, "  case %d (%s)", i, init ? "Init" : "Draw");
            return;
        }
    }
}

std::uint32_t __fastcall WrongInit(CreditsView* self, void* edx, CSurface* surface) {
    Credits_CreditsView_Init(self, edx, surface);
    const std::uint32_t eax = 0;
    ++self->width;  // wrong
    return eax;
}

}  // namespace

S3RE_TEST(CreditsView_MatchOriginal) {
    CompareView(ctx, test::AnyFunction(&Credits_CreditsView_Init), &Credits_CreditsView_Draw, 2000);
}

S3RE_TEST(CreditsView_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareView(probe, &WrongInit, &Credits_CreditsView_Draw, 200);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game::credits
