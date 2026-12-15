// The frame drawer's surface set-up (Dirk\DrawInitSurfaces.cpp; source
// file names from the asserts): CDrawer::ShowTextScreen.
//
// CDrawer::ShowTextScreen (0x0042dbb0): thiscall (CSurface* surface,
//   std::string text by value) ret 14h: the surface's DC
//   (IDirectDrawSurface::GetDC, COM slot 0x44 of +8, repeated until it
//   returns DD_OK: DDERR_WASSTILLDRAWING at once, other results after
//   CSurface::CheckResult(hr, "CSurface::DDGetDC") 0x5bf2e0, which restores
//   lost surfaces and throws for failures); SetBkMode(dc, TRANSPARENT)
//   (VERIFY "SetBkMode (hDC, TRANSPARENT)", DrawInitSurfaces.cpp line 28:
//   Win32::ThrowWin32Error 0x610de0 with GetLastError() and an empty
//   message whose allocator byte is the low byte of `surface`);
//   DrawTextA(dc, the text (or the static empty one), -1, (0, 0,
//   g_displayWidth, g_displayHeight), DT_WORDBREAK); ReleaseDC (slot 0x68)
//   through CheckResult("CSurface::DDReleaseDC"), once more when that says
//   DDERR_SURFACELOST; DoFlip (0x42cd70); the text destroyed (split, erase,
//   then the buffer freed or its count decremented, the fields left as they
//   are: the parameter dies). EAX: 0 without a buffer, the buffer pointer
//   when only the count was decremented, else operator delete's.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_gdi.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
// Types of the declarations below.
struct CDrawer;
}  // namespace s3re::game

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::int32_t __fastcall DirectX_CSurface_CheckResult(void* self, void*, std::int32_t hr, const char* where);  // graphics/directx_surface.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error, const msvc6::String* location);  // framework/win32_throwers.cpp
std::uint32_t __fastcall CDrawer_DoFlip(CDrawer* self, void*);  // graphics/drawer_flip.cpp

namespace {

using framework::CSimpleSurface;
using msvc6::String;

constexpr std::uintptr_t kCheckResult = 0x005bf2e0;     // DirectX::CSurface::CheckResult(hr, where)
constexpr std::uintptr_t kDoFlip = 0x0042cd70;          // CDrawer::DoFlip
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;  // Win32::ThrowWin32Error (ECX text, EDX file, line, error, msg)
constexpr std::int32_t kWasStillDrawing = static_cast<std::int32_t>(0x8876021c);
constexpr std::int32_t kSurfaceLost = static_cast<std::int32_t>(0x887601c2);
constexpr std::uint32_t kSurfaceGetDC = 0x44;      // IDirectDrawSurface::GetDC
constexpr std::uint32_t kSurfaceReleaseDC = 0x68;  // IDirectDrawSurface::ReleaseDC
constexpr std::int32_t kTransparent = 1;           // TRANSPARENT
constexpr std::uint32_t kWordBreak = 0x10;         // DT_WORDBREAK
constexpr std::uint32_t kLineSetBkMode = 28;       // DrawInitSurfaces.cpp
constexpr std::uint8_t kRefCountFrozen = 0xff;

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using GetDCFn = std::int32_t(__stdcall*)(void* surface, void** dc);
using ReleaseDCFn = std::int32_t(__stdcall*)(void* surface, void* dc);

template <typename Fn>
Fn Method(const void* object, std::uint32_t offset) {
    return *reinterpret_cast<Fn const*>(*static_cast<const std::uint8_t* const*>(object) + offset);
}

std::int32_t CheckResult(void* surface, std::int32_t hr, const char* where) {
    return S3RE_CALL(kCheckResult, DirectX_CSurface_CheckResult)(surface, nullptr, hr, where);
}

std::int32_t ReleaseDC(void* surface, void* dc) {
    void* const iface = static_cast<CSimpleSurface*>(surface)->surface;
    return CheckResult(surface, Method<ReleaseDCFn>(iface, kSurfaceReleaseDC)(iface, dc), texts::kDDReleaseDC.c_str());
}

// The by-value parameter's destructor as inlined at the end (0x42dda0..):
// split and erase(0, npos), then the buffer released without clearing the
// fields. Returns the EAX it leaves.
std::uint32_t DestroyParameter(String* text) {
    msvc6::detail::Erase(text, 0, msvc6::detail::Npos());
    char* const ptr = text->ptr;
    if (ptr == nullptr) {
        return 0;
    }
    auto& count = reinterpret_cast<std::uint8_t&>(ptr[-1]);
    if (count != 0 && count != kRefCountFrozen) {
        --count;
        return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(ptr));
    }
    return msvc6::GameOperatorDelete(ptr - 1);
}

}  // namespace

