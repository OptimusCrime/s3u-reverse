// Tests of landscape_surface.cpp (CLandscapeSurface::Create,
// SetBlitFunction) and landscape_render.cpp (RenderTerrain).
//
// Create: a surface whose DirectDraw interface is a fake with
// GetSurfaceDesc (pixel masks RGB565, RGB555 or odd ones); COffscreenSurface
// ::Create, DDBlt, CheckResult (passing the HRESULT through, so the retry
// after DDERR_SURFACELOST runs) and LandscapeTexturePointer (handing out
// six images, one per texture type, with RLE words from a few colours) are
// recording stubs; the real TextureRleData / TextureExtraByte /
// FindOrAddColour run. Compared: the four tables, the three globals, the
// stub calls (stack addresses left out, DDBlt's DDBLTFX by its two set
// fields), the desc calls and EAX.
//
// RenderTerrain: the surface with texture blocks of random texels (type
// byte per block), a random shade table and a draw data buffer with cells
// whose lifts never put two vertices exactly 8 apart (that divides by
// zero, as in the game); Lock is a stub that hands out a pixel buffer and
// pitch, CheckResult passes through, Unlock is a fake COM slot. Compared:
// the pixel buffer, the surface's bytes, the calls and DebugLog.

#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/same_stack.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace s3re::game {

using framework::CLandscapeSurface;

std::uint32_t __fastcall CLandscapeSurface_Create(CLandscapeSurface* self, void* edx, std::int32_t width,
                                                  std::int32_t height, framework::CSimpleSurface* target, std::int32_t left,
                                                  std::int32_t top, std::int32_t right, std::int32_t bottom);
framework::SurfaceCopyFn __fastcall CLandscapeSurface_SetBlitFunction(CLandscapeSurface* self, void* edx,
                                                                       framework::SurfaceCopyFn fn);
void __fastcall CLandscapeSurface_RenderTerrain(CLandscapeSurface* self, void* edx, const DrawDataView* data);
using CreateFn = decltype(&CLandscapeSurface_Create);
using SetBlitFunctionFn = decltype(&CLandscapeSurface_SetBlitFunction);
using RenderTerrainFn = decltype(&CLandscapeSurface_RenderTerrain);
extern CreateFn Original_CLandscapeSurface_Create;
extern SetBlitFunctionFn Original_CLandscapeSurface_SetBlitFunction;
extern RenderTerrainFn Original_CLandscapeSurface_RenderTerrain;

