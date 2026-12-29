// The two control draws that lock the dialog surface and draw GUI images
// into it (Dirk\dialog.cpp, wip/dialog-r11). `this` is the control's
// CScreenElement part (the virtual base; the vtable thunks pass it), its
// own fields lie before it.
//
// CVScrollBar::Draw (0x0041e580): vtable slot 10, (surface, clip rect*,
//   rect*) ret 0xc. The thumb: with range (this-0x14) 0 the whole track
//   (this-0x24); otherwise visible = min(page (this-0xc), range - position
//   (this-0x10)), signed, and in x87 code (here in double, CLAUDE.md
//   "Floating point"; the order is the original's): height = _ftol(visible
//   / range * track height + 0.5), top = _ftol(position / range * track
//   height + track top + 0.5); thumb = track rect ∩ {left, top, right, top +
//   height} (IntersectRect). Then CScreenGroup::Draw 0x417480 (the buttons;
//   group part at this-0x23c) with the three arguments; the surface locked
//   (CSurface::Lock 0x5bf050, no rect, a DDSURFACEDESC of 0x6c bytes,
//   zeroed but dwSize); the thumb in three GUI images clipped to the clip
//   rect, each drawn at its own top-left (Point16 0x5fdab0,
//   Dialog::GraphicsData 0x4168c0, GuiImagePointer 0x5fac70, DrawGuiImage
//   0x5f64c0 with alpha 0xff): 0x20002 the top {top, min(top + 8,
//   bottom)}, 0x20003 the middle {min(top + 8, bottom), max(bottom - 8,
//   top)}, 0x20004 the bottom {max(bottom - 8, top), bottom}. Unlocked
//   through IDirectDrawSurface::Unlock (slot 0x80, the descriptor's
//   lpSurface) checked by CSurface::CheckResult 0x5bf2e0 ("CSurface::
//   DDUnlock"), once more on DDERR_SURFACELOST. EAX = CheckResult's last.
// CDialog::FillBackground (0x00427b80): vtable slot 11, (surface, clip
//   rect*) ret 8. The background image (GfxDword at this-0x10) valid
//   (IsValid 0x5f6460): lock, DrawGuiImage at the element's top-left (the
//   element behind the vbptr at this-0xc0: CScreenElement::Rect 0x4156d0,
//   called twice) clipped to the clip rect, unlock as above (EAX: the last
//   CheckResult). Otherwise CScreenGroup::FillBackground 0x417460 on
//   this-0xc (EAX: its).
//
// Both wrap the drawing in catch (...) { unlock; throw; }: ours through
// msvc6::CatchAllCleanUpRethrow (the frames inside unwind first, then the
// unlock, then the same exception goes on, as in the original; b2-part4,
// was an SEH filter that unlocked in the search phase).

#include "game/graphics/gfx_lookup.h"
#include "game/graphics/gfx_records.h"
#include "game/framework/surface_access.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/list_view_access.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/catch_match.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/gfx_draw.cpp
void __fastcall GfxDword_DrawGuiImage(s3re::game::gfx::GfxDword* self, void*, const gfx::SurfaceDesc* desc, s3re::game::gfx::Point16 pos,
                                     gfx::ClipRect clip, std::uint32_t brightness);
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
// framework/directx_draw.cpp
// framework/framework_small.cpp
// graphics/directx_surface.cpp
// graphics/gfx_images.cpp
std::uint32_t __fastcall GfxDword_IsValid(s3re::game::gfx::GfxDword* self, void*);
// graphics/graphics_helpers.cpp
s3re::game::gfx::Point16* __fastcall Point16_Construct(s3re::game::gfx::Point16* self, void*, std::uint32_t x, std::uint32_t y);
// ui/screen_element.cpp
gfx::CGraphicsData* __cdecl Dialog_GraphicsData();

