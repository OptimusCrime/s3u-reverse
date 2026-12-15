// The two dialogs that draw a map's preview picture (Dirk\netdialogs.cpp,
// b3-part2): CMapSelectDialog::Draw 0x00484260 and CBriefingDialog::Draw
// 0x0047a0c0. Both are vtable slot 10 of a CScreenGroup subobject
// (thunks 0x49ba80 / 0x49b3e0), thiscall (surface, rectA, rectB) ret 0Ch.
//
// The preview is chunk 4 of a map file (re/file_formats.md): a 12-byte
// header whose dword +8 is the width (0x100), then 256 x 256 RGB555
// pixels, row by row. It is drawn as a diamond: row y of the drawing is
// shifted right by (height - 1 - y) / 2 pixels, each pixel converted to
// RGB565 when the surface's red mask is 0xf800.
//
// CMapSelectDialog::Draw 0x00484260 (`this` = the subobject at +0x269c):
//   rect = Lobby_ScaleBy4(70, 35, 166, 99) 0x44c450 (stdcall; the original
//   sets ECX to this - 0x269c); CScreenGroup::Draw(this - 0x25e4)(surface,
//   a, b) 0x417480. Unless the dialog's map tab (this - 0x84) is 0 or 4:
//   chunk = mapFile(this - 0x4c)->GetChunk(4, 0) 0x4a60f0; when it is
//   there and 0x100 wide: CSurface::Lock(&rect, &desc, 0) 0x5bf050 (its
//   result ignored), the 256 x 256 picture drawn column by column, then
//   IDirectDrawSurface::Unlock (slot 0x80) checked with
//   CSurface::CheckResult(hr, "CSurface::DDUnlock") 0x5bf2e0, once more if
//   that gave DDERR_SURFACELOST. Then (also without a usable chunk)
//   mapFile->ReleaseChunk(4, 0) 0x4a6310. EAX: ReleaseChunk's, or the map
//   tab (0 / 4) when nothing was drawn.
//
// CBriefingDialog::Draw 0x0047a0c0 (`this` = the subobject at +0xaa4):
//   rect = Lobby_ScaleBy4(20, 87, 80, 127); CScreenGroup::Draw(this -
//   0x9ec)(surface, a, b); chunk = GameSettings(0x7a7a18).mapFile (+0x84,
//   getter 0x412340)->GetChunk(4, 0). With a 0x100-wide chunk: Lock, the
//   picture scaled down to 160 x 160 (source row r * 256 / 160, column
//   c * 256 / 160), row by row; otherwise: Lock, the 160 x 160 diamond
//   filled with 0, column by column. Then Unlock as above. The chunk is not
//   released (the original's). EAX: the last CheckResult's.
//
// The order of the stores matters only where pixels of the diamond overlap
// (a pitch smaller than the picture): kept as in the original.

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/ui_dialog_gdi.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>
#include <ddraw.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
std::uint32_t __fastcall CMapFile_ReleaseChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                               std::uint32_t subIndex);
std::uint8_t* __fastcall CMapFile_GetChunk(game::fileformats::CMapFile* self, void*, std::uint32_t type,
                                           std::uint32_t subIndex);
// framework/directx_draw.cpp
std::uint32_t __fastcall DirectX_CSurface_Lock(void* self, void*, void* rect, void* desc, std::uint32_t flags);
// framework/framework_small.cpp
std::uint32_t __stdcall Lobby_ScaleBy4_44c450(std::uint32_t* out, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                              std::uint32_t d);
// framework/game_config_fields.cpp
std::uint32_t __fastcall GetMemberDword84(const void* self, void*);
// graphics/directx_surface.cpp
std::int32_t __fastcall DirectX_CSurface_CheckResult(void* self, void*, std::int32_t hr, const char* where);
// ui/screen_element.cpp
std::uint32_t __fastcall CScreenGroup_Draw(void* self, void*, std::uint32_t surface, const RECT* rectA,
                                           const RECT* rectB);