std::uint32_t __fastcall CDrawer_ShowTextScreen(void* self, void* edx, void* surface, String text);
using ShowTextScreenFn = decltype(&CDrawer_ShowTextScreen);

S3RE_HOOK(0x0042dbb0, CDrawer_ShowTextScreen, ShowTextScreenFn, Original_CDrawer_ShowTextScreen,
          CDrawer_ShowTextScreen);

// Purpose: shows a full-screen text (probably the start-up and network
// status messages) on a surface through GDI and flips it to the screen.
std::uint32_t __fastcall CDrawer_ShowTextScreen(void* self, void* /*edx*/, void* surface, String text) {
    RECT rect{0, 0, g_displayWidth, g_displayHeight};
    void* dc = nullptr;
    std::int32_t hr;
    do {
        void* const iface = static_cast<CSimpleSurface*>(surface)->surface;
        hr = Method<GetDCFn>(iface, kSurfaceGetDC)(iface, &dc);
        if (hr == 0) {
            break;
        }
        if (hr != kWasStillDrawing) {
            hr = CheckResult(surface, hr, texts::kDDGetDC.c_str());
        }
    } while (hr != 0);
    if (g_importSetBkMode.get()(dc, kTransparent) == 0) {
        String message{};
        message.allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(surface));
        const std::uint32_t error = g_importGetLastError.get()();
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(texts::kSetBkModeTransparent, texts::kDrawInitSurfacesFile,
                                                              kLineSetBkMode, error, &message);
    }
    g_importDrawTextA.get()(dc, msvc6::detail::CStr(&text), -1, &rect, kWordBreak);
    if (ReleaseDC(surface, dc) == kSurfaceLost) {
        ReleaseDC(surface, dc);
    }
    S3RE_CALL_AS(kDoFlip, CDrawer_DoFlip, ThisFn)(self, nullptr);
    return DestroyParameter(&text);
}


#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the surface's IDirectDrawSurface is a fake (GetDC writes a DC and
// returns scripted results, ReleaseDC too), the GDI imports test::FakeGdi
// (with failures), CheckResult, DoFlip and ThrowWin32Error recording stubs
// (CheckResult passes some results on, ThrowWin32Error returns, so both
// versions run on). Compared: the logs, EAX (as kinds: 0, the buffer, a
// delete), the text's buffer.
// ---------------------------------------------------------------------------

namespace {

struct ShowRun {
    std::vector<std::uint32_t> log;
    std::vector<std::uint32_t> gdi;
    std::uint32_t eax = 0;
    std::uint8_t buffer[0x48] = {};
};

std::vector<std::uint32_t>* g_showLog = nullptr;
std::vector<std::int32_t> g_showResults;
std::size_t g_showNext = 0;

std::int32_t ShowResult() {
    return g_showNext < g_showResults.size() ? g_showResults[g_showNext++] : 0;
}

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::int32_t __stdcall FakeGetDC(void* iface, void** dc) {
    g_showLog->insert(g_showLog->end(), {0x44, Word(iface)});
    *dc = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x5dc00000u + g_showNext));
    return ShowResult();
}

std::int32_t __stdcall FakeReleaseDC(void* iface, void* dc) {
    g_showLog->insert(g_showLog->end(), {0x68, Word(iface), Word(dc)});
    return ShowResult();
}