namespace {

using namespace ui::list_view;  // NOLINT: Field, VirtualBase, CallAt, Thiscall*

constexpr std::uintptr_t kGroupDraw = 0x00417480;            // CScreenGroup::Draw (ours)
constexpr std::uintptr_t kGroupFillBackground = 0x00417460;  // CScreenGroup::FillBackground (ours)
constexpr std::uintptr_t kSurfaceLock = 0x005bf050;          // DirectX::CSurface::Lock (ours)
constexpr std::uintptr_t kCheckResult = 0x005bf2e0;          // DirectX::CSurface::CheckResult (ours)
constexpr std::uintptr_t kGraphicsData = 0x004168c0;         // Dialog::GraphicsData (ours)
constexpr std::uintptr_t kGuiImagePointer = 0x005fac70;      // CGraphicsData::GuiImagePointer (ours)
constexpr std::uintptr_t kDrawGuiImage = 0x005f64c0;         // GfxDword::DrawGuiImage (ours)
constexpr std::uintptr_t kImageIsValid = 0x005f6460;         // GfxDword::IsValid (ours)

constexpr std::uint32_t kOpaque = 0xff;        // DrawGuiImage's alpha

constexpr std::uint32_t kThumbTop = 0x20002;
constexpr std::uint32_t kThumbMiddle = 0x20003;
constexpr std::uint32_t kThumbBottom = 0x20004;
constexpr std::int32_t kThumbCap = 8;  // the top and bottom images' height

using ddraw::SurfaceDesc;

using GraphicsDataFn = std::uint32_t(__stdcall*)();

// The CRT's _ftol (0x61fe98): truncation through a 64-bit integer, EAX is
// the low dword (0 for NaN and out of range).
std::int32_t Ftol(double value) {
    if (!(value > -9223372036854775808.0 && value < 9223372036854775808.0)) {
        return 0;
    }
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int64_t>(value)));
}

std::int32_t Plus(std::int32_t a, std::int32_t b) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b)); }
std::int32_t Minus(std::int32_t a, std::int32_t b) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b)); }

void Lock(framework::CSurface* surface, SurfaceDesc* desc) {
    std::memset(desc, 0, sizeof(*desc));
    desc->size = sizeof(*desc);
    surface->Lock(nullptr, desc, 0);
}

std::int32_t Unlock(framework::CSurface* surface, const SurfaceDesc& desc) {
    return ddraw::UnlockChecked(surface, desc.surface);
}

gfx::ClipRect AsClip(const PixelRect& rect) { return {rect.left, rect.top, rect.right, rect.bottom}; }

// One GUI image at `part`'s top-left, clipped to `clip`.
void DrawPart(SurfaceDesc* desc, const PixelRect* clip, const PixelRect& part, std::uint32_t image) {
    PixelRect clipped;
    Intersect(&clipped, *clip, part);
    const gfx::Point16 point = gfx::MakePoint(static_cast<std::uint32_t>(part.left), static_cast<std::uint32_t>(part.top));
    gfx::GfxDword found{};  // GuiImagePointer's out value (unused here)
    gfx::GfxDword* const picture = S3RE_CALL(kGraphicsData, Dialog_GraphicsData)()->GuiImagePointer(&found, image);
    picture->DrawGuiImage(desc, point, AsClip(clipped), kOpaque);
}

// The thumb rect (see the header): x87 code done in double.
PixelRect ThumbRect(const CVScrollBar& bar) {
    const PixelRect& track = bar.track;
    const std::int32_t range = bar.range;
    if (range == 0) {
        return track;
    }
    const std::int32_t position = bar.position;
    const std::int32_t rest = static_cast<std::int32_t>(Minus(range, position));
    std::int32_t visible = bar.page;
    if (visible >= rest) {
        visible = rest;
    }
    const std::int32_t top = track.top;
    const std::int32_t height = static_cast<std::int32_t>(Minus(track.bottom, top));
    const double thumbHeight = static_cast<double>(visible) / static_cast<double>(range) * height + 0.5;
    const std::int32_t thumbSize = Ftol(thumbHeight);
    const double thumbTop = static_cast<double>(position) / static_cast<double>(range) * height +
                            static_cast<double>(top) + 0.5;
    const std::int32_t thumbStart = Ftol(thumbTop);
    const PixelRect thumb{track.left, thumbStart, track.right, Plus(thumbSize, thumbStart)};
    PixelRect clipped;
    Intersect(&clipped, track, thumb);
    return clipped;
}

}  // namespace

