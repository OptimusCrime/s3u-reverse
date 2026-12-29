// The in-game drawer's surfaces and its mouse cursor (Dirk\Draw.cpp;
// re/ui_classes.md, "CDrawer").
//
// CDrawer::SetMouseCursor (0x0042cb60): (id) thiscall, ret 4. Nothing
//   happens when `id` is the current cursor (+0x5f6dc; EAX = it). Else it
//   becomes the current one, and:
//   - software cursor (+0x5f6d5 set): the cursor animation 0x20014 (GFX
//     group 2, list 0x14; CGraphicsData::AnimationPointer 0x5faaf0 into the
//     argument's stack slot) gives frame `id` (frame 0 when id is negative
//     or not below the list's count, a byte at +7); the frame's drawing
//     offset (two int16 at +8) negated is the hotspot of the mouse surface
//     +0x5f6d8 (CMouseSurface::SetHotspot 0x469130 (-x, -y)); the surface
//     is cleared (CMouseSurface::Clear 0x469310) and locked
//     (CSurface::Lock 0x5bf050 (0, &desc, 0)); the frame is drawn with
//     GfxDword::DrawSprite 0x5fadb0 (desc, the negated offset
//     (Point16::Negate 0x5fdad0), clip (0, 0, 32, 32), brightness 255,
//     fraction 0x10000) at (0, 0), the offset cancelling the one DrawSprite
//     adds; then IDirectDrawSurface::Unlock(lpSurface) (COM slot 0x80 of the
//     surface's +8) checked by CSurface::CheckResult(hr,
//     "CSurface::DDUnlock") 0x5bf2e0, both once more when that returns
//     DDERR_SURFACELOST. EAX = the last CheckResult's. Negate and DrawSprite
//     are inside `try { } catch (...) { unlock as above; throw; }`.
//   - Windows cursor: the resource id of `id` from the table 0x656a58
//     (pairs (cursor, resource), 9 of them; when `id` is none of them, the
//     dword after the table is read: 0x42c310, the start of the next
//     vtable; kept) is posted to the game window (+0xc) as message 0x802
//     (wParam the resource, lParam 0). EAX = PostMessageA's.
// CDrawer::RestoreSurfaces (0x0042cb30): vtable slot 4, thiscall ():
//   DirectX::CGameDrawer::RestoreSurfaces 0x5b72e0, then the current cursor
//   (if not -1) is applied again (+0x5f6dc set to -1 first, so
//   SetMouseCursor does not skip it). EAX: the cursor id when it is -1,
//   else SetMouseCursor's.
// CDrawer::ReleaseSurfaces (0x0042caa0): vtable slot 5, (keepGraphics)
//   thiscall, ret 4: posts message 0x803 (0, 0) to the game window; deletes
//   the text surface +0x5f6e0 (slot 0 with 1, if any) and clears it;
//   DirectX::CGameDrawer::ReleaseSurfaces 0x5b7170 (keepGraphics); forgets
//   the four surfaces +0x5f6c0..+0x5f6cc and the mouse surface. Without
//   keepGraphics (its low byte 0) it waits for the graphics data lock
//   (g_graphicsDataLock 0x7a800c, slot 0 Wait(5000, 1)), closes the
//   graphics data (CGraphicsData::Close 0x5fa690 on +0x5f6b8) and clears
//   g_gfxData. EAX is a leftover (the base's or Close's), no result:
//   the slot's callers (0x42cec9, 0x498986, 0x5bec57) and those of the
//   base's (here and in 0x498640) don't read it.
// CDrawer::CreateSurfaces (0x0042ca90): vtable slot 11, (flag) thiscall,
//   ret 4: calls slot 12 (InitSurfaces) with the flag. EAX = slot 12's.
// CDrawer::SetConfiguredDisplayMode (0x0042ca70): vtable slot 10,
//   thiscall (): SetDisplayMode(g_displayWidth, g_displayHeight,
//   g_displayBitsPerPixel, 0, 0) (0x42ce90). EAX = SetDisplayMode's.
//
// SetMouseCursor's catch (...) { unlock; throw; } goes through
// msvc6::CatchAllCleanUpRethrow: the frames of Negate and DrawSprite unwind
// first, then the unlock (an exception it throws, CheckResult's
// ThrowIfDDFailed, replaces the first one, as from the original's catch
// block), then the same exception goes on (b2-part4; was an SEH filter).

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
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/virtual_class.h"
#include "system/windowing.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
s3re::game::gfx::Point16* __fastcall Point16_Negate(s3re::game::gfx::Point16* self, void*, s3re::game::gfx::Point16* out);  // graphics/gfx_images.cpp
void __fastcall GfxDword_DrawSprite(s3re::game::gfx::GfxDword* self, void*, const gfx::SurfaceDesc* desc, const s3re::game::gfx::Point16* pos, const gfx::ClipRect* clip, std::uint32_t brightness, std::uint32_t fraction);  // graphics/gfx_draw.cpp
s3re::game::gfx::GfxDword* __fastcall CGraphicsData_AnimationPointer(gfx::CGraphicsData* self, void*, s3re::game::gfx::GfxDword* out, std::uint32_t id);  // framework/framework_small.cpp
void __fastcall CGraphicsData_Close(gfx::CGraphicsData* self, void*);  // graphics/gfx_files.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

