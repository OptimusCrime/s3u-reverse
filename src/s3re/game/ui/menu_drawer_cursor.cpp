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

#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/catch_match.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {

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
constexpr std::uintptr_t kCheckResult = 0x005bf2e0;         // DirectX::CSurface::CheckResult(hr, where) ret 8

constexpr std::uint32_t kCursorAnimation = 0x20014;   // GFX group 2, animation list 0x14: the cursor images
constexpr std::uint32_t kSurfaceLost = 0x887601c2;    // DDERR_SURFACELOST
constexpr std::uint32_t kUnlockSlot = 0x80 / 4;       // IDirectDrawSurface::Unlock
constexpr std::int32_t kCursorSize = 32;              // the clip rectangle of the cursor image
constexpr std::uint32_t kFullBrightness = 255;
constexpr std::uint32_t kWholeSprite = 0x10000;       // DrawSprite's visible fraction (16.16)
constexpr std::int32_t kNoCursor = -1;
constexpr std::uint32_t kMessageSetCursor = 0x802;    // to the window: wParam = cursor resource

#pragma pack(push, 1)
struct ImageList {             // an animation list of CGraphicsData
    std::uint8_t unk00[7];
    std::uint8_t count;        // +0x07
    std::uint32_t offsets[1];  // +0x08 per frame the image's offset from the list
};
struct ImageHeader {
    std::uint8_t unk00[8];
    std::uint32_t offset;      // +0x08 Point16 drawing offset (x low word, y high word)
};
struct SurfaceDesc {           // DDSURFACEDESC
    std::uint8_t unk00[0x24];
    void* surface;             // +0x24 lpSurface
    std::uint8_t unk28[0x6c - 0x28];
};
struct ClipRect {
    std::int32_t left, top, right, bottom;
};
struct MouseSurfaceView {      // Dirk::CMouseSurface (a DirectX::CSurface)
    std::uint8_t unk00[0x08];
    void* interface;           // +0x08 the IDirectDrawSurface
};
#pragma pack(pop)
static_assert(offsetof(ImageList, count) == 7);
static_assert(offsetof(ImageList, offsets) == 8);
static_assert(offsetof(ImageHeader, offset) == 8);
static_assert(offsetof(SurfaceDesc, surface) == 0x24);
static_assert(sizeof(SurfaceDesc) == 0x6c);
static_assert(offsetof(MouseSurfaceView, interface) == 8);

using AnimationPointerFn = std::uint32_t*(__fastcall*)(void* graphics, void* edx, std::uint32_t* out, std::uint32_t id);
using SetHotspotFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::int32_t x, std::int32_t y);
using MemberFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using SurfaceLockFn = std::uint32_t(__fastcall*)(void* self, void* edx, void* rect, SurfaceDesc* desc,
                                                 std::uint32_t flags);
using NegateFn = std::uint32_t*(__fastcall*)(const std::uint32_t* point, void* edx, std::uint32_t* out);
using DrawSpriteFn = void(__fastcall*)(const std::uint32_t* image, void* edx, const SurfaceDesc* desc,
                                       const std::uint32_t* pos, const ClipRect* clip, std::uint32_t brightness,
                                       std::uint32_t fraction);
using CheckResultFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t hr, const char* where);
using UnlockFn = std::uint32_t(__stdcall*)(void* self, void* rect);

void* AsPointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }

// IDirectDrawSurface::Unlock of the pixels, checked as "CSurface::DDUnlock";
// repeated once when the surface was lost (0x4987c3.., 0x498819..).
std::uint32_t UnlockChecked(void* mouseSurface, void* pixels) {
    auto* const surface = static_cast<MouseSurfaceView*>(mouseSurface);
    const auto check = reinterpret_cast<CheckResultFn>(kCheckResult);
    auto unlock = [&] {
        void* const object = surface->interface;
        return (*static_cast<UnlockFn* const*>(object))[kUnlockSlot](object, pixels);
    };
    std::uint32_t result = check(surface, nullptr, unlock(), texts::kDDUnlock);
    if (result == kSurfaceLost) {
        result = check(surface, nullptr, unlock(), texts::kDDUnlock);
    }
    return result;
}

