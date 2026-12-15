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

#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "game/ui/dialog_test_kit.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/gfx_draw.cpp
void __fastcall GfxDword_DrawSprite(const void* self, void*, const gfx::SurfaceDesc* desc, const std::uint32_t* pos,
                                   const gfx::ClipRect* clip, std::uint32_t brightness, std::uint32_t fraction);
// framework/directx_draw.cpp
std::uint32_t __fastcall DirectX_CSurface_Lock(void* self, void*, void* rect, void* desc, std::uint32_t flags);
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_AnimationPointer(void* self, void*, std::uint32_t out, std::uint32_t id);
// graphics/gfx_images.cpp
std::uint32_t __fastcall Point16_Negate(void* self, void*, std::uint32_t out);
// graphics/mouse_surface.cpp
std::uint32_t __fastcall CMouseSurface_Clear(void* self, void*);
std::uint32_t __fastcall CMouseSurface_Hide(void* self, void*);
std::uint32_t __fastcall CMouseSurface_SetHotspot(void* self, void*, std::int32_t x, std::int32_t y);
std::uint32_t __fastcall CMouseSurface_Show(void* self, void*);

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
S3RE_CODE_CONSTANT std::uintptr_t kCheckResult = S3RE_CODE(0x005bf2e0, DirectX_CSurface_CheckResult);         // DirectX::CSurface::CheckResult(hr, where) ret 8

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
            const std::uint32_t* position = S3RE_CALL_AS(kNegate, Point16_Negate, NegateFn)(&offset, nullptr, &negated);
            S3RE_CALL_AS(kDrawSprite, GfxDword_DrawSprite, DrawSpriteFn)(image, nullptr, desc, position, &clip, kFullBrightness,
                                                        kWholeSprite);
        },
        [&] { UnlockChecked(AsPointer(self->mouse_surface), desc->surface); });
}

// 0x4986fe..0x498814: frame `cursor` drawn into the mouse surface.
std::uint32_t DrawSoftwareCursor(CDrawer* self, std::int32_t cursor) {
    void* const mouse = AsPointer(self->mouse_surface);
    if (self->cursor == kNoCursor) {
        S3RE_CALL(kShowMouse, CMouseSurface_Show)(mouse, nullptr);
    }
    std::uint32_t slot = 0;
    const auto* const list = reinterpret_cast<const ImageList*>(static_cast<std::uintptr_t>(
        *reinterpret_cast<std::uint32_t*>(S3RE_CALL(kAnimationPointer, CGraphicsData_AnimationPointer)(
            AsPointer(self->graphics), nullptr, reinterpret_cast<std::uint32_t>(&slot), kCursorAnimation))));
    const std::uint32_t frameOffset =
        (cursor >= 0 && cursor < list->count) ? list->offsets[cursor] : list->offsets[0];
    const std::uint32_t image = reinterpret_cast<std::uint32_t>(list) + frameOffset;  // a GfxDword
    const std::uint32_t offset = reinterpret_cast<const ImageHeader*>(static_cast<std::uintptr_t>(image))->offset;
    const auto x = static_cast<std::int16_t>(offset & 0xffff);
    const auto y = static_cast<std::int16_t>(offset >> 16);
    S3RE_CALL(kSetHotspot, CMouseSurface_SetHotspot)(mouse, nullptr, -x, -y);
    S3RE_CALL(kClearMouseSurface, CMouseSurface_Clear)(mouse, nullptr);
    SurfaceDesc desc;
    S3RE_CALL(kSurfaceLock, DirectX_CSurface_Lock)(mouse, nullptr, nullptr, &desc, 0);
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
        result = S3RE_CALL(kHideMouse, CMouseSurface_Hide)(AsPointer(self->mouse_surface), nullptr);
    } else {
        result = DrawSoftwareCursor(self, cursor);
    }
    self->cursor = cursor;
    return result;
}

using MenuDrawerSetCursorFn = decltype(&MenuDrawer_SetCursor);
S3RE_HOOK(0x004986b0, MenuDrawer_SetCursor, MenuDrawerSetCursorFn, Original_MenuDrawer_SetCursor,
          MenuDrawer_SetCursor);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the drawer, its mouse
// surface (its IDirectDrawSurface a scene FakeCom: Unlock recorded, its
// result from the run's Rng) and the cursor animation list in the scene;
// the mouse-surface members, AnimationPointer (gives the list), Lock (sets
// lpSurface), Negate, DrawSprite and CheckResult (DDERR_SURFACELOST one
// time in three) recording stubs, one case in five the n-th of them
// throwing a game exception; PostMessageA a recording stub in the import
// table. Cursors -1..12 and a few large ones; no mouse surface one
// case in three. Compared: the scene, the calls, EAX.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kTestThis = 0x100;
constexpr std::size_t kTestMouse = 0x400;
constexpr std::size_t kTestSurface = 0x480;  // the FakeCom IDirectDrawSurface
constexpr std::size_t kTestList = 0x2000;
constexpr std::uint32_t kTestPostMessage = 0x0c0de802u;  // the import stub's id

