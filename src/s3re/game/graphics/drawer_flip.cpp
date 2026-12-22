// CDrawer::DoFlip (0x0042cd70, between Dirk\dialog.cpp and Draw.cpp): shows
// the finished frame. thiscall (), no arguments; called at the end of the
// frame drawer 0x4b26c0 (whose caller ignores EAX).
//
// Inside `try { } catch (...) { DebugLog("CRASH in DoFlip %i", config byte
// +0x5a); throw; }`:
//   - config byte +0x5a (GameConfig::Byte5A 0x4122b0) clear: flips the
//     primary surface (DirectX::CFlipSurface::Flip 0x5bf710 on its
//     CFlipSurface part, primary + 4, with 0). EAX = Flip's.
//   - otherwise: the rect (0, 0, g_displayWidth, g_displayHeight); if config
//     byte +0x5c (Byte5C 0x4122e0) is set, waits for the vertical blank
//     (CDirectDraw::DDWaitForVerticalBlank 0x5bee00 (1, 0) on the drawer)
//     inside `try { } catch (DirectX::CDirectDrawException* e) { delete e
//     (slot 0 with 1, if not null); SetByte5C(0) (0x4122f0); }`, so a
//     failing wait turns the option off. Then the flip callback +0x5f6f8
//     (ECX = the draw surface +0x5f6c8, EDX = the back surface +0x5f6c4's
//     CSurface base (through its vbtable; 0 without a back surface), (1,
//     &rect, &rect): one rect, source = destination). EAX = the callback's.
//
// The catch (...) goes through msvc6::CatchAllCleanUpRethrow: the frames
// inside unwind first, then the DebugLog, then the same exception goes on,
// as in the original (b2-part4; was an SEH filter); the typed catch is a
// filter that matches like MSVC's handler (msvc6/catch_match.h) and an
// __except block.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/directx_draw.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/virtual_class.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
std::uint32_t __stdcall DirectX_ThrowIfDDFailed(std::int32_t hr, const char* where);  // graphics/directx_surface.cpp

