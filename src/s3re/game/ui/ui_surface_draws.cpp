// The scroll bar's and the dialog's drawing of GUI images on the locked surface.

#include "game/ui/screen_element.h"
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
#include "msvc6/truncate.h"
#include "registration.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: Field, VirtualBase, CallAt, Thiscall*

constexpr std::uint32_t kOpaque = 0xff;  // DrawGuiImage's alpha

constexpr std::uint32_t kThumbTop = 0x20002;
constexpr std::uint32_t kThumbMiddle = 0x20003;
constexpr std::uint32_t kThumbBottom = 0x20004;
constexpr std::int32_t kThumbCap = 8;  // the top and bottom images' height

using ddraw::SurfaceDesc;

std::int32_t Plus(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}
std::int32_t Minus(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b));
}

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
    const gfx::Point16 point =
        gfx::MakePoint(static_cast<std::uint32_t>(part.left), static_cast<std::uint32_t>(part.top));
    gfx::GfxDword found{};  // GuiImagePointer's out value (unused here)
    gfx::GfxDword* const picture = Dialog_GraphicsData()->GuiImagePointer(&found, image);
    picture->DrawGuiImage(desc, point, AsClip(clipped), kOpaque);
}

// The scroll bar's thumb: the whole track when there is nothing to scroll, else as high and as far down as the visible
// part.
PixelRect ThumbRect(const CVScrollBar& bar) {
    const PixelRect& track = bar.track;
    const std::int32_t range = bar.range;
    if (range == 0) {
        return track;
    }
    const std::int32_t position = bar.position;
    const std::int32_t rest = Minus(range, position);
    std::int32_t visible = bar.page;
    if (visible >= rest) {
        visible = rest;
    }
    const std::int32_t top = track.top;
    const std::int32_t height = Minus(track.bottom, top);
    const double thumbHeight = static_cast<double>(visible) / static_cast<double>(range) * height + 0.5;
    const std::int32_t thumbSize = msvc6::Truncated(thumbHeight);
    const double thumbTop =
        static_cast<double>(position) / static_cast<double>(range) * height + static_cast<double>(top) + 0.5;
    const std::int32_t thumbStart = msvc6::Truncated(thumbTop);
    const PixelRect thumb{track.left, thumbStart, track.right, Plus(thumbSize, thumbStart)};
    PixelRect clipped;
    Intersect(&clipped, track, thumb);
    return clipped;
}

}  // namespace

// Draws a vertical scroll bar: its buttons, then the thumb (top, middle and bottom images) sized and placed by the
// visible part of the range.
std::uint32_t CVScrollBar::Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* rect) {
    const PixelRect thumb = ThumbRect(*this);
    CScreenGroup::Draw(surface, clip, rect);
    SurfaceDesc desc;
    Lock(surface, &desc);
    try {
        const PixelRect top{thumb.left, thumb.top, thumb.right,
                            Plus(thumb.top, kThumbCap) < thumb.bottom ? Plus(thumb.top, kThumbCap) : thumb.bottom};
        DrawPart(&desc, clip, top, kThumbTop);
        const std::int32_t middleTop =
            Plus(thumb.top, kThumbCap) < thumb.bottom ? Plus(thumb.top, kThumbCap) : thumb.bottom;
        const std::int32_t middleBottom =
            Minus(thumb.bottom, kThumbCap) > thumb.top ? Minus(thumb.bottom, kThumbCap) : thumb.top;
        DrawPart(&desc, clip, PixelRect{thumb.left, middleTop, thumb.right, middleBottom}, kThumbMiddle);
        const std::int32_t bottomTop =
            Minus(thumb.bottom, kThumbCap) > thumb.top ? Minus(thumb.bottom, kThumbCap) : thumb.top;
        DrawPart(&desc, clip, PixelRect{thumb.left, bottomTop, thumb.right, thumb.bottom}, kThumbBottom);
    } catch (...) {
        Unlock(surface, desc);
        throw;
    }
    return static_cast<std::uint32_t>(Unlock(surface, desc));
}

// Fills a dialog's background: its background image at the dialog's top-left when it has one, else the group's plain
// fill.
std::uint32_t ui::CDialog::FillBackground(framework::CSurface* surface, const PixelRect* clip) {
    const std::int32_t top = Element()->Rect()->top;
    const std::int32_t left = Element()->Rect()->left;
    const gfx::Point16 point = gfx::MakePoint(static_cast<std::uint32_t>(left), static_cast<std::uint32_t>(top));
    gfx::GfxDword* const image = &background;
    if (static_cast<std::uint8_t>(image->IsValid()) == 0) {
        return CScreenGroup::FillBackground(surface, clip);
    }
    SurfaceDesc desc;
    Lock(surface, &desc);
    try {
        image->DrawGuiImage(&desc, point, AsClip(*clip), kOpaque);
    } catch (...) {
        Unlock(surface, desc);
        throw;
    }
    return static_cast<std::uint32_t>(Unlock(surface, desc));
}

S3RE_METHOD(0x0041e580, CVScrollBar::Draw);
S3RE_METHOD(0x00427b80, ui::CDialog::FillBackground);

}  // namespace s3re::game
