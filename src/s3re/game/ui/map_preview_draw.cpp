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

#include "game/framework/surface_access.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_dialog_gdi.h"
#include "hooks.h"
#include "game/ui/game_settings_layout.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
// framework/directx_draw.cpp
// framework/framework_small.cpp
PixelRect* __stdcall Lobby_ScaleBy4_44c450(PixelRect* out, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                              std::uint32_t d);
// framework/game_config_fields.cpp
// graphics/directx_surface.cpp
std::int32_t __fastcall DirectX_CSimpleSurface_CheckResult(framework::CSimpleSurface* self, void*, std::int32_t hr, const char* where);
// ui/screen_element.cpp

namespace {

constexpr std::uintptr_t kScaleBy4 = 0x0044c450;       // Lobby_ScaleBy4_44c450 (ours, stdcall)
constexpr std::uintptr_t kGetMapFile = 0x00412340;     // GetMemberDword84 (ours): GameSettings' map file

constexpr std::uint32_t kTabNoPreview1 = 0;        // tabs without a preview (probably: none / random)
constexpr std::uint32_t kTabNoPreview2 = 4;

constexpr std::uint32_t kPreviewChunk = 4;
constexpr std::uint32_t kPreviewWidth = 256;   // 0x100
constexpr std::int32_t kBriefingSize = 160;    // the briefing's scaled preview (0xa0)

constexpr std::uint32_t kRed565 = 0xf800;      // a 16-bit RGB565 surface's red mask
using ddraw::kSurfaceLost;

// The rectangles (before ScaleBy4).
constexpr std::uint32_t kMapSelectRect[4] = {70, 35, 166, 99};
constexpr std::uint32_t kBriefingRect[4] = {20, 87, 80, 127};

// The ScaleBy4 rectangle (copied from its result, as the original does).
PixelRect ScaledRect(const std::uint32_t (&r)[4]) {
    PixelRect scaled;
    const PixelRect* const result = S3RE_CALL(kScaleBy4, Lobby_ScaleBy4_44c450)(&scaled, r[0], r[1], r[2], r[3]);
    return *result;
}

// RGB555 -> RGB565 on a 0xf800 surface.
std::uint16_t Convert(std::uint32_t pixel, const ddraw::SurfaceDesc& desc) {
    if (desc.pixel_format.red_mask == kRed565) {
        pixel = (pixel & 0x1f) | ((pixel & 0x7fe0) << 1);
    }
    return static_cast<std::uint16_t>(pixel);
}

// The pixel (x, y) of a diamond of `height` rows: lPitch * y / 2 words per
// row (signed, truncated), shifted by (height - 1 - y) / 2.
std::uint16_t* DiamondPixel(const ddraw::SurfaceDesc& desc, std::int32_t x, std::int32_t y, std::int32_t height) {
    const std::int32_t index = x + desc.pitch * y / 2 + (height - 1 - y) / 2;
    return static_cast<std::uint16_t*>(desc.surface) + index;
}

}  // namespace

std::uint32_t __fastcall CMapSelectDialog_Draw(ui::ElementThis<CMapSelectDialog>* self, void* edx, framework::CSurface* surface, const PixelRect* a,
                                               const PixelRect* b);
std::uint32_t __fastcall CBriefingDialog_Draw(ui::ElementThis<CBriefingDialog>* self, void* edx, framework::CSurface* surface, const PixelRect* a,
                                              const PixelRect* b);
using PreviewDrawFn = decltype(&CMapSelectDialog_Draw);

S3RE_HOOK(0x00484260, CMapSelectDialog_Draw, PreviewDrawFn, Original_CMapSelectDialog_Draw,
                     CMapSelectDialog_Draw);
S3RE_HOOK(0x0047a0c0, CBriefingDialog_Draw, decltype(&CBriefingDialog_Draw), Original_CBriefingDialog_Draw,
                     CBriefingDialog_Draw);

// Purpose: Draws the map selection dialog and, for a chosen map, its
// preview picture as a diamond next to the list.
std::uint32_t __fastcall CMapSelectDialog_Draw(ui::ElementThis<CMapSelectDialog>* self, void*, framework::CSurface* surface, const PixelRect* a,
                                               const PixelRect* b) {
    auto* const dialog = ui::ObjectFromElement<CMapSelectDialog>(self);
    PixelRect rect = ScaledRect(kMapSelectRect);
    dialog->CScreenGroup::Draw(surface, a, b);
    const auto tab = static_cast<std::uint32_t>(dialog->map_type);
    if (tab == kTabNoPreview1 || tab == kTabNoPreview2) {
        return tab;
    }
    const auto* const chunk = static_cast<const fileformats::MapPreviewChunk*>(
        dialog->map_file->GetChunk(kPreviewChunk, 0));
    if (chunk != nullptr && chunk->width == kPreviewWidth) {
        ddraw::SurfaceDesc desc;
        surface->Lock(&rect, &desc, 0);
        const auto* pixels = chunk->pixels;
        const std::int32_t size = static_cast<std::int32_t>(kPreviewWidth);
        for (std::int32_t x = 0; x < size; ++x) {
            for (std::int32_t y = 0; y < size; ++y) {
                *DiamondPixel(desc, x, y, size) = Convert(pixels[y * size + x], desc);
            }
        }
        ddraw::UnlockChecked(surface, desc.surface);
    }
    return dialog->map_file
        ->ReleaseChunk(kPreviewChunk, 0);
}

// Purpose: Draws the mission briefing dialog with a small preview picture
// of the mission's map (black when the map has none).
std::uint32_t __fastcall CBriefingDialog_Draw(ui::ElementThis<CBriefingDialog>* self, void*, framework::CSurface* surface, const PixelRect* a,
                                              const PixelRect* b) {
    auto* const dialog = ui::ObjectFromElement<CBriefingDialog>(self);
    PixelRect rect = ScaledRect(kBriefingRect);
    dialog->CScreenGroup::Draw(surface, a, b);
    auto* mapFile = g_gameSettings.get().GetMapFile();
    const auto* const chunk = static_cast<const fileformats::MapPreviewChunk*>(
        (mapFile)->GetChunk(kPreviewChunk, 0));
    ddraw::SurfaceDesc desc;
    surface->Lock(&rect, &desc, 0);
    if (chunk != nullptr && chunk->width == kPreviewWidth) {
        const auto* pixels = chunk->pixels;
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
        ddraw::UnlockChecked(surface, desc.surface));
}

}  // namespace s3re::game