namespace {

constexpr std::uintptr_t kOffscreenCreate = 0x005bfaf0;
constexpr std::uintptr_t kDDBlt = 0x005bf0c0;
constexpr std::uintptr_t kCheckResult = 0x005bf2e0;
constexpr std::uintptr_t kLandscapeTexturePointer = 0x005face0;
constexpr std::uintptr_t kSurfaceLock = 0x005bf050;
constexpr std::uint32_t kSurfaceLost = 0x887601c2;

// --- a fake IDirectDrawSurface: GetSurfaceDesc (slot 22) and Unlock (32) ---

struct FakeSurfaceScript {
    test::Rng rng{0};
    std::uint32_t masks[3] = {};  // red, green, blue
    std::vector<std::uint32_t> log;
    std::uint32_t base = 0;
};
FakeSurfaceScript* g_surfaceScript = nullptr;

std::uint32_t Hresult() {
    return g_surfaceScript->rng.Chance(1, 4) ? kSurfaceLost : 0;
}

std::int32_t __stdcall FakeGetSurfaceDesc(void* /*surface*/, std::uint8_t* desc) {
    const std::uint8_t* const bytes = desc;
    std::uint32_t sum = 0;
    for (int i = 0; i < 108; ++i) {
        sum = sum * 31 + bytes[i];
    }
    g_surfaceScript->log.insert(g_surfaceScript->log.end(), {0x58u, sum});
    std::memcpy(desc + 0x58, g_surfaceScript->masks, sizeof(g_surfaceScript->masks));
    return static_cast<std::int32_t>(Hresult());
}

std::int32_t __stdcall FakeUnlock(void* /*surface*/, void* rect) {
    g_surfaceScript->log.insert(g_surfaceScript->log.end(),
                                {0x80u, reinterpret_cast<std::uint32_t>(rect) - g_surfaceScript->base});
    return static_cast<std::int32_t>(Hresult());
}

void* const* FakeSurfaceVtable() {
    static void* vtable[40] = {};
    vtable[0x58 / 4] = reinterpret_cast<void*>(&FakeGetSurfaceDesc);
    vtable[0x80 / 4] = reinterpret_cast<void*>(&FakeUnlock);
    return vtable;
}

// Stack addresses differ between the two runs: left out of the stub calls.
void ClearArgs(std::vector<test::StubCall>& calls, std::uintptr_t callee, std::size_t arg) {
    for (test::StubCall& call : calls) {
        if (call.callee == callee) {
            call.args[arg] = 0;
        }
    }
}

// --- Create ------------------------------------------------------------------

constexpr std::uint8_t kImageTypes[] = {1, 2, 3, 4, 5, 7};
constexpr std::size_t kImageBytes = 0x9000;

struct CreateFixture {
    std::uint8_t object[0xa8];
    std::vector<std::uint8_t> images = std::vector<std::uint8_t>(kImageBytes * 6);
    std::uint32_t textureImage[217];
    void* iface[1];
};

struct CreateResult {
    std::uint32_t eax = 0;
    std::uint8_t object[0xa8];
    std::vector<std::uint8_t> t94, t9c, ta0, ta4;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    std::uint8_t globals[12 + 0x18 + 240];
};

CreateResult RunCreate(CreateFn fn, CreateFixture& fx, const std::uint32_t* masks, std::uint64_t seed,
                       const std::int32_t* args) {
    CreateResult out;
    std::vector<std::uint8_t> t94(0x364 + 16), t9c(1000000), ta0(0x202 + 16), ta4(0x10000 + 16);
    test::Rng fill(seed ^ 0x5eed);
    fill.Fill(t9c.data(), 0x40000);
    fill.Fill(ta0.data(), ta0.size());
    fill.Fill(ta4.data(), ta4.size());
    std::uint8_t object[0xa8];
    std::memcpy(object, fx.object, sizeof(object));
    auto* surface = reinterpret_cast<CLandscapeSurface*>(object);
    fx.iface[0] = const_cast<void**>(FakeSurfaceVtable());
    surface->surface = reinterpret_cast<ddraw::Surface*>(fx.iface);
    surface->table94 = t94.data();
    surface->table9c = t9c.data();
    surface->colours = ta0.data();
    surface->tableA4 = ta4.data();
    FakeSurfaceScript script;
    script.rng = test::Rng(seed);
    std::memcpy(script.masks, masks, sizeof(script.masks));
    g_surfaceScript = &script;
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(object));
        stubs.Install<2, kOffscreenCreate>([&](CGameData*, std::uint32_t, const std::uint32_t*) {
            return script.rng.Next32();
        });
        stubs.Install<5, kDDBlt>([&](CGameData*, std::uint32_t, const std::uint32_t* a) {
            const auto* fxBytes = reinterpret_cast<const std::uint32_t*>(a[4]);
            script.log.insert(script.log.end(), {0xb17u, fxBytes[0], fxBytes[0x50 / 4]});
            return script.rng.Next32();
        });
        stubs.Install<2, kCheckResult>([](CGameData*, std::uint32_t, const std::uint32_t* a) { return a[0]; });
        stubs.Install<2, kLandscapeTexturePointer>([&](CGameData*, std::uint32_t, const std::uint32_t* a) {
            *reinterpret_cast<std::uint32_t*>(a[0]) = fx.textureImage[a[1] < 217 ? a[1] : 0];
            return a[0];
        });
        out.eax = fn(surface, nullptr, args[0], args[1], test::AnyPointer(static_cast<std::uintptr_t>(args[2])), args[3], args[4],
                     args[5], args[6]);
        out.calls = stubs.Take();
    }
    g_surfaceScript = nullptr;
    ClearArgs(out.calls, kDDBlt, 4);
    ClearArgs(out.calls, kLandscapeTexturePointer, 0);
    // The texture starts relative to the texel buffer.
    for (std::size_t i = 0; i < 217; ++i) {
        std::uint32_t p;
        std::memcpy(&p, t94.data() + 4 * i, 4);
        p -= reinterpret_cast<std::uint32_t>(t9c.data());
        std::memcpy(t94.data() + 4 * i, &p, 4);
    }
    surface->surface = nullptr;
    surface->table94 = surface->table9c = surface->colours = surface->tableA4 = nullptr;
    std::memcpy(out.object, object, sizeof(object));
    out.t94 = t94;
    out.t9c = t9c;
    out.ta0 = ta0;
    out.ta4 = ta4;
    out.log = script.log;
    std::memcpy(out.globals, &g_pixelMasks, 12);
    std::memcpy(out.globals + 12, &g_pixelFormat, 0x18);
    std::memcpy(out.globals + 12 + 0x18, &g_playerColours, 240);
    return out;
}