namespace {

using ui::gdi::Surface;

constexpr std::uintptr_t kScaleBy4 = 0x0044c450;       // Lobby_ScaleBy4_44c450 (ours, stdcall)
constexpr std::uintptr_t kGroupDraw = 0x00417480;      // CScreenGroup::Draw (ours)
constexpr std::uintptr_t kGetMapFile = 0x00412340;     // GetMemberDword84 (ours): GameSettings' map file
constexpr std::uintptr_t kGetChunk = 0x004a60f0;       // Dirk::CMapFile::GetChunk (ours)
constexpr std::uintptr_t kReleaseChunk = 0x004a6310;   // Dirk::CMapFile::ReleaseChunk (ours)
constexpr std::uintptr_t kSurfaceLock = 0x005bf050;    // DirectX::CSurface::Lock (ours)

constexpr std::uint32_t kUnlockSlot = 0x80;  // IDirectDrawSurface::Unlock

// The map select dialog's fields, relative to the Draw subobject (+0x269c).
constexpr std::size_t kMapSelectGroup = 0x25e4;    // its CScreenGroup
constexpr std::size_t kMapSelectTab = 0x84;        // this - 0x84: the selected map tab
constexpr std::size_t kMapSelectFile = 0x4c;       // this - 0x4c: the selected map's Dirk::CMapFile*
constexpr std::uint32_t kTabNoPreview1 = 0;        // tabs without a preview (probably: none / random)
constexpr std::uint32_t kTabNoPreview2 = 4;

// The briefing dialog's, relative to its Draw subobject (+0xaa4).
constexpr std::size_t kBriefingGroup = 0x9ec;

constexpr std::uint32_t kPreviewChunk = 4;
constexpr std::size_t kChunkWidth = 8;         // the chunk header's width dword
constexpr std::size_t kChunkPixels = 0xc;      // the pixels follow the 12-byte header
constexpr std::uint32_t kPreviewWidth = 256;   // 0x100
constexpr std::int32_t kBriefingSize = 160;    // the briefing's scaled preview (0xa0)

constexpr std::uint32_t kRed565 = 0xf800;      // a 16-bit RGB565 surface's red mask
constexpr std::int32_t kSurfaceLost = ui::gdi::kSurfaceLost;

// The rectangles (before ScaleBy4).
constexpr std::uint32_t kMapSelectRect[4] = {70, 35, 166, 99};
constexpr std::uint32_t kBriefingRect[4] = {20, 87, 80, 127};

using UnlockFn = std::int32_t(__stdcall*)(std::uint32_t self, void* surface);

std::uint32_t Field(std::uintptr_t at) {
    return *reinterpret_cast<const std::uint32_t*>(at);  // raw-ok: dialog fields below the Draw subobject
}

// The ScaleBy4 rectangle (copied from its result, as the original does).
RECT ScaledRect(const std::uint32_t (&r)[4]) {
    std::uint32_t scaled[4];
    const std::uint32_t* result =
        reinterpret_cast<std::uint32_t*>(S3RE_CALL(kScaleBy4, Lobby_ScaleBy4_44c450)(scaled, r[0], r[1], r[2], r[3]));
    RECT rect;
    std::memcpy(&rect, result, sizeof(rect));
    return rect;
}

// RGB555 -> RGB565 on a 0xf800 surface.
std::uint16_t Convert(std::uint32_t pixel, const DDSURFACEDESC& desc) {
    if (desc.ddpfPixelFormat.dwRBitMask == kRed565) {
        pixel = (pixel & 0x1f) | ((pixel & 0x7fe0) << 1);
    }
    return static_cast<std::uint16_t>(pixel);
}

// The pixel (x, y) of a diamond of `height` rows: lPitch * y / 2 words per
// row (signed, truncated), shifted by (height - 1 - y) / 2.
std::uint16_t* DiamondPixel(const DDSURFACEDESC& desc, std::int32_t x, std::int32_t y, std::int32_t height) {
    const std::int32_t index = x + desc.lPitch * y / 2 + (height - 1 - y) / 2;
    return static_cast<std::uint16_t*>(desc.lpSurface) + index;
}

// Unlock, checked, once more after DDERR_SURFACELOST; CheckResult's result.
std::int32_t UnlockChecked(Surface* surface, void* pixels) {
    std::int32_t result = 0;
    for (int attempt = 0; attempt < 2; ++attempt) {
        const std::int32_t hr =
            ui::gdi::ComMethod<UnlockFn>(surface->interface_, kUnlockSlot)(surface->interface_, pixels);
        result = S3RE_CALL(ui::gdi::kSurfaceCheckResult, DirectX_CSurface_CheckResult)(surface, nullptr, hr,
                                                                                       texts::kDDUnlock.c_str());
        if (result != kSurfaceLost) {
            break;
        }
    }
    return result;
}

void Lock(std::uint32_t surface, RECT* rect, DDSURFACEDESC* desc) {
    S3RE_CALL(kSurfaceLock, DirectX_CSurface_Lock)(reinterpret_cast<void*>(surface), nullptr, rect, desc, 0);
}

}  // namespace