namespace {

constexpr std::uintptr_t kAnimationPointer = 0x005faaf0;    // CGraphicsData::AnimationPointer(out, id) ret 8
constexpr std::uintptr_t kSetHotspot = 0x00469130;          // Dirk::CMouseSurface::SetHotspot(x, y) ret 8
constexpr std::uintptr_t kClearMouseSurface = 0x00469310;   // Dirk::CMouseSurface::Clear() ret
constexpr std::uintptr_t kSurfaceLock = 0x005bf050;         // DirectX::CSurface::Lock(rect, desc, flags) ret 0Ch
constexpr std::uintptr_t kNegate = 0x005fdad0;              // Point16::Negate(out) ret 4
constexpr std::uintptr_t kDrawSprite = 0x005fadb0;          // GfxDword::DrawSprite(desc, pos, clip, brightness, fraction) ret 14h
S3RE_CODE_CONSTANT std::uintptr_t kCheckResult = S3RE_CODE(0x005bf2e0, DirectX_CSimpleSurface_CheckResult);         // DirectX::CSurface::CheckResult(hr, where) ret 8
constexpr std::uintptr_t kGameDrawerRestoreSurfaces = 0x005b72e0;  // DirectX::CGameDrawer::RestoreSurfaces() ret
constexpr std::uintptr_t kGameDrawerReleaseSurfaces = 0x005b7170;  // DirectX::CGameDrawer::ReleaseSurfaces(keep) ret 4
constexpr std::uintptr_t kGraphicsClose = 0x005fa690;       // CGraphicsData::Close() ret
constexpr std::uintptr_t kSetMouseCursor = 0x0042cb60;
constexpr std::uintptr_t kSetDisplayMode = 0x0042ce90;      // CDrawer::SetDisplayMode(w, h, bpp, refresh, flags) ret 14h

constexpr std::uint32_t kCursorAnimation = 0x20014;   // GFX group 2, animation list 0x14: the cursor images
constexpr std::int32_t kCursorSize = 32;              // the clip rectangle of the cursor image
constexpr std::uint32_t kFullBrightness = 255;
constexpr std::uint32_t kWholeSprite = 0x10000;       // DrawSprite's visible fraction (16.16)
constexpr std::int32_t kNoCursor = -1;
constexpr std::uint32_t kMessageSetCursor = 0x802;    // to the game window: wParam = cursor resource
constexpr std::uint32_t kMessageSurfacesReleased = 0x803;
constexpr std::uint32_t kGraphicsLockTimeout = 5000;  // ms, g_graphicsDataLock's Wait
constexpr std::uint32_t kSlotCreateSurfacesImpl = 12; // CDrawer::InitSurfaces(flag)

// 0x42cc23..0x42cc65, the try block: the image drawn at the negated offset.
void DrawCursorImage(gfx::CMouseSurface* mouseSurface, gfx::GfxDword* image, const ddraw::SurfaceDesc* desc) {
    const gfx::ClipRect clip{0, 0, kCursorSize, kCursorSize};
    gfx::Point16 offset = gfx::RecordOf<gfx::SpriteStart>(*image)->offset;
    gfx::Point16 negated{};
    msvc6::CatchAllCleanUpRethrow(  // catch (...) { unlock; throw; }
        [&] {
            image->DrawSprite(desc, offset.Negate(&negated), &clip, kFullBrightness, kWholeSprite);
        },
        [&] { ddraw::UnlockChecked(mouseSurface, desc->surface); });
}

// 0x42cbb3..0x42ccbb: the cursor image drawn into the mouse surface.
std::uint32_t DrawSoftwareCursor(CDrawer* self, std::int32_t id) {
    gfx::GfxDword image = gfx::FrameOf(gfx::Animation(self->graphics, kCursorAnimation), id);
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
    // (index 9 when not found: the dword after the table is read; kept)
    return static_cast<std::uint32_t>(
        PostToWindow(self->window, kMessageSetCursor, table[index].resource, 0));
}

}  // namespace

std::uint32_t __fastcall CDrawer_SetMouseCursor(CDrawer* self, void* edx, std::int32_t id);
std::uint32_t __fastcall CDrawer_RestoreSurfaces(CDrawer* self, void* edx);
void __fastcall CDrawer_ReleaseSurfaces(CDrawer* self, void* edx, std::uint32_t keepGraphics);
std::uint32_t __fastcall CDrawer_CreateSurfaces(CDrawer* self, void* edx, std::uint32_t flag);
std::uint32_t __fastcall CDrawer_SetConfiguredDisplayMode(CDrawer* self, void* edx);

