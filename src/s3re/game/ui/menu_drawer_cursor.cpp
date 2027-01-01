// The menus' mouse cursor. The in-game drawer's: CDrawer::SetMouseCursor (graphics/drawer_surfaces.cpp); unlike that
// one this draws the cursor again when it is the current one.

#include "game/graphics/gfx_lookup.h"
#include "game/graphics/mouse_surface_layout.h"
#include "game/framework/surface_access.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "registration.h"
#include "system/windowing.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using menus::CDrawer;

constexpr std::uint32_t kCursorAnimation = 0x20014;  // GFX group 2, animation list 0x14: the cursor images
constexpr std::int32_t kCursorSize = 32;             // the clip rectangle of the cursor image
constexpr std::uint32_t kFullBrightness = 255;
constexpr std::uint32_t kWholeSprite = 0x10000;  // DrawSprite's visible fraction (16.16)
constexpr std::int32_t kNoCursor = -1;
constexpr std::uint32_t kMessageSetCursor = 0x802;  // to the window: wParam = cursor resource

// 0x49877c..0x4987c3, the try block: the image drawn at its negated offset.
void DrawCursorImage(CDrawer* self, gfx::GfxDword* image, const ddraw::SurfaceDesc* desc) {
    const gfx::ClipRect clip{0, 0, kCursorSize, kCursorSize};
    gfx::Point16 offset = gfx::RecordOf<gfx::SpriteStart>(*image)->offset;
    gfx::Point16 negated{};
    try {
        image->DrawSprite(desc, offset.Negate(&negated), &clip, kFullBrightness, kWholeSprite);
    } catch (...) {
        ddraw::UnlockChecked(self->mouse_surface, desc->surface);
        throw;
    }
}

// 0x4986fe..0x498814: frame `cursor` drawn into the mouse surface.
std::uint32_t DrawSoftwareCursor(CDrawer* self, std::int32_t cursor) {
    gfx::CMouseSurface* const mouse = self->mouse_surface;
    if (self->cursor == kNoCursor) {
        mouse->Show();
    }
    const gfx::GfxDword cursors = gfx::Animation(self->graphics, kCursorAnimation);
    gfx::GfxDword image = gfx::FrameOf(cursors, cursor);
    const gfx::Point16 offset = gfx::RecordOf<gfx::SpriteStart>(image)->offset;
    const auto x = static_cast<std::int16_t>(offset.x);
    const auto y = static_cast<std::int16_t>(offset.y);
    mouse->SetHotspot(-x, -y);
    mouse->Clear();
    ddraw::SurfaceDesc desc;
    mouse->Lock(nullptr, &desc, 0);
    DrawCursorImage(self, &image, &desc);
    return ddraw::UnlockChecked(mouse, desc.surface);
}

// 0x49886b..0x4988a8: the Windows cursor, set by the window's thread.
std::uint32_t PostWindowsCursor(CDrawer* self, std::int32_t cursor) {
    std::uint32_t resource = static_cast<std::uint32_t>(cursor);
    if (cursor != kNoCursor) {
        const CursorResource* const table = g_menuCursorResources.get();
        std::size_t index = 0;
        while (index < kCursorResourceCount && table[index].cursor != cursor) {
            ++index;
        }
        resource = table[index].resource;  // (index 9 when not found: reads past the table, kept)
    }
    return static_cast<std::uint32_t>(
        PostToWindow(static_cast<WindowHandle>(self->window), kMessageSetCursor, resource, 0));
}

}  // namespace

// The surface the menus are drawn into.
s3re::game::framework::CSurface* menus::CDrawer::GetBackSurface() const { return back; }

// Changes the mouse cursor in the menus (hidden while a video plays, the pointer, the wait cursor): drawn into the
// software cursor's surface, or posted to the window as a Windows cursor.
std::uint32_t menus::CDrawer::SetCursor(std::int32_t cursor) {
    std::uint32_t result = 0;
    if (mouse_surface == nullptr) {
        result = PostWindowsCursor(this, cursor);
    } else if (cursor == kNoCursor) {
        result = mouse_surface->Hide();
    } else {
        result = DrawSoftwareCursor(this, cursor);
    }
    this->cursor = cursor;
    return result;
}

S3RE_METHOD(0x004986b0, menus::CDrawer::SetCursor);

}  // namespace s3re::game
