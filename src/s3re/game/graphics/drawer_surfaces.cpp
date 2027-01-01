// The in-game drawer's surfaces and its mouse cursor.

#include "game/graphics/text_surface.h"
#include "game/graphics/gfx_lookup.h"
#include "game/graphics/mouse_surface_layout.h"
#include "game/framework/surface_access.h"
#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/framework/directx_draw.h"
#include "game/framework/directx_drawer.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/virtual_class.h"
#include "system/windowing.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kCursorAnimation = 0x20014;  // GFX group 2, animation list 0x14: the cursor images
constexpr std::int32_t kCursorSize = 32;             // the clip rectangle of the cursor image
constexpr std::uint32_t kFullBrightness = 255;
constexpr std::uint32_t kWholeSprite = 0x10000;  // DrawSprite's visible fraction (16.16)
constexpr std::int32_t kNoCursor = -1;
constexpr std::uint32_t kMessageSetCursor = 0x802;  // to the game window: wParam = cursor resource
constexpr std::uint32_t kMessageSurfacesReleased = 0x803;
constexpr std::uint32_t kGraphicsLockTimeout = 5000;  // ms, g_graphicsDataLock's Wait

// 0x42cc23..0x42cc65, the try block: the image drawn at the negated offset.
void DrawCursorImage(gfx::CMouseSurface* mouseSurface, gfx::GfxDword* image, const ddraw::SurfaceDesc* desc) {
    const gfx::ClipRect clip{0, 0, kCursorSize, kCursorSize};
    gfx::Point16 offset = gfx::RecordOf<gfx::SpriteStart>(*image)->offset;
    gfx::Point16 negated{};
    try {
        image->DrawSprite(desc, offset.Negate(&negated), &clip, kFullBrightness, kWholeSprite);
    } catch (...) {
        ddraw::UnlockChecked(mouseSurface, desc->surface);
        throw;
    }
}

// 0x42cbb3..0x42ccbb: the cursor image drawn into the mouse surface.
std::uint32_t DrawSoftwareCursor(CDrawer* self, std::int32_t id) {
    gfx::GfxDword image = gfx::FrameOf(gfx::Animation(self->graphics.get(), kCursorAnimation), id);
    const gfx::Point16 offset = gfx::RecordOf<gfx::SpriteStart>(image)->offset;
    const auto x = static_cast<std::int16_t>(offset.x);
    const auto y = static_cast<std::int16_t>(offset.y);
    self->mouse_surface->SetHotspot(-x, -y);
    self->mouse_surface->Clear();
    ddraw::SurfaceDesc desc;
    self->mouse_surface->Lock(nullptr, &desc, 0);
    DrawCursorImage(self->mouse_surface, &image, &desc);
    return ddraw::UnlockChecked(self->mouse_surface, desc.surface);
}

// 0x42cd20..0x42cd48: the Windows cursor of `id`, set by the window thread.
std::uint32_t PostWindowsCursor(CDrawer* self, std::int32_t id) {
    const CursorResource* const table = g_cursorResources.get();
    std::size_t index = 0;
    while (index < kCursorResourceCount && table[index].cursor != id) {
        ++index;
    }
    // (index 9 when not found: reads past the table, kept)
    return static_cast<std::uint32_t>(PostToWindow(self->window, kMessageSetCursor, table[index].resource, 0));
}

}  // namespace

S3RE_METHOD(0x0042cb60, CDrawer::SetMouseCursor);
S3RE_METHOD(0x0042cb30, CDrawer::RestoreSurfaces);
S3RE_METHOD(0x0042caa0, CDrawer::ReleaseSurfaces);
S3RE_METHOD(0x0042ca90, CDrawer::CreateSurfaces);
S3RE_METHOD(0x0042ca70, CDrawer::SetConfiguredDisplayMode);

// Changes the mouse cursor (pointer, wait, building placement, ...): drawn into the software cursor's surface, or as
// the Windows cursor the game window's thread sets.
std::uint32_t CDrawer::SetMouseCursor(std::int32_t id) {
    if (cursor_id == id) {
        return static_cast<std::uint32_t>(id);
    }
    cursor_id = id;
    if (software_cursor != 0) {
        return DrawSoftwareCursor(this, id);
    }
    return PostWindowsCursor(this, id);
}

// After the surfaces were lost (e.g. the game was switched away from), restores them and draws the current cursor
// again.
std::uint32_t CDrawer::RestoreSurfaces() {
    framework::CGameDrawer::RestoreSurfaces();
    const std::int32_t cursor = cursor_id;
    if (cursor == kNoCursor) {
        return static_cast<std::uint32_t>(cursor);
    }
    cursor_id = kNoCursor;
    return SetMouseCursor(static_cast<std::uint32_t>(cursor));
}

// Releases the drawing surfaces (before a display mode change or at the end), and with them the graphics data unless
// they are kept.
void CDrawer::ReleaseSurfaces(std::uint32_t keepGraphics) {
    PostToWindow(window, kMessageSurfacesReleased, 0, 0);
    text_surface.reset();
    framework::CGameDrawer::ReleaseSurfaces(keepGraphics);
    surface_5f6cc = nullptr;
    draw_surface = nullptr;
    back_surface = nullptr;
    primary_surface = nullptr;
    mouse_surface = nullptr;
    if (static_cast<std::uint8_t>(keepGraphics) != 0) {
        return;
    }
    g_graphicsDataLock.get()->Wait(kGraphicsLockTimeout, 1);
    graphics->Close();
    g_gfxData = nullptr;
}

// Creates the drawing surfaces.
std::uint32_t CDrawer::CreateSurfaces(std::uint32_t keepGraphics) { return InitSurfaces(keepGraphics); }

// Switches to the display mode of the game's settings.
std::uint32_t CDrawer::SetConfiguredDisplayMode() {
    return SetDisplayMode(static_cast<std::uint32_t>(g_displayWidth.get()),
                          static_cast<std::uint32_t>(g_displayHeight.get()),
                          static_cast<std::uint32_t>(g_displayBitsPerPixel.get()), 0, 0);
}

}  // namespace s3re::game