// Purpose: Draws a vertical scroll bar: its buttons, then the thumb (top,
// middle and bottom images) sized and placed by the visible part of the
// range.
std::int32_t __fastcall CVScrollBar_Draw(ui::ElementThis<CVScrollBar>* self, void*, framework::CSurface* surface, const PixelRect* clip,
                                         const PixelRect* rect) {
    auto* const bar = ui::ObjectFromElement<CVScrollBar>(self);
    const PixelRect thumb = ThumbRect(*bar);
    bar->CScreenGroup::Draw(surface, clip, rect);
    SurfaceDesc desc;
    Lock(surface, &desc);
    msvc6::CatchAllCleanUpRethrow([&] {
        const PixelRect top{thumb.left, thumb.top, thumb.right,
                            Plus(thumb.top, kThumbCap) < thumb.bottom ? Plus(thumb.top, kThumbCap) : thumb.bottom};
        DrawPart(&desc, clip, top, kThumbTop);
        const std::int32_t middleTop = Plus(thumb.top, kThumbCap) < thumb.bottom ? Plus(thumb.top, kThumbCap) : thumb.bottom;
        const std::int32_t middleBottom =
            Minus(thumb.bottom, kThumbCap) > thumb.top ? Minus(thumb.bottom, kThumbCap) : thumb.top;
        DrawPart(&desc, clip, PixelRect{thumb.left, middleTop, thumb.right, middleBottom}, kThumbMiddle);
        const std::int32_t bottomTop = Minus(thumb.bottom, kThumbCap) > thumb.top ? Minus(thumb.bottom, kThumbCap) : thumb.top;
        DrawPart(&desc, clip, PixelRect{thumb.left, bottomTop, thumb.right, thumb.bottom}, kThumbBottom);
    }, [&] { Unlock(surface, desc); });
    return Unlock(surface, desc);
}

// Purpose: Fills a dialog's background: its background image at the
// dialog's top-left when it has one, else the group's plain fill.
std::uint32_t __fastcall CDialog_FillBackground(ui::ElementThis<ui::CDialog>* self, void*, framework::CSurface* surface,
                                                const PixelRect* clip) {
    auto* const dialog = ui::ObjectFromElement<ui::CDialog>(self);
    const std::int32_t top = dialog->Element()->Rect()->top;
    const std::int32_t left = dialog->Element()->Rect()->left;
    const gfx::Point16 point = gfx::MakePoint(static_cast<std::uint32_t>(left), static_cast<std::uint32_t>(top));
    gfx::GfxDword* const image = &dialog->background;
    if (static_cast<std::uint8_t>(
            image->IsValid()) == 0) {
        return dialog->CScreenGroup::FillBackground(surface, clip);
    }
    SurfaceDesc desc;
    Lock(surface, &desc);
    msvc6::CatchAllCleanUpRethrow(
        [&] {
            image->DrawGuiImage(&desc, point, AsClip(*clip), kOpaque);
        },
        [&] { Unlock(surface, desc); });
    return static_cast<std::uint32_t>(Unlock(surface, desc));
}

using ScrollBarDrawFn = decltype(&CVScrollBar_Draw);
S3RE_HOOK(0x0041e580, CVScrollBar_Draw, ScrollBarDrawFn, Original_CVScrollBar_Draw, CVScrollBar_Draw);
using DialogFillBackgroundFn = decltype(&CDialog_FillBackground);
S3RE_HOOK(0x00427b80, CDialog_FillBackground, DialogFillBackgroundFn, Original_CDialog_FillBackground,
          CDialog_FillBackground);

}  // namespace s3re::game