namespace {

constexpr std::uintptr_t kFlip = 0x005bf710;                   // DirectX::CFlipSurface::Flip(flags) ret 4
constexpr std::uintptr_t kWaitForVerticalBlank = 0x005bee00;   // CDirectDraw::DDWaitForVerticalBlank(flags, event)
constexpr char kDirectDrawExceptionName[] = ".PAVCDirectDrawException@DirectX@@";
constexpr std::size_t kVsyncEnabled = 4;     // GameConfig::bytes58[4] (+0x5c): wait for the vertical blank
constexpr std::size_t kUseFlipCallback = 2;  // bytes58[2] (+0x5a): copy with the flip callback (else flip)
constexpr std::uint32_t kWaitBlankBegin = 1;  // DDWAITVB_BLOCKBEGIN

using FlipCallbackFn = std::uint32_t(__fastcall*)(void* destination, void* source, std::uint32_t count,
                                                  const RECT* sourceRects, const RECT* destinationRects);

int DirectDrawExceptionFilter(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(
        record, type_descriptor::kCDirectDrawExceptionPointer, kDirectDrawExceptionName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// 0x42cdd2..0x42cdde: the wait; a CDirectDrawException turns the option off.
void WaitForVerticalBlank(CDrawer* self) {
    void* caught = nullptr;
    __try {
        self->DDWaitForVerticalBlank(kWaitBlankBegin, 0);
    } __except (DirectDrawExceptionFilter(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
        g_config->bytes58[kVsyncEnabled] = 0;
    }
}

// The CSurface base of a surface object with a virtual base (vbtable[1]).
void* SurfaceBase(void* object) {
    if (object == nullptr) {
        return nullptr;
    }
    const auto* vbtable = *static_cast<const std::int32_t* const*>(object);
    return static_cast<std::uint8_t*>(object) + vbtable[1];
}

std::uint32_t Flip(CDrawer* self) {
    if (g_config->bytes58[kUseFlipCallback] == 0) {
        return S3RE_CALL(kFlip, DirectX_CFlipSurface_Flip)(&self->primary_surface->flip, nullptr, 0);
    }
    const RECT rect{0, 0, g_displayWidth, g_displayHeight};
    if (g_config->bytes58[kVsyncEnabled] != 0) {
        WaitForVerticalBlank(self);
    }
    return reinterpret_cast<FlipCallbackFn>(self->flip_callback)(self->draw_surface, SurfaceBase(self->back_surface),
                                                                 1, &rect, &rect);
}

void LogFlipCrash() {
    GameDebugLog(texts::kDoFlipCrash, static_cast<std::uint32_t>(g_config->bytes58[kUseFlipCallback]));
}

}  // namespace

std::uint32_t __fastcall CDrawer_DoFlip(CDrawer* self, void* edx);
using DoFlipFn = decltype(&CDrawer_DoFlip);

S3RE_HOOK(0x0042cd70, CDrawer_DoFlip, DoFlipFn, Original_CDrawer_DoFlip, CDrawer_DoFlip);

// Purpose: puts the finished frame on the screen: flips the primary surface,
// or copies the drawn picture with the blit function chosen for the pixel
// format (optionally after waiting for the vertical blank).
std::uint32_t __fastcall CDrawer_DoFlip(CDrawer* self, void* /*edx*/) {
    std::uint32_t result = 0;
    msvc6::CatchAllCleanUpRethrow([&] { result = Flip(self); }, [] { LogFlipCrash(); });
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

constexpr std::uintptr_t kThrowIfDDFailed = 0x00405d10;   // (hr, where) stdcall: throws CDirectDrawException
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory(name, file; line)

std::vector<std::uint32_t>* g_flipLog = nullptr;
std::uint32_t g_flipBase = 0;
int g_flipThrow = 0;  // 1: the callback throws a Win32 exception

std::uint32_t Rel(const void* p) {
    return p == nullptr ? 0 : reinterpret_cast<std::uint32_t>(p) - g_flipBase;
}

std::uint32_t __fastcall RecordFlip(void* destination, void* source, std::uint32_t count, const RECT* sourceRects,
                                    const RECT* destinationRects) {
    g_flipLog->insert(g_flipLog->end(), {0xf11b, Rel(destination), Rel(source), count,
                                         static_cast<std::uint32_t>(sourceRects == destinationRects)});
    const auto* r = reinterpret_cast<const std::uint32_t*>(sourceRects);
    g_flipLog->insert(g_flipLog->end(), r, r + 4);
    if (g_flipThrow == 1) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)("flip", "test", 1);
    }
    return 0x5eed0000u + count;
}

// The drawer and its surfaces in one block (filled with random bytes).
struct FlipMemory {
    msvc6::ObjectBytes<CDrawer> drawer;
    msvc6::ObjectBytes<framework::CPrimaryFlipSurfaceObject> primary;
    msvc6::ObjectBytes<framework::CSimpleSurface> draw;
    std::int32_t back[16];  // a surface object with a virtual base: [0] its vbtable
};

struct FlipWorld {
    std::unique_ptr<FlipMemory> memory = std::make_unique<FlipMemory>();
    std::int32_t vbtable[2] = {0, 0x14};
};

struct FlipResult {
    std::uint32_t eax = 0;
    bool threw = false;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> stubs;
    std::vector<DebugLogCall> logs;
    std::uint8_t configByte = 0;
};

bool RunGuarded(DoFlipFn fn, CDrawer* drawer, std::uint32_t* eax) {
    __try {
        *eax = fn(drawer, nullptr);
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}

FlipResult RunFlip(DoFlipFn fn, test::Rng& rng, std::uint64_t seed, std::uint8_t vsync, std::uint8_t useCallback,
                   int waitMode, bool backSurface) {
    FlipWorld w;
    test::Rng local(seed);
    FlipMemory& memory = *w.memory;
    local.Fill(&memory, sizeof(memory));
    CDrawer* const drawer = memory.drawer.get();
    g_flipBase = reinterpret_cast<std::uint32_t>(&memory);
    drawer->flip_callback = reinterpret_cast<void*>(&RecordFlip);
    drawer->primary_surface = memory.primary.get();
    drawer->draw_surface = memory.draw.get();
    drawer->back_surface = backSurface ? memory.back : nullptr;
    const std::int32_t* vbtable = w.vbtable;
    std::memcpy(memory.back, &vbtable, 4);
    g_config->bytes58[kVsyncEnabled] = vsync;
    g_config->bytes58[kUseFlipCallback] = useCallback;
    FlipResult result;
    std::vector<std::uint32_t> log;
    g_flipLog = &log;
    DebugLogRecorder logs;
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(&memory));
        stubs.Install<1, kFlip>([](CGameData*, std::uint32_t, const std::uint32_t* args) { return args[0] + 0x77; });
        stubs.Install<2, kWaitForVerticalBlank>([waitMode](CGameData*, std::uint32_t, const std::uint32_t*) {
            if (waitMode == 1) {
                S3RE_CALL(kThrowIfDDFailed, DirectX_ThrowIfDDFailed)(static_cast<std::int32_t>(0x88760001), "wait");
            }
            return 0u;
        });
        result.threw = RunGuarded(fn, drawer, &result.eax);
        result.stubs = stubs.Take();
    }
    result.log = log;
    result.logs = logs.Take();
    result.configByte = g_config->bytes58[kVsyncEnabled];
    g_flipLog = nullptr;
    (void)rng;
    return result;
}

void CompareFlip(test::Context& ctx, DoFlipFn candidate, int cases) {
    std::uint8_t saved[8];
    std::memcpy(saved, g_config->bytes58, sizeof(saved));
    const std::int32_t savedWidth = g_displayWidth;
    const std::int32_t savedHeight = g_displayHeight;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        const std::uint64_t seed = rng.Next32();
        const auto vsync = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : 1 + rng.Below(255));
        const auto useCallback = static_cast<std::uint8_t>(rng.Chance(1, 3) ? 0 : 1 + rng.Below(255));
        const int waitMode = static_cast<int>(rng.Below(2));
        const bool back = rng.Chance(3, 4);
        g_flipThrow = rng.Chance(1, 6) ? 1 : 0;
        g_displayWidth = static_cast<std::int32_t>(rng.Next32());
        g_displayHeight = static_cast<std::int32_t>(rng.Next32());
        const FlipResult a = RunFlip(Original_CDrawer_DoFlip, rng, seed, vsync, useCallback, waitMode, back);
        const FlipResult b = RunFlip(candidate, rng, seed, vsync, useCallback, waitMode, back);
        bool same = S3RE_EXPECT_EQ(a.threw, b.threw);
        if (!a.threw) {
            same &= S3RE_EXPECT_EQ(a.eax, b.eax);
        }
        same &= S3RE_EXPECT(a.log == b.log);
        same &= S3RE_EXPECT(a.stubs == b.stubs);
        same &= S3RE_EXPECT(a.logs == b.logs);
        same &= S3RE_EXPECT_EQ(a.configByte, b.configByte);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: vsync %u, callback %u, wait %d, back %d, throw %d", i, vsync,
                     useCallback, waitMode, back, g_flipThrow);
            break;
        }
    }
    g_flipThrow = 0;
    std::memcpy(g_config->bytes58, saved, sizeof(saved));
    g_displayWidth = savedWidth;
    g_displayHeight = savedHeight;
}

// Wrong: a failing wait leaves the option on.
std::uint32_t __fastcall WrongDoFlip(CDrawer* self, void* edx) {
    const std::uint8_t before = g_config->bytes58[kVsyncEnabled];
    const std::uint32_t eax = CDrawer_DoFlip(self, edx);
    g_config->bytes58[kVsyncEnabled] = before;
    return eax;
}

}  // namespace

S3RE_TEST(CDrawer_DoFlip_MatchesOriginal) {
    CompareFlip(ctx, &CDrawer_DoFlip, 400);
}
S3RE_TEST(CDrawer_DoFlip_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareFlip(probe, &WrongDoFlip, 400);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