using SetMouseCursorFn = decltype(&CDrawer_SetMouseCursor);
using RestoreSurfacesFn = decltype(&CDrawer_RestoreSurfaces);
using ReleaseSurfacesFn = decltype(&CDrawer_ReleaseSurfaces);
using CreateSurfacesFn = decltype(&CDrawer_CreateSurfaces);
using SetConfiguredDisplayModeFn = decltype(&CDrawer_SetConfiguredDisplayMode);

S3RE_HOOK(0x0042cb60, CDrawer_SetMouseCursor, SetMouseCursorFn, Original_CDrawer_SetMouseCursor,
          CDrawer_SetMouseCursor);
S3RE_HOOK(0x0042cb30, CDrawer_RestoreSurfaces, RestoreSurfacesFn, Original_CDrawer_RestoreSurfaces,
          CDrawer_RestoreSurfaces);
S3RE_HOOK(0x0042caa0, CDrawer_ReleaseSurfaces, ReleaseSurfacesFn, Original_CDrawer_ReleaseSurfaces,
          CDrawer_ReleaseSurfaces);
S3RE_HOOK(0x0042ca90, CDrawer_CreateSurfaces, CreateSurfacesFn, Original_CDrawer_CreateSurfaces,
          CDrawer_CreateSurfaces);
S3RE_HOOK(0x0042ca70, CDrawer_SetConfiguredDisplayMode, SetConfiguredDisplayModeFn,
          Original_CDrawer_SetConfiguredDisplayMode, CDrawer_SetConfiguredDisplayMode);

// Purpose: changes the mouse cursor (pointer, wait, building placement,
// ...): drawn into the software cursor's surface, or as the Windows cursor
// the game window's thread sets.
std::uint32_t __fastcall CDrawer_SetMouseCursor(CDrawer* self, void* /*edx*/, std::int32_t id) {
    if (self->cursor_id == id) {
        return static_cast<std::uint32_t>(id);
    }
    self->cursor_id = id;
    if (self->software_cursor != 0) {
        return DrawSoftwareCursor(self, id);
    }
    return PostWindowsCursor(self, id);
}

// Purpose: after the surfaces were lost (e.g. the game was switched away
// from), restores them and draws the current cursor again.
std::uint32_t __fastcall CDrawer_RestoreSurfaces(CDrawer* self, void* /*edx*/) {
    return self->CDrawer::RestoreSurfaces();
}

std::uint32_t CDrawer::RestoreSurfaces() {
    S3RE_CALL(kGameDrawerRestoreSurfaces, DirectX_CGameDrawer_RestoreSurfaces)(this, nullptr);
    const std::int32_t cursor = cursor_id;
    if (cursor == kNoCursor) {
        return static_cast<std::uint32_t>(cursor);
    }
    cursor_id = kNoCursor;
    return SetMouseCursor(static_cast<std::uint32_t>(cursor));
}

// Purpose: releases the drawing surfaces (before a display mode change or
// at the end), and with them the graphics data unless they are kept.
void __fastcall CDrawer_ReleaseSurfaces(CDrawer* self, void* /*edx*/, std::uint32_t keepGraphics) {
    self->CDrawer::ReleaseSurfaces(keepGraphics);
}

void CDrawer::ReleaseSurfaces(std::uint32_t keepGraphics) {
    PostToWindow(window, kMessageSurfacesReleased, 0, 0);
    if (text_surface != nullptr) {
        framework::DestructorOf(text_surface).DeletingDestructor(1);
    }
    text_surface = nullptr;
    S3RE_CALL(kGameDrawerReleaseSurfaces, DirectX_CGameDrawer_ReleaseSurfaces)(this, nullptr, keepGraphics);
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

// Purpose: creates the drawing surfaces (slot 11 forwards to CDrawer's
// InitSurfaces).
std::uint32_t __fastcall CDrawer_CreateSurfaces(CDrawer* self, void* /*edx*/, std::uint32_t flag) {
    return self->CDrawer::CreateSurfaces(flag);
}

std::uint32_t CDrawer::CreateSurfaces(std::uint32_t keepGraphics) { return InitSurfaces(keepGraphics); }

// Purpose: switches to the display mode of the game's settings.
std::uint32_t __fastcall CDrawer_SetConfiguredDisplayMode(CDrawer* self, void* /*edx*/) {
    return self->CDrawer::SetConfiguredDisplayMode();
}

std::uint32_t CDrawer::SetConfiguredDisplayMode() {
    return SetDisplayMode(static_cast<std::uint32_t>(g_displayWidth.get()),
                          static_cast<std::uint32_t>(g_displayHeight.get()),
                          static_cast<std::uint32_t>(g_displayBitsPerPixel.get()), 0, 0);
}

}  // namespace s3re::game
