// The menus' mouse cursor (Dirk\netdialogs.cpp; re/ui_classes.md,
// "Menus::priv::CDrawer"). The in-game drawer's counterpart is
// CDrawer::SetMouseCursor 0x42cb60 (graphics/drawer_surfaces.cpp).
//
// Menus::priv::CDrawer::SetCursor (0x004986b0): (cursor) thiscall, ret 4.
//   Unlike the in-game one it does not skip the current cursor.
//   - with a mouse surface (+0x94, a Dirk::CMouseSurface): cursor -1 hides
//     it (CMouseSurface::Hide 0x469190). Otherwise, when the current cursor
//     (+0xa0) is -1, it is shown first (CMouseSurface::Show 0x469160); the
//     cursor animation 0x20014 (CGraphicsData::AnimationPointer 0x5faaf0 of
//     +0x98, into a local) gives frame `cursor` (frame 0 when negative or
//     not below the list's count, a byte at +7); the frame's drawing offset
//     (two int16 at +8) negated is the hotspot (CMouseSurface::SetHotspot
//     0x469130 (-x, -y)); the surface is cleared (CMouseSurface::Clear
//     0x469310) and locked (CSurface::Lock 0x5bf050 (0, &desc, 0)); the
//     frame is drawn with GfxDword::DrawSprite 0x5fadb0 (desc, the negated
//     offset (Point16::Negate 0x5fdad0), clip (0, 0, 32, 32), brightness
//     255, fraction 0x10000); then IDirectDrawSurface::Unlock(lpSurface)
//     (COM slot 0x80 of the surface's +8) checked by
//     CSurface::CheckResult(hr, "CSurface::DDUnlock") 0x5bf2e0, both once
//     more when that returns DDERR_SURFACELOST. Negate and DrawSprite are
//     inside `try { } catch (...) { unlock as above; throw; }` (ours:
//     msvc6::CatchAllCleanUpRethrow, as in the in-game drawer).
//   - without: PostMessageA(window +0xc, 0x802, resource, 0), the resource
//     -1 for cursor -1, else from the table 0x6577ac (pairs (cursor,
//     resource), 9 of them; an unlisted cursor reads the dword after it,
//     0x70001; kept).
//   Then +0xa0 = cursor. EAX = the last call's (Hide's, the last
//   CheckResult's or PostMessageA's).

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
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "system/windowing.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/gfx_draw.cpp
void __fastcall GfxDword_DrawSprite(s3re::game::gfx::GfxDword* self, void*, const gfx::SurfaceDesc* desc, const s3re::game::gfx::Point16* pos,
                                   const gfx::ClipRect* clip, std::uint32_t brightness, std::uint32_t fraction);
// framework/directx_draw.cpp
// framework/framework_small.cpp
s3re::game::gfx::GfxDword* __fastcall CGraphicsData_AnimationPointer(gfx::CGraphicsData* self, void*, s3re::game::gfx::GfxDword* out, std::uint32_t id);
// framework/game_config_fields.cpp
std::uint32_t __fastcall GetMemberDword90(const GameConfig* self, void*);
// graphics/gfx_images.cpp
s3re::game::gfx::Point16* __fastcall Point16_Negate(s3re::game::gfx::Point16* self, void*, s3re::game::gfx::Point16* out);

namespace {

using menus::CDrawer;

constexpr std::uintptr_t kAnimationPointer = 0x005faaf0;    // CGraphicsData::AnimationPointer(out, id) ret 8
constexpr std::uintptr_t kHideMouse = 0x00469190;           // Dirk::CMouseSurface::Hide() ret
constexpr std::uintptr_t kShowMouse = 0x00469160;           // Dirk::CMouseSurface::Show() ret
constexpr std::uintptr_t kSetHotspot = 0x00469130;          // Dirk::CMouseSurface::SetHotspot(x, y) ret 8
constexpr std::uintptr_t kClearMouseSurface = 0x00469310;   // Dirk::CMouseSurface::Clear() ret
constexpr std::uintptr_t kSurfaceLock = 0x005bf050;         // DirectX::CSurface::Lock(rect, desc, flags) ret 0Ch
constexpr std::uintptr_t kNegate = 0x005fdad0;              // Point16::Negate(out) ret 4
constexpr std::uintptr_t kDrawSprite = 0x005fadb0;          // GfxDword::DrawSprite(desc, pos, clip, brightness, fraction) ret 14h
S3RE_CODE_CONSTANT std::uintptr_t kCheckResult = S3RE_CODE(0x005bf2e0, DirectX_CSimpleSurface_CheckResult);         // DirectX::CSurface::CheckResult(hr, where) ret 8

constexpr std::uint32_t kCursorAnimation = 0x20014;   // GFX group 2, animation list 0x14: the cursor images
constexpr std::int32_t kCursorSize = 32;              // the clip rectangle of the cursor image
constexpr std::uint32_t kFullBrightness = 255;
constexpr std::uint32_t kWholeSprite = 0x10000;       // DrawSprite's visible fraction (16.16)
constexpr std::int32_t kNoCursor = -1;
constexpr std::uint32_t kMessageSetCursor = 0x802;    // to the window: wParam = cursor resource

// 0x49877c..0x4987c3, the try block: the image drawn at its negated offset.
void DrawCursorImage(CDrawer* self, gfx::GfxDword* image, const ddraw::SurfaceDesc* desc) {
    const gfx::ClipRect clip{0, 0, kCursorSize, kCursorSize};
    gfx::Point16 offset = gfx::RecordOf<gfx::SpriteStart>(*image)->offset;
    gfx::Point16 negated{};
    msvc6::CatchAllCleanUpRethrow(  // catch (...) { unlock; throw; } (0x498819)
        [&] {
            image->DrawSprite(desc, offset.Negate(&negated), &clip, kFullBrightness, kWholeSprite);
        },
        [&] { ddraw::UnlockChecked(self->mouse_surface, desc->surface); });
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
        resource = table[index].resource;  // (index 9 when not found: the dword after the table; kept)
    }
    return static_cast<std::uint32_t>(
        PostToWindow(static_cast<WindowHandle>(self->window), kMessageSetCursor, resource, 0));
}

}  // namespace

// Purpose: The surface the menus are drawn into.
framework::CSurface* __fastcall MenuDrawer_BackSurface(const menus::CDrawer* self, void*) {
    return self->back;
}
S3RE_FOLDED(0x00412360, GetMemberDword90, MenuDrawer_BackSurface);

// Purpose: changes the mouse cursor in the menus (hidden while a video
// plays, the pointer, the wait cursor): drawn into the software cursor's
// surface, or posted to the window as a Windows cursor.
std::uint32_t __fastcall MenuDrawer_SetCursor(CDrawer* self, void* /*edx*/, std::int32_t cursor) {
    std::uint32_t result = 0;
    if (self->mouse_surface == nullptr) {
        result = PostWindowsCursor(self, cursor);
    } else if (cursor == kNoCursor) {
        result = self->mouse_surface->Hide();
    } else {
        result = DrawSoftwareCursor(self, cursor);
    }
    self->cursor = cursor;
    return result;
}

using MenuDrawerSetCursorFn = decltype(&MenuDrawer_SetCursor);
S3RE_HOOK(0x004986b0, MenuDrawer_SetCursor, MenuDrawerSetCursorFn, Original_MenuDrawer_SetCursor,
          MenuDrawer_SetCursor);

}  // namespace s3re::game