std::uint32_t __fastcall CMapSelectDialog_Draw(std::uintptr_t self, void* edx, std::uint32_t surface, std::uint32_t a,
                                               std::uint32_t b);
std::uint32_t __fastcall CBriefingDialog_Draw(std::uintptr_t self, void* edx, std::uint32_t surface, std::uint32_t a,
                                              std::uint32_t b);
using PreviewDrawFn = decltype(&CMapSelectDialog_Draw);

S3RE_HOOK(0x00484260, CMapSelectDialog_Draw, PreviewDrawFn, Original_CMapSelectDialog_Draw,
                     CMapSelectDialog_Draw);
S3RE_HOOK(0x0047a0c0, CBriefingDialog_Draw, PreviewDrawFn, Original_CBriefingDialog_Draw,
                     CBriefingDialog_Draw);

// Purpose: Draws the map selection dialog and, for a chosen map, its
// preview picture as a diamond next to the list.
std::uint32_t __fastcall CMapSelectDialog_Draw(std::uintptr_t self, void*, std::uint32_t surface, std::uint32_t a,
                                               std::uint32_t b) {
    RECT rect = ScaledRect(kMapSelectRect);
    S3RE_CALL(kGroupDraw, CScreenGroup_Draw)(reinterpret_cast<void*>(self - kMapSelectGroup), nullptr, surface,
                                             reinterpret_cast<const RECT*>(a), reinterpret_cast<const RECT*>(b));
    const std::uint32_t tab = Field(self - kMapSelectTab);
    if (tab == kTabNoPreview1 || tab == kTabNoPreview2) {
        return tab;
    }
    const std::uint32_t chunk = reinterpret_cast<std::uint32_t>(S3RE_CALL(kGetChunk, CMapFile_GetChunk)(
        reinterpret_cast<game::fileformats::CMapFile*>(Field(self - kMapSelectFile)), nullptr, kPreviewChunk, 0));
    if (chunk != 0 && Field(chunk + kChunkWidth) == kPreviewWidth) {
        DDSURFACEDESC desc;
        Lock(surface, &rect, &desc);
        const auto* pixels = reinterpret_cast<const std::uint16_t*>(chunk + kChunkPixels);
        const std::int32_t size = static_cast<std::int32_t>(kPreviewWidth);
        for (std::int32_t x = 0; x < size; ++x) {
            for (std::int32_t y = 0; y < size; ++y) {
                *DiamondPixel(desc, x, y, size) = Convert(pixels[y * size + x], desc);
            }
        }
        UnlockChecked(reinterpret_cast<Surface*>(static_cast<std::uintptr_t>(surface)), desc.lpSurface);
    }
    return S3RE_CALL(kReleaseChunk, CMapFile_ReleaseChunk)(
        reinterpret_cast<game::fileformats::CMapFile*>(Field(self - kMapSelectFile)), nullptr, kPreviewChunk, 0);
}