void CompareCreate(test::Context& ctx, CreateFn candidate, int cases) {
    std::uint8_t saved[12 + 0x18 + 240];
    std::memcpy(saved, &g_pixelMasks, 12);
    std::memcpy(saved + 12, &g_pixelFormat, 0x18);
    std::memcpy(saved + 12 + 0x18, &g_playerColours, 240);
    auto fx = std::make_unique<CreateFixture>();
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(fx->object, sizeof(fx->object));
        rng.Fill(fx->images.data(), fx->images.size());
        std::uint16_t colours[8];
        const std::uint32_t colourCount = 1 + rng.Below(7);
        for (std::uint32_t i = 0; i < colourCount; ++i) {
            colours[i] = static_cast<std::uint16_t>(rng.Next32());
        }
        colours[colourCount] = 0;
        for (std::size_t k = 0; k < 6; ++k) {
            std::uint8_t* image = fx->images.data() + kImageBytes * k;
            const std::uint8_t extra = static_cast<std::uint8_t>(1 + rng.Below(4));
            image[4] = extra;
            image[5] = kImageTypes[k];
            const std::size_t rle = (5 + extra + 1) & ~std::size_t{1};
            for (std::size_t i = rle; i + 1 < kImageBytes; i += 2) {
                const std::uint16_t c = colours[rng.Below(colourCount + 1)];
                std::memcpy(image + i, &c, 2);
            }
        }
        // Types 1 and 5 take 16 KB of texels each: at most a few (the buffer holds 1,000,000 bytes).
        std::uint32_t expensive = rng.Below(4);
        static const std::uint32_t kCheap[] = {1, 2, 3, 5, 5};
        for (std::size_t i = 0; i < 217; ++i) {
            std::uint32_t k = kCheap[rng.Below(5)];
            if (expensive != 0 && rng.Chance(1, 40)) {
                k = rng.Chance(1, 2) ? 0 : 4;
                --expensive;
            }
            fx->textureImage[i] = reinterpret_cast<std::uint32_t>(fx->images.data()) + kImageBytes * k;
        }
        static const std::uint32_t kMasks[][3] = {{0xf800, 0x7e0, 0x1f}, {0x7c00, 0x3e0, 0x1f}, {0xf800, 0x3e0, 0x1f},
                                                  {0x7c00, 0x7e0, 0x3e}, {0xf800, 0x7e0, 0x7c00}};
        std::uint32_t masks[3];
        std::memcpy(masks, kMasks[rng.Below(5)], sizeof(masks));
        if (rng.Chance(1, 8)) {
            masks[0] = rng.Next32() & 0xffff;
        }
        const std::int32_t args[7] = {rng.Range(1, 3000), rng.Range(41, 3000), static_cast<std::int32_t>(rng.Next32()),
                                      rng.Range(-50, 200), rng.Range(-50, 200), rng.Range(0, 2000), rng.Range(0, 2000)};
        const std::uint64_t seed = rng.Next64();
        // (The stubs record ECX, for 0x5face0 a fixed address, relative to RunCreate's local object.)
        const auto [a, b] = test::RunBothOnSameStack(Original_CLandscapeSurface_Create, candidate, [&](CreateFn fn) {
            std::memcpy(&g_pixelMasks, saved, 12);
            return RunCreate(fn, *fx, masks, seed, args);
        });
        bool same = S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT_MEM_EQ(a.object, b.object, sizeof(a.object));
        same &= S3RE_EXPECT(a.t94 == b.t94);
        same &= S3RE_EXPECT(a.t9c == b.t9c);
        same &= S3RE_EXPECT(a.ta0 == b.ta0);
        same &= S3RE_EXPECT(a.ta4 == b.ta4);
        same &= S3RE_EXPECT(a.log == b.log);
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT_MEM_EQ(a.globals, b.globals, sizeof(a.globals));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: masks %#x %#x %#x", n, masks[0], masks[1], masks[2]);
            break;
        }
    }
    std::memcpy(&g_pixelMasks, saved, 12);
    std::memcpy(&g_pixelFormat, saved + 12, 0x18);
    std::memcpy(&g_playerColours, saved + 12 + 0x18, 240);
}