void PatchImportSlot(std::uintptr_t slot, const void* stub) {
    const auto value = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(stub));
    test::PatchBytes(slot, &value, 4);
}

void Compare(test::Context& ctx, MenuDrawerSetCursorFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kAnimationPointer, 2>()
        .This<kHideMouse, 0>()
        .This<kShowMouse, 0>()
        .This<kSetHotspot, 2>()
        .This<kClearMouseSurface, 0>()
        .This<kSurfaceLock, 3>()
        .This<kNegate, 1>()
        .This<kDrawSprite, 5>()
        .This<kCheckResult, 2>();
    PatchImportSlot(g_importPostMessageA.address(),
                    reinterpret_cast<const void*>(&dt::StdStub<kTestPostMessage, 0, 1, 2, 3>));
    scene::ComSlot(0x80, 1);
    dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kAnimationPointer), 1u},
                            {static_cast<std::uint32_t>(kSurfaceLock), 2u},
                            {static_cast<std::uint32_t>(kNegate), 1u},
                            {static_cast<std::uint32_t>(kDrawSprite), 3u}};
    // DrawSprite's position is a 4-byte Point16 in a stack local: the kit's
    // 16-byte dump of stack arguments would also log the 12 frame bytes
    // behind it, whose layout differs between the original's frame and ours
    // (not behaviour). The effect below logs exactly the point instead.
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kAnimationPointer) {
            *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[0])) = scene::SceneAt(kTestList);
            *eax = args[0];
        } else if (id == kSurfaceLock) {
            reinterpret_cast<SurfaceDesc*>(static_cast<std::uintptr_t>(args[1]))->surface =
                AsPointer(scene::SceneAt(0x3000));
            *eax = 0;
        } else if (id == kNegate) {
            *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[0])) = 0x00fe00fdu;
            *eax = args[0];
        } else if (id == kDrawSprite) {
            scene::Log({*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(args[1]))});
        } else if (id == kCheckResult) {
            *eax = rng.Chance(1, 3) ? kSurfaceLost : rng.Next32();
        }
        return true;
    };
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        auto* drawer = reinterpret_cast<CDrawer*>(scene::ScenePtr(kTestThis));
        drawer->mouse_surface = fill.Chance(1, 3) ? 0 : scene::SceneAt(kTestMouse);
        drawer->cursor = fill.Chance(1, 3) ? kNoCursor : static_cast<std::int32_t>(fill.Below(10));
        scene::Put32(kTestMouse + 8, scene::SceneAt(kTestSurface));
        scene::Put32(kTestSurface, scene::Address(scene::ComVtable()));
        const std::uint8_t count = static_cast<std::uint8_t>(1 + fill.Below(12));
        s[kTestList + 7] = count;
        for (std::uint32_t f = 0; f < count; ++f) {
            scene::Put32(kTestList + 8 + 4 * f, 0x100 + 0x10 * f);
        }
        std::memcpy(initial, s, sizeof(initial));
        std::int32_t cursor = static_cast<std::int32_t>(fill.Below(14)) - 1;
        if (fill.Chance(1, 10)) {
            cursor = static_cast<std::int32_t>(fill.Next32());
        }
        const std::uint32_t self = scene::SceneAt(kTestThis);
        scene::RunOptions options;
        options.seed = fill.Next64();
        // One case in five the n-th stub call throws a game exception (real
        // ThrowOutOfMemory): through Negate / DrawSprite it reaches the
        // catch (...) that unlocks and rethrows (0x498819..0x498866).
        const int throwAt = fill.Chance(1, 5) ? static_cast<int>(fill.Below(10)) : -1;
        const scene::Result a = dt::RunCase(initial, options, throwAt, [&] {
            return Original_MenuDrawer_SetCursor(reinterpret_cast<CDrawer*>(self), nullptr, cursor);
        });
        const scene::Result b = dt::RunCase(initial, options, throwAt, [&] {
            return ours(reinterpret_cast<CDrawer*>(self), nullptr, cursor);
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "MenuDrawer_SetCursor", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
    test::UnpatchBytes(g_importPostMessageA.address());
    dt::Ctl().effect = nullptr;
    dt::Ctl().outputArgs.clear();
}

// Wrong: the cursor is remembered one too high.
std::uint32_t __fastcall WrongSetCursor(CDrawer* self, void* edx, std::int32_t cursor) {
    const std::uint32_t result = MenuDrawer_SetCursor(self, edx, cursor);
    self->cursor = cursor + 1;
    return result;
}

}  // namespace

S3RE_TEST(MenuDrawerSetCursor_MatchOriginal) {
    Compare(ctx, &MenuDrawer_SetCursor, 2000);
}

S3RE_TEST(MenuDrawerSetCursor_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongSetCursor, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