// Purpose: Draws the mission briefing dialog with a small preview picture
// of the mission's map (black when the map has none).
std::uint32_t __fastcall CBriefingDialog_Draw(std::uintptr_t self, void*, std::uint32_t surface, std::uint32_t a,
                                              std::uint32_t b) {
    RECT rect = ScaledRect(kBriefingRect);
    S3RE_CALL(kGroupDraw, CScreenGroup_Draw)(reinterpret_cast<void*>(self - kBriefingGroup), nullptr, surface,
                                             reinterpret_cast<const RECT*>(a), reinterpret_cast<const RECT*>(b));
    const std::uint32_t mapFile =
        S3RE_CALL(kGetMapFile, GetMemberDword84)(reinterpret_cast<const void*>(g_gameSettings.address()), nullptr);
    const std::uint32_t chunk = reinterpret_cast<std::uint32_t>(S3RE_CALL(kGetChunk, CMapFile_GetChunk)(
        reinterpret_cast<game::fileformats::CMapFile*>(mapFile), nullptr, kPreviewChunk, 0));
    DDSURFACEDESC desc;
    Lock(surface, &rect, &desc);
    if (chunk != 0 && Field(chunk + kChunkWidth) == kPreviewWidth) {
        const auto* pixels = reinterpret_cast<const std::uint16_t*>(chunk + kChunkPixels);
        const std::int32_t source = static_cast<std::int32_t>(kPreviewWidth);
        for (std::int32_t y = 0; y < kBriefingSize; ++y) {
            const std::int32_t row = y * source / kBriefingSize;
            for (std::int32_t x = 0; x < kBriefingSize; ++x) {
                const std::int32_t column = x * source / kBriefingSize;
                *DiamondPixel(desc, x, y, kBriefingSize) = Convert(pixels[row * source + column], desc);
            }
        }
    } else {
        for (std::int32_t x = 0; x < kBriefingSize; ++x) {
            for (std::int32_t y = 0; y < kBriefingSize; ++y) {
                *DiamondPixel(desc, x, y, kBriefingSize) = 0;
            }
        }
    }
    return static_cast<std::uint32_t>(
        UnlockChecked(reinterpret_cast<Surface*>(static_cast<std::uintptr_t>(surface)), desc.lpSurface));
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): `this` and the fields in the scene; the map file,
// the chunk (128 KB) and the surface pixels in static buffers. Every
// callee except ScaleBy4 (ours, run) is a recording stub: Lock fills the
// description (pitch small, odd or negative sometimes; red mask 0xf800 or
// 0x7c00; the pixels a fixed buffer), the fake surface's Unlock records a
// hash of the pixel buffer, CheckResult returns DDERR_SURFACELOST
// sometimes. The pixel buffers of the two runs are compared at the end.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x3000;          // the Draw subobject (fields below it)
constexpr std::size_t kSurfaceAt = 0x100;      // the CSurface
constexpr std::size_t kInterfaceAt = 0x140;    // its IDirectDrawSurface (fake vtable)
constexpr std::size_t kMapFileAt = 0x200;      // a CMapFile stand-in (never read)

constexpr std::size_t kChunkBytes = kChunkPixels + 2 * kPreviewWidth * kPreviewWidth;
constexpr std::size_t kPixelWords = 196608;   // the surface (words), the drawing starts in the middle
constexpr std::size_t kPixelOrigin = kPixelWords / 2;

std::uint8_t g_chunk[kChunkBytes];
std::uint16_t g_pixels[kPixelWords];
std::int32_t g_pitch = 0;
std::uint32_t g_redMask = 0;
bool g_chunkNull = false;

std::uint32_t N(std::uintptr_t v) { return scene::Norm(static_cast<std::uint32_t>(v)); }