// Wrong: the shades of the RGB555 format use the RGB565 green clamp.
std::uint32_t __fastcall WrongCreate(CLandscapeSurface* self, void* edx, std::int32_t width, std::int32_t height,
                                     framework::CSimpleSurface* target, std::int32_t left, std::int32_t top, std::int32_t right,
                                     std::int32_t bottom) {
    const std::uint32_t eax = CLandscapeSurface_Create(self, edx, width, height, target, left, top, right, bottom);
    static_cast<std::uint16_t*>(self->tableA4)[0x80 * 3 + 127] ^= 1;
    return eax;
}

// --- RenderTerrain -------------------------------------------------------------

constexpr std::size_t kBlocks = 8;
constexpr std::size_t kBlockBytes = 0x8000;
constexpr std::size_t kTexelMargin = 1 << 20;
constexpr std::size_t kPixelBytes = 1835008;  // more than 660 rows of the largest pitch
constexpr std::size_t kPixelMargin = 262144;  // rows above the surface (a negative apex row) and below
constexpr std::uint8_t kTerrains[] = {0x10, 0x30, 0x60, 0x61, 0x62, 0x63, 0x19, 0x1a, 0x1b, 0x00, 0x01,
                                      0x02, 0x03, 0x14, 0x41, 0x11, 0x21, 0x23, 0x81, 0x17, 0x91, 0x15,
                                      0x51, 0x70, 0x16, 0xa0, 0x18, 0x1c, 0x12, 0x22};

struct RenderFixture {
    std::uint8_t object[0xa8];
    // Texels are read far outside a texture for steep triangles of random data: a wide margin both sides.
    std::vector<std::uint8_t> blocks = std::vector<std::uint8_t>(kBlocks * kBlockBytes + 2 * kTexelMargin);
    std::vector<std::uint8_t> shades = std::vector<std::uint8_t>(0x10000 + 0x2000);
    std::vector<std::uint8_t> data = std::vector<std::uint8_t>(sizeof(DrawDataView));
    std::uint8_t* table94[217];
    void* iface[1];
    std::int32_t pitch = 0;
};

struct RenderResult {
    std::vector<std::uint8_t> pixels;
    std::uint8_t object[0xa8];
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    std::vector<DebugLogCall> logs;
};