// 0x49877c..0x4987c3, the try block: the image drawn at its negated offset.
void DrawCursorImage(CDrawer* self, const std::uint32_t* image, const SurfaceDesc* desc) {
    const ClipRect clip{0, 0, kCursorSize, kCursorSize};
    const std::uint32_t offset = reinterpret_cast<const ImageHeader*>(static_cast<std::uintptr_t>(*image))->offset;
    std::uint32_t negated = 0;
    msvc6::CatchAllCleanUpRethrow(  // catch (...) { unlock; throw; } (0x498819)
        [&] {
            const std::uint32_t* position = reinterpret_cast<NegateFn>(kNegate)(&offset, nullptr, &negated);
            reinterpret_cast<DrawSpriteFn>(kDrawSprite)(image, nullptr, desc, position, &clip, kFullBrightness,
                                                        kWholeSprite);
        },
        [&] { UnlockChecked(AsPointer(self->mouse_surface), desc->surface); });
}

// 0x4986fe..0x498814: frame `cursor` drawn into the mouse surface.
std::uint32_t DrawSoftwareCursor(CDrawer* self, std::int32_t cursor) {
    void* const mouse = AsPointer(self->mouse_surface);
    if (self->cursor == kNoCursor) {
        reinterpret_cast<MemberFn>(kShowMouse)(mouse, nullptr);
    }
    std::uint32_t slot = 0;
    const auto* const list = reinterpret_cast<const ImageList*>(static_cast<std::uintptr_t>(
        *reinterpret_cast<AnimationPointerFn>(kAnimationPointer)(AsPointer(self->graphics), nullptr, &slot,
                                                                 kCursorAnimation)));
    const std::uint32_t frameOffset =
        (cursor >= 0 && cursor < list->count) ? list->offsets[cursor] : list->offsets[0];
    const std::uint32_t image = reinterpret_cast<std::uint32_t>(list) + frameOffset;  // a GfxDword
    const std::uint32_t offset = reinterpret_cast<const ImageHeader*>(static_cast<std::uintptr_t>(image))->offset;
    const auto x = static_cast<std::int16_t>(offset & 0xffff);
    const auto y = static_cast<std::int16_t>(offset >> 16);
    reinterpret_cast<SetHotspotFn>(kSetHotspot)(mouse, nullptr, -x, -y);
    reinterpret_cast<MemberFn>(kClearMouseSurface)(mouse, nullptr);
    SurfaceDesc desc;
    reinterpret_cast<SurfaceLockFn>(kSurfaceLock)(mouse, nullptr, nullptr, &desc, 0);
    DrawCursorImage(self, &image, &desc);
    return UnlockChecked(mouse, desc.surface);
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
        g_importPostMessageA.get()(reinterpret_cast<HWND>(static_cast<std::uintptr_t>(self->window)),
                                   kMessageSetCursor, resource, 0));
}

}  // namespace

// Purpose: changes the mouse cursor in the menus (hidden while a video
// plays, the pointer, the wait cursor): drawn into the software cursor's
// surface, or posted to the window as a Windows cursor.
std::uint32_t __fastcall MenuDrawer_SetCursor(CDrawer* self, void* /*edx*/, std::int32_t cursor) {
    std::uint32_t result = 0;
    if (self->mouse_surface == 0) {
        result = PostWindowsCursor(self, cursor);
    } else if (cursor == kNoCursor) {
        result = reinterpret_cast<MemberFn>(kHideMouse)(AsPointer(self->mouse_surface), nullptr);
    } else {
        result = DrawSoftwareCursor(self, cursor);
    }
    self->cursor = cursor;
    return result;
}

using MenuDrawerSetCursorFn = decltype(&MenuDrawer_SetCursor);
S3RE_HOOK_UNVERIFIED(0x004986b0, MenuDrawer_SetCursor, MenuDrawerSetCursorFn, Original_MenuDrawer_SetCursor,
                     MenuDrawer_SetCursor);

}  // namespace s3re::game