std::uint32_t PixelHash() {
    std::uint32_t hash = 0x811c9dc5u;
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(g_pixels);
    for (std::size_t i = 0; i < sizeof(g_pixels); ++i) {
        hash = (hash ^ bytes[i]) * 16777619u;
    }
    return hash;
}

std::uint32_t __fastcall GroupDrawStub(std::uintptr_t self, void*, std::uint32_t surface, std::uint32_t a,
                                       std::uint32_t b) {
    scene::Log({static_cast<std::uint32_t>(kGroupDraw), N(self), N(surface), a, b});
    return scene::Current().rng.Next32();
}
std::uint32_t __fastcall GetMapFileStub(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kGetMapFile), static_cast<std::uint32_t>(self)});
    return scene::SceneAt(kMapFileAt);
}
std::uint32_t __fastcall GetChunkStub(std::uintptr_t self, void*, std::uint32_t id, std::uint32_t index) {
    scene::Log({static_cast<std::uint32_t>(kGetChunk), N(self), id, index});
    return g_chunkNull ? 0 : scene::Address(g_chunk);
}
std::uint32_t __fastcall ReleaseChunkStub(std::uintptr_t self, void*, std::uint32_t id, std::uint32_t index) {
    scene::Log({static_cast<std::uint32_t>(kReleaseChunk), N(self), id, index});
    return scene::Current().rng.Next32();
}
std::uint32_t __fastcall LockStub(std::uintptr_t self, void*, RECT* rect, DDSURFACEDESC* desc, std::uint32_t flags) {
    scene::Log({static_cast<std::uint32_t>(kSurfaceLock), N(self), static_cast<std::uint32_t>(rect->left),
                static_cast<std::uint32_t>(rect->top), static_cast<std::uint32_t>(rect->right),
                static_cast<std::uint32_t>(rect->bottom), flags});
    std::memset(desc, 0, sizeof(*desc));
    desc->dwSize = sizeof(*desc);
    desc->lPitch = g_pitch;
    desc->lpSurface = g_pixels + kPixelOrigin;
    desc->ddpfPixelFormat.dwRBitMask = g_redMask;
    return scene::Current().rng.Next32();
}
std::int32_t __fastcall CheckResultStub(Surface* self, void*, std::int32_t hr, const char* where) {
    scene::Log({static_cast<std::uint32_t>(ui::gdi::kSurfaceCheckResult), N(scene::Address(self)),
                static_cast<std::uint32_t>(hr), scene::Address(where)});
    test::Rng& rng = scene::Current().rng;
    return rng.Chance(1, 3) ? kSurfaceLost : static_cast<std::int32_t>(rng.Below(3));
}
std::int32_t __stdcall UnlockStub(std::uint32_t self, void* pixels) {
    scene::Log({0xc0800000u, N(self), N(scene::Address(pixels)) - scene::Address(g_pixels), PixelHash()});
    return scene::SometimesFails(scene::Current().rng);
}

void* g_unlockVtable[kUnlockSlot / 4 + 1];