RenderResult RunRender(RenderTerrainFn fn, RenderFixture& fx, std::uint64_t seed) {
    RenderResult out;
    out.pixels.assign(kPixelBytes + 2 * kPixelMargin, 0xcd);
    std::uint8_t object[0xa8];
    std::memcpy(object, fx.object, sizeof(object));
    auto* surface = reinterpret_cast<CLandscapeSurface*>(object);
    fx.iface[0] = const_cast<void**>(FakeSurfaceVtable());
    surface->surface = reinterpret_cast<ddraw::Surface*>(fx.iface);
    surface->table94 = fx.table94;
    surface->tableA4 = fx.shades.data();
    FakeSurfaceScript script;
    script.rng = test::Rng(seed);
    script.base = reinterpret_cast<std::uint32_t>(out.pixels.data());
    g_surfaceScript = &script;
    std::uint8_t* const pixels = out.pixels.data() + kPixelMargin;
    DebugLogRecorder logs;
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(object));
        stubs.Install<3, kSurfaceLock>([&](CGameData*, std::uint32_t, const std::uint32_t* a) {
            auto* desc = reinterpret_cast<std::uint8_t*>(a[1]);
            std::uint32_t size = 0;
            std::memcpy(&size, desc, 4);
            script.log.insert(script.log.end(), {0x10cu, size});
            std::memcpy(desc + 0x10, &fx.pitch, 4);
            const std::uint8_t* p = pixels;
            std::memcpy(desc + 0x24, &p, 4);
            return script.rng.Next32();
        });
        stubs.Install<2, kCheckResult>([](CGameData*, std::uint32_t, const std::uint32_t* a) { return a[0]; });
        fn(surface, nullptr, reinterpret_cast<const DrawDataView*>(fx.data.data()));
        out.calls = stubs.Take();
    }
    out.logs = logs.Take();
    g_surfaceScript = nullptr;
    ClearArgs(out.calls, kSurfaceLock, 1);
    surface->surface = nullptr;
    surface->table94 = surface->tableA4 = nullptr;
    std::memcpy(out.object, object, sizeof(object));
    out.log = script.log;
    return out;
}

void FillRender(test::Rng& rng, RenderFixture& fx) {
    rng.Fill(fx.object, sizeof(fx.object));
    auto* surface = reinterpret_cast<CLandscapeSurface*>(fx.object);
    surface->height = rng.Chance(1, 2) ? rng.Range(41, 120) : rng.Range(300, 700);
    surface->origin_x = rng.Chance(2, 3) ? 8 : rng.Range(0, 19);
    surface->origin_y = rng.Chance(2, 3) ? 31 : rng.Range(0, 59);
    rng.Fill(fx.blocks.data(), fx.blocks.size());
    static const std::uint8_t kTypes[] = {1, 2, 5, 3, 0};
    for (std::size_t b = 0; b < kBlocks; ++b) {
        fx.blocks[kTexelMargin + b * kBlockBytes] = rng.Chance(1, 6) ? static_cast<std::uint8_t>(rng.Next32()) : kTypes[rng.Below(5)];
    }
    for (std::size_t i = 0; i < 217; ++i) {
        fx.table94[i] = fx.blocks.data() + kTexelMargin + kBlockBytes * rng.Below(kBlocks);
    }
    rng.Fill(fx.shades.data(), fx.shades.size());
    fx.pitch = 600 + 2 * rng.Range(0, 899);
    auto* data = reinterpret_cast<DrawDataView*>(fx.data.data());
    rng.Fill(fx.data.data(), 0x500);
    data->view_x = rng.Range(-300, 300);
    data->view_y = rng.Range(-300, 300);
    auto nearBy = [&](std::int32_t v) {
        switch (rng.Below(4)) {
        case 0:
        case 1:
            return v;
        case 2:
            return v + rng.Range(-40, 40);
        default:
            return v + rng.Range(-2000, 2000);
        }
    };
    data->drawn_view_x = nearBy(data->view_x);
    data->drawn_view_y = nearBy(data->view_y);
    data->grid_x = rng.Range(0, 49);
    switch (rng.Below(3)) {
    case 0:
        data->grid_y = rng.Range(-60, -1);
        break;
    case 1:
        data->grid_y = rng.Range(0, 2 * surface->height);
        break;
    default:
        data->grid_y = rng.Range(0, surface->height - 1);
        break;
    }
    data->visible_columns = rng.Range(9, 21);
    data->visible_rows = rng.Range(10, 15);
    const bool high = rng.Chance(1, 2);
    std::uint8_t terrains[5];
    const std::uint32_t terrainCount = 1 + rng.Below(5);
    for (std::uint32_t i = 0; i < terrainCount; ++i) {
        terrains[i] = kTerrains[rng.Below(sizeof(kTerrains))];
    }
    for (int c = 0; c < 40; ++c) {
        for (int r = 0; r < 20; ++r) {
            DrawCell& cell = data->cells[c][r];
            cell.lift = static_cast<std::uint8_t>(rng.Below(8) + (high && rng.Chance(3, 10) ? 20 : 0));
            cell.shading = static_cast<std::uint8_t>(rng.Next32());
            cell.terrain = terrains[rng.Below(terrainCount)];
            cell.direction = static_cast<std::uint8_t>(rng.Next32() & (rng.Chance(1, 10) ? 0xff : 0x7f));
        }
    }
}