ShowRun RunShow(ShowTextScreenFn fn, std::uint64_t seed, const std::vector<std::int32_t>& results,
                const std::uint8_t* buffer, const String& text) {
    ShowRun run;
    std::memcpy(run.buffer, buffer, sizeof(run.buffer));
    String parameter = text;
    if (parameter.ptr != nullptr) {
        parameter.ptr = reinterpret_cast<char*>(run.buffer + 1);
    }
    static void* vtable[0x6c / 4] = {};
    vtable[kSurfaceGetDC / 4] = reinterpret_cast<void*>(&FakeGetDC);
    vtable[kSurfaceReleaseDC / 4] = reinterpret_cast<void*>(&FakeReleaseDC);
    struct FakeInterface {
        void** vtable;
    } iface{vtable};
    CSimpleSurface surface{};
    surface.surface = &iface;
    g_showLog = &run.log;
    g_showResults = results;
    g_showNext = 0;
    const std::uint32_t surfaceWord = Word(&surface);
    {
        test::FakeGdi gdi(seed, /*failures=*/true);
        gdi.Install();
        test::CalleeStubs stubs;
        stubs.SetWorld(nullptr);
        stubs.Install<2, kCheckResult>([&run, surfaceWord](CGameData*, std::uint32_t self, const std::uint32_t* a) {
            run.log.insert(run.log.end(),
                           {0xcc, self - surfaceWord, a[0],
                            static_cast<std::uint32_t>(std::strlen(reinterpret_cast<const char*>(a[1])))});
            const std::int32_t pick = ShowResult();
            return (pick & 1) != 0 ? a[0] : 0u;
        });
        stubs.Install<0, kDoFlip>([&run](CGameData*, std::uint32_t self, const std::uint32_t*) {
            run.log.insert(run.log.end(), {0xf1, self});
            return 0u;
        });
        stubs.Install<3, kThrowWin32Error>([&run](CGameData*, std::uint32_t self, const std::uint32_t* a) {
            const auto* const message = reinterpret_cast<const String*>(a[2]);
            run.log.insert(run.log.end(),
                           {0x7e, static_cast<std::uint32_t>(std::strlen(reinterpret_cast<const char*>(self))), a[0],
                            a[1], message->allocator, Word(message->ptr), message->len});
            return 0u;
        });
        run.eax = fn(reinterpret_cast<void*>(0x1234), nullptr, &surface, parameter);
        run.gdi = gdi.log();
    }
    // EAX by kind: 0, the text's buffer, anything else (operator delete's).
    const std::uint32_t bufferWord = Word(run.buffer + 1);
    run.eax = run.eax == 0 ? 0 : run.eax == bufferWord ? 1 : 2;
    const std::uint32_t ifaceWord = Word(&iface);
    for (std::uint32_t& w : run.log) {
        if (w == ifaceWord) {
            w = 0x1f1f;
        }
    }
    g_showLog = nullptr;
    return run;
}

void CompareShow(test::Context& ctx, ShowTextScreenFn candidate, int cases) {
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        std::uint8_t buffer[0x48];
        rng.Fill(buffer, sizeof(buffer));
        String text{};
        text.allocator = static_cast<std::uint8_t>(rng.Next32());
        // Shared or frozen-like counts only: an unshared buffer would be
        // freed with operator delete (the emulator spec covers that path).
        static const std::uint8_t kCounts[] = {1, 2, 3, 0xfe};
        buffer[0] = kCounts[rng.Below(4)];
        text.len = rng.Below(0x40);
        text.res = text.len + rng.Below(4);
        for (std::uint32_t i = 0; i < text.len; ++i) {
            buffer[1 + i] = static_cast<std::uint8_t>(rng.Range(1, 255));
        }
        buffer[1 + text.len] = 0;
        text.ptr = rng.Chance(1, 8) ? nullptr : reinterpret_cast<char*>(buffer + 1);
        if (text.ptr == nullptr) {
            text.len = 0;
            text.res = 0;
        }
        std::vector<std::int32_t> results(16);
        static const std::int32_t kCodes[] = {0, 0, 0, kWasStillDrawing, kSurfaceLost, 1, -1};
        for (std::int32_t& r : results) {
            r = kCodes[rng.Below(7)];
        }
        const std::uint64_t seed = (static_cast<std::uint64_t>(rng.Next32()) << 32) | rng.Next32();
        const ShowRun a = RunShow(Original_CDrawer_ShowTextScreen, seed, results, buffer, text);
        const ShowRun b = RunShow(candidate, seed, results, buffer, text);
        bool same = S3RE_EXPECT(a.log == b.log);
        same = S3RE_EXPECT(a.gdi == b.gdi) && same;
        same = S3RE_EXPECT(a.eax == b.eax) && same;
        same = S3RE_EXPECT(std::memcmp(a.buffer, b.buffer, sizeof(a.buffer)) == 0) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", n);
            break;
        }
    }
}

// Wrong: skips one scripted result before starting (a call too many).
std::uint32_t __fastcall WrongShowTextScreen(void* self, void* edx, void* surface, String text) {
    ShowResult();
    return CDrawer_ShowTextScreen(self, edx, surface, text);
}

}  // namespace

S3RE_TEST(ShowTextScreen_MatchesOriginal) {
    CompareShow(ctx, &CDrawer_ShowTextScreen, 3000);
}

S3RE_TEST(ShowTextScreen_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareShow(probe, &WrongShowTextScreen, 1000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