void Compare(test::Context& ctx, PreviewDrawFn ours, PreviewDrawFn original, bool briefing, int cases) {
    test::ScopedJump j1(kGroupDraw, reinterpret_cast<const void*>(&GroupDrawStub));
    test::ScopedJump j2(kGetMapFile, reinterpret_cast<const void*>(&GetMapFileStub));
    test::ScopedJump j3(kGetChunk, reinterpret_cast<const void*>(&GetChunkStub));
    test::ScopedJump j4(kReleaseChunk, reinterpret_cast<const void*>(&ReleaseChunkStub));
    test::ScopedJump j5(kSurfaceLock, reinterpret_cast<const void*>(&LockStub));
    test::ScopedJump j6(ui::gdi::kSurfaceCheckResult, reinterpret_cast<const void*>(&CheckResultStub));
    g_unlockVtable[kUnlockSlot / 4] = reinterpret_cast<void*>(&UnlockStub);
    static std::uint8_t initial[scene::kSceneBytes];
    static std::uint16_t initialPixels[kPixelWords];
    static std::vector<std::uint16_t> pixelsA(kPixelWords);
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        fill.Fill(g_chunk, sizeof(g_chunk));
        fill.Fill(initialPixels, sizeof(initialPixels));
        g_chunkNull = fill.Chance(1, 6);
        std::uint32_t width = fill.Chance(5, 6) ? kPreviewWidth : fill.Next32();
        std::memcpy(g_chunk + kChunkWidth, &width, 4);
        const std::int32_t pitches[] = {0, 1, 2, 3, 7, 16, 64, 255, 320, -2, -5, -64};
        g_pitch = fill.Chance(1, 2) ? pitches[fill.Below(12)] : static_cast<std::int32_t>(fill.Below(330));
        g_redMask = fill.Chance(1, 2) ? kRed565 : 0x7c00;
        scene::Put32(kSurfaceAt + 8, scene::SceneAt(kInterfaceAt));
        scene::Put32(kInterfaceAt, scene::Address(g_unlockVtable));
        const std::uint32_t tabs[] = {0, 4, 1, 2, 3, 5};
        scene::Put32(kThis - kMapSelectTab, fill.Chance(1, 2) ? tabs[fill.Below(6)] : fill.Next32());
        scene::Put32(kThis - kMapSelectFile, scene::SceneAt(kMapFileAt));
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t surface = scene::SceneAt(kSurfaceAt);
        const std::uint32_t a = fill.Next32();
        const std::uint32_t b = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result ra = scene::Run(initial, options, [&] {
            std::memcpy(g_pixels, initialPixels, sizeof(g_pixels));
            return original(self, nullptr, surface, a, b);
        });
        std::memcpy(pixelsA.data(), g_pixels, sizeof(g_pixels));
        const scene::Result rb = scene::Run(initial, options, [&] {
            std::memcpy(g_pixels, initialPixels, sizeof(g_pixels));
            return ours(self, nullptr, surface, a, b);
        });
        if (!scene::Same(ctx, ra, rb, 0xffffffffu, briefing ? "CBriefingDialog_Draw" : "CMapSelectDialog_Draw", i) ||
            !S3RE_EXPECT_MEM_EQ(pixelsA.data(), g_pixels, sizeof(g_pixels))) {
            return;
        }
    }
}

// Wrong: the RGB565 conversion shifted by one more bit.
std::uint32_t __fastcall WrongMapSelectDraw(std::uintptr_t self, void* edx, std::uint32_t surface, std::uint32_t a,
                                            std::uint32_t b) {
    const std::uint32_t result = CMapSelectDialog_Draw(self, edx, surface, a, b);
    if (g_redMask == kRed565 && Field(self - kMapSelectTab) != 0 && Field(self - kMapSelectTab) != 4) {
        g_pixels[kPixelOrigin] ^= 1;
    }
    return result;
}
// Wrong: the black diamond one pixel too small.
std::uint32_t __fastcall WrongBriefingDraw(std::uintptr_t self, void* edx, std::uint32_t surface, std::uint32_t a,
                                           std::uint32_t b) {
    const std::uint32_t result = CBriefingDialog_Draw(self, edx, surface, a, b);
    g_pixels[kPixelOrigin + 79] ^= 0x8000;
    return result;
}

}  // namespace

S3RE_TEST(MapPreviewDraw_MatchOriginal) {
    Compare(ctx, &CMapSelectDialog_Draw, Original_CMapSelectDialog_Draw, false, 120);
    Compare(ctx, &CBriefingDialog_Draw, Original_CBriefingDialog_Draw, true, 120);
}

S3RE_TEST(MapPreviewDraw_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongMapSelectDraw, Original_CMapSelectDialog_Draw, false, 60);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    Compare(probe2, &WrongBriefingDraw, Original_CBriefingDialog_Draw, true, 60);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