void CompareRender(test::Context& ctx, RenderTerrainFn candidate, int cases) {
    const std::uint32_t savedWidth = g_screenWidth;
    const std::uint32_t savedHeight = g_screenHeight;
    const std::int32_t savedMode = g_displayMode;
    auto fx = std::make_unique<RenderFixture>();
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        FillRender(rng, *fx);
        g_screenWidth = rng.Chance(1, 2) ? 100 + rng.Below(1000) : (rng.Chance(1, 2) ? 640 : 800);
        g_screenHeight = rng.Chance(1, 2) ? 100 + rng.Below(700) : (rng.Chance(1, 2) ? 480 : 600);
        g_displayMode = rng.Range(1, 3);
        const std::uint64_t seed = rng.Next64();
        const RenderResult a = RunRender(Original_CLandscapeSurface_RenderTerrain, *fx, seed);
        const RenderResult b = RunRender(candidate, *fx, seed);
        bool same = S3RE_EXPECT(a.pixels == b.pixels);
        same &= S3RE_EXPECT_MEM_EQ(a.object, b.object, sizeof(a.object));
        same &= S3RE_EXPECT(a.log == b.log);
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT(a.logs == b.logs);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", n);
            break;
        }
    }
    g_screenWidth = savedWidth;
    g_screenHeight = savedHeight;
    g_displayMode = savedMode;
}

// Wrong: the changed bit of the cells is ignored.
void __fastcall WrongRender(CLandscapeSurface* self, void* edx, const DrawDataView* data) {
    auto* cells = const_cast<DrawDataView*>(data);
    std::vector<std::uint8_t> saved;
    for (int c = 0; c < 40; ++c) {
        for (int r = 0; r < 20; ++r) {
            saved.push_back(cells->cells[c][r].direction);
            cells->cells[c][r].direction &= 0x7f;
        }
    }
    CLandscapeSurface_RenderTerrain(self, edx, data);
    std::size_t i = 0;
    for (int c = 0; c < 40; ++c) {
        for (int r = 0; r < 20; ++r) {
            cells->cells[c][r].direction = saved[i++];
        }
    }
}

}  // namespace

S3RE_TEST(CLandscapeSurface_Create_MatchesOriginal) {
    CompareCreate(ctx, &CLandscapeSurface_Create, 60);
}
S3RE_TEST(CLandscapeSurface_Create_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareCreate(probe, &WrongCreate, 10);
    S3RE_EXPECT(probe.failures() > 0);
}
S3RE_TEST(CLandscapeSurface_SetBlitFunction_MatchesOriginal) {
    for (int i = 0; i < 200; ++i) {
        std::uint8_t a[0xa8];
        std::uint8_t b[0xa8];
        ctx.rng().Fill(a, sizeof(a));
        std::memcpy(b, a, sizeof(b));
        const auto fn = reinterpret_cast<framework::SurfaceCopyFn>(ctx.rng().Next32());
        const framework::SurfaceCopyFn ea =
            Original_CLandscapeSurface_SetBlitFunction(reinterpret_cast<CLandscapeSurface*>(a), nullptr, fn);
        const framework::SurfaceCopyFn eb = CLandscapeSurface_SetBlitFunction(reinterpret_cast<CLandscapeSurface*>(b), nullptr, fn);
        if (!S3RE_EXPECT(ea == eb) || !S3RE_EXPECT_MEM_EQ(a, b, sizeof(a))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            break;
        }
    }
}
S3RE_TEST(CLandscapeSurface_RenderTerrain_MatchesOriginal) {
    CompareRender(ctx, &CLandscapeSurface_RenderTerrain, 400);
}
S3RE_TEST(CLandscapeSurface_RenderTerrain_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareRender(probe, &WrongRender, 100);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game
