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

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/list_view_access.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "test/difftest.h"
#include "test/fake_win32.h"
#include "test/unwind_marker.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/gfx_draw.cpp
void __fastcall GfxDword_DrawGuiImage(const void* self, void*, const gfx::SurfaceDesc* desc, std::uint32_t pos,
                                     gfx::ClipRect clip, std::uint32_t brightness);
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
// framework/directx_draw.cpp
std::uint32_t __fastcall DirectX_CSurface_Lock(void* self, void*, void* rect, void* desc, std::uint32_t flags);
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(void* self, void*, std::uint32_t out, std::uint32_t id);
// graphics/directx_surface.cpp
std::int32_t __fastcall DirectX_CSurface_CheckResult(void* self, void*, std::int32_t hr, const char* where);
// graphics/gfx_images.cpp
std::uint32_t __fastcall GfxDword_IsValid(void* self, void*);
// graphics/graphics_helpers.cpp
void* __fastcall Point16_Construct(void* self, void*, std::uint32_t x, std::uint32_t y);
// ui/screen_element.cpp
RECT* __fastcall CScreenElement_Rect(void* self, void*);
std::uint32_t __cdecl Dialog_GraphicsData();
std::uint32_t __fastcall CScreenGroup_Draw(void* self, void*, std::uint32_t surface, const RECT* rectA,
                                           const RECT* rectB);
std::uint32_t __fastcall CScreenGroup_FillBackground(void* self, void*, void* surface, const RECT* rect);

namespace {

using namespace ui::list_view;  // NOLINT: Field, VirtualBase, CallAt, Thiscall*

constexpr std::uintptr_t kGroupDraw = 0x00417480;            // CScreenGroup::Draw (ours)
constexpr std::uintptr_t kGroupFillBackground = 0x00417460;  // CScreenGroup::FillBackground (ours)
constexpr std::uintptr_t kSurfaceLock = 0x005bf050;          // DirectX::CSurface::Lock (ours)
constexpr std::uintptr_t kCheckResult = 0x005bf2e0;          // DirectX::CSurface::CheckResult (ours)
constexpr std::uintptr_t kPoint16 = 0x005fdab0;              // Point16::Point16 (ours)
constexpr std::uintptr_t kGraphicsData = 0x004168c0;         // Dialog::GraphicsData (ours)
constexpr std::uintptr_t kGuiImagePointer = 0x005fac70;      // CGraphicsData::GuiImagePointer (ours)
constexpr std::uintptr_t kDrawGuiImage = 0x005f64c0;         // GfxDword::DrawGuiImage (ours)
constexpr std::uintptr_t kImageIsValid = 0x005f6460;         // GfxDword::IsValid (ours)
constexpr std::uintptr_t kElementRect = 0x004156d0;          // CScreenElement::Rect (ours)

constexpr std::int32_t kSurfaceLostResult = static_cast<std::int32_t>(0x887601c2);  // DDERR_SURFACELOST
constexpr std::uint32_t kUnlockSlot = 0x80;    // IDirectDrawSurface::Unlock
constexpr std::uint32_t kDescBytes = 0x6c;     // sizeof(DDSURFACEDESC)
constexpr std::size_t kDescSurface = 0x24;     // DDSURFACEDESC::lpSurface
constexpr std::uint32_t kOpaque = 0xff;        // DrawGuiImage's alpha
constexpr std::int32_t kSurfaceInterface = 8;  // CSurface: the IDirectDrawSurface*

// CVScrollBar's fields, relative to its element (the object's +0x2f4).
constexpr std::int32_t kTrack = -0x24;     // RECT, +0x2d0
constexpr std::int32_t kRange = -0x14;     // +0x2e0
constexpr std::int32_t kPosition = -0x10;  // +0x2e4
constexpr std::int32_t kPage = -0x0c;      // +0x2e8
constexpr std::int32_t kScrollGroupPart = -0x23c;  // CScreenGroup::Draw's `this` (+0xb8)
constexpr std::int32_t kScrollVbPtr = -0x2f0;      // +4
constexpr std::uint32_t kThumbTop = 0x20002;
constexpr std::uint32_t kThumbMiddle = 0x20003;
constexpr std::uint32_t kThumbBottom = 0x20004;
constexpr LONG kThumbCap = 8;  // the top and bottom images' height

// CDialog's, relative to its element (+0xc4).
constexpr std::int32_t kDialogVbPtr = -0xc0;         // +4
constexpr std::int32_t kDialogBackground = -0x10;    // GfxDword, +0xb4
constexpr std::int32_t kDialogGroupPart = -0x0c;     // +0xb8

struct SurfaceDesc {
    std::uint8_t bytes[kDescBytes];
};

using UnlockFn = std::int32_t(__stdcall*)(std::uint32_t self, void* bits);
using GraphicsDataFn = std::uint32_t(__stdcall*)();
using DrawGuiImageFn = std::uint32_t(__fastcall*)(std::uint32_t image, void* edx, SurfaceDesc* desc,
                                                  std::uint32_t point, RECT rect, std::uint32_t alpha);

// The CRT's _ftol (0x61fe98): truncation through a 64-bit integer, EAX is
// the low dword (0 for NaN and out of range).
std::int32_t Ftol(double value) {
    if (!(value > -9223372036854775808.0 && value < 9223372036854775808.0)) {
        return 0;
    }
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int64_t>(value)));
}

LONG Plus(LONG a, LONG b) { return static_cast<LONG>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b)); }
LONG Minus(LONG a, LONG b) { return static_cast<LONG>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b)); }

void Lock(std::uint32_t surface, SurfaceDesc* desc) {
    std::memset(desc, 0, sizeof(*desc));
    const std::uint32_t size = kDescBytes;
    std::memcpy(desc->bytes, &size, 4);
    S3RE_CALL(kSurfaceLock, DirectX_CSurface_Lock)(reinterpret_cast<void*>(surface), nullptr, nullptr, desc, 0);
}

// Unlock checked with "CSurface::DDUnlock", once more on DDERR_SURFACELOST.
std::int32_t Unlock(std::uint32_t surface, const SurfaceDesc& desc) {
    void* bits = nullptr;
    std::memcpy(&bits, desc.bytes + kDescSurface, 4);
    const std::int32_t result = [&] {
        const std::uint32_t iface = Field<std::uint32_t>(surface, kSurfaceInterface);
        const std::int32_t hr = Slot<UnlockFn>(iface, kUnlockSlot)(iface, bits);
        return S3RE_CALL(kCheckResult, DirectX_CSurface_CheckResult)(reinterpret_cast<void*>(surface), nullptr, hr,
                                                                     texts::kDDUnlock);
    }();
    if (result != kSurfaceLostResult) {
        return result;
    }
    const std::uint32_t iface = Field<std::uint32_t>(surface, kSurfaceInterface);
    const std::int32_t hr = Slot<UnlockFn>(iface, kUnlockSlot)(iface, bits);
    return S3RE_CALL(kCheckResult, DirectX_CSurface_CheckResult)(reinterpret_cast<void*>(surface), nullptr, hr,
                                                                 texts::kDDUnlock);
}


// One GUI image at `part`'s top-left, clipped to `clip`.
void DrawPart(SurfaceDesc* desc, const RECT* clip, const RECT& part, std::uint32_t image) {
    RECT clipped;
    g_importIntersectRect.get()(&clipped, clip, &part);
    std::uint32_t point = 0;
    S3RE_CALL(kPoint16, Point16_Construct)(&point, nullptr, static_cast<std::uint32_t>(part.left),
                                           static_cast<std::uint32_t>(part.top));
    std::uint32_t found = 0;  // GuiImagePointer's out value (unused here)
    const std::uint32_t data = S3RE_CALL_AS(kGraphicsData, Dialog_GraphicsData, GraphicsDataFn)();
    const std::uint32_t gfx = S3RE_CALL(kGuiImagePointer, CGraphicsData_GuiImagePointer)(
        reinterpret_cast<void*>(data), nullptr, Address(&found), image);
    S3RE_CALL_AS(kDrawGuiImage, GfxDword_DrawGuiImage, DrawGuiImageFn)(gfx, nullptr, desc, point, clipped, kOpaque);
}

// The thumb rect (see the header): x87 code done in double.
RECT ThumbRect(std::uintptr_t self) {
    const RECT& track = Field<RECT>(self, kTrack);
    const std::int32_t range = Field<std::int32_t>(self, kRange);
    if (range == 0) {
        return track;
    }
    const std::int32_t position = Field<std::int32_t>(self, kPosition);
    const std::int32_t rest = static_cast<std::int32_t>(Minus(range, position));
    std::int32_t visible = Field<std::int32_t>(self, kPage);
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
    const RECT thumb{track.left, thumbStart, track.right, Plus(thumbSize, thumbStart)};
    RECT clipped;
    g_importIntersectRect.get()(&clipped, &track, &thumb);
    return clipped;
}

}  // namespace

// Purpose: Draws a vertical scroll bar: its buttons, then the thumb (top,
// middle and bottom images) sized and placed by the visible part of the
// range.
std::int32_t __fastcall CVScrollBar_Draw(std::uintptr_t self, void*, std::uint32_t surface, const RECT* clip,
                                         std::uint32_t rect) {
    const RECT thumb = ThumbRect(self);
    S3RE_CALL(kGroupDraw, CScreenGroup_Draw)(reinterpret_cast<void*>(self + kScrollGroupPart), nullptr, surface,
                                             reinterpret_cast<const RECT*>(Address(clip)),
                                             reinterpret_cast<const RECT*>(rect));
    SurfaceDesc desc;
    Lock(surface, &desc);
    msvc6::CatchAllCleanUpRethrow([&] {
        (void)VirtualBase(self, kScrollVbPtr);  // the element passed as ECX of GraphicsData (unused)
        const RECT top{thumb.left, thumb.top, thumb.right,
                       Plus(thumb.top, kThumbCap) < thumb.bottom ? Plus(thumb.top, kThumbCap) : thumb.bottom};
        DrawPart(&desc, clip, top, kThumbTop);
        const LONG middleTop = Plus(thumb.top, kThumbCap) < thumb.bottom ? Plus(thumb.top, kThumbCap) : thumb.bottom;
        const LONG middleBottom =
            Minus(thumb.bottom, kThumbCap) > thumb.top ? Minus(thumb.bottom, kThumbCap) : thumb.top;
        DrawPart(&desc, clip, RECT{thumb.left, middleTop, thumb.right, middleBottom}, kThumbMiddle);
        const LONG bottomTop = Minus(thumb.bottom, kThumbCap) > thumb.top ? Minus(thumb.bottom, kThumbCap) : thumb.top;
        DrawPart(&desc, clip, RECT{thumb.left, bottomTop, thumb.right, thumb.bottom}, kThumbBottom);
    }, [&] { Unlock(surface, desc); });
    return Unlock(surface, desc);
}

// Purpose: Fills a dialog's background: its background image at the
// dialog's top-left when it has one, else the group's plain fill.
std::uint32_t __fastcall CDialog_FillBackground(std::uintptr_t self, void*, std::uint32_t surface,
                                                const RECT* clip) {
    const auto* rectTop = reinterpret_cast<const LONG*>(reinterpret_cast<std::uint32_t>(S3RE_CALL(
        kElementRect, CScreenElement_Rect)(reinterpret_cast<void*>(VirtualBase(self, kDialogVbPtr)), nullptr)));
    const LONG top = rectTop[1];
    const auto* rectLeft = reinterpret_cast<const LONG*>(reinterpret_cast<std::uint32_t>(S3RE_CALL(
        kElementRect, CScreenElement_Rect)(reinterpret_cast<void*>(VirtualBase(self, kDialogVbPtr)), nullptr)));
    const LONG left = rectLeft[0];
    std::uint32_t point = 0;
    S3RE_CALL(kPoint16, Point16_Construct)(&point, nullptr, static_cast<std::uint32_t>(left),
                                           static_cast<std::uint32_t>(top));
    const std::uintptr_t image = self + kDialogBackground;
    if (static_cast<std::uint8_t>(
            S3RE_CALL(kImageIsValid, GfxDword_IsValid)(reinterpret_cast<void*>(image), nullptr)) == 0) {
        return S3RE_CALL(kGroupFillBackground, CScreenGroup_FillBackground)(
            reinterpret_cast<void*>(self + kDialogGroupPart), nullptr, reinterpret_cast<void*>(surface),
            reinterpret_cast<const RECT*>(Address(clip)));
    }
    SurfaceDesc desc;
    Lock(surface, &desc);
    msvc6::CatchAllCleanUpRethrow(
        [&] {
            S3RE_CALL_AS(kDrawGuiImage, GfxDword_DrawGuiImage, DrawGuiImageFn)(static_cast<std::uint32_t>(image), nullptr, &desc, point,
                                                            *clip, kOpaque);
        },
        [&] { Unlock(surface, desc); });
    return static_cast<std::uint32_t>(Unlock(surface, desc));
}

using ScrollBarDrawFn = std::int32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t surface,
                                                  const RECT* clip, std::uint32_t rect);
using DialogFillBackgroundFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t surface,
                                                          const RECT* clip);

S3RE_HOOK(0x0041e580, CVScrollBar_Draw, ScrollBarDrawFn, Original_CVScrollBar_Draw, CVScrollBar_Draw);
S3RE_HOOK(0x00427b80, CDialog_FillBackground, DialogFillBackgroundFn, Original_CDialog_FillBackground,
          CDialog_FillBackground);


#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): `this` at kThis (random bytes), the
// surface a CSurface in the buffer with a fake COM interface (Unlock
// recorded), every callee a recording stub except Point16 and
// CScreenElement::Rect (ours, real: their results are dereferenced) and
// IntersectRect. GuiImagePointer's out argument is a dead stack slot in the
// original: its stub records only the id. One case in three makes the n-th
// recorded call throw a game exception from a frame whose unwinding is
// recorded too (test::ThrowUnwinding): the unlock in the catch block must
// come after that frame unwound.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kSurfaceAt = 0x3000;
constexpr std::size_t kIfaceAt = 0x3040;
constexpr std::size_t kClipAt = 0x0100;
constexpr std::size_t kRectArgAt = 0x0120;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;

struct ThrowPlan {
    int calls = 0;
    int throwAt = -1;
    bool imageValid = false;
};
ThrowPlan g_plan;
int g_thrown = 0;

constexpr std::uint32_t kUnwindMarker = 0xf1f1f1f1u;  // recorded when the throwing frame unwinds

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    if (g_plan.calls++ == g_plan.throwAt) {
        test::ThrowUnwinding(
            [] {
                S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kDDUnlock.c_str(), texts::kDialogFile.c_str(),
                                                             1);
            },
            [] { kit::Record(kUnwindMarker, 0, nullptr, 0); });
    }
    std::uint32_t hash = call.callee * 2654435761u;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    hash ^= hash >> 9;
    if (call.callee == kCheckResult) {
        return (hash & 3) == 0 ? static_cast<std::uint32_t>(kSurfaceLostResult) : hash & 0xff;
    }
    if (call.callee == kImageIsValid) {
        return g_plan.imageValid ? 0x101 : 0x100;  // AL 1 or 0 (picked per case)
    }
    return hash & 0xffff;
}

std::uint32_t __fastcall GuiImagePointerStub(std::uint32_t self, void*, std::uint32_t, std::uint32_t id) {
    const std::uint32_t args[1] = {id};
    return kit::Record(kGuiImagePointer, self, args, 1, false);
}

template <typename Fn>
std::uint32_t Catching(test::Rng& r, int calls, Fn fn) {
    g_plan = ThrowPlan{};
    g_plan.throwAt = r.Chance(1, 3) ? static_cast<int>(r.Below(static_cast<std::uint32_t>(calls))) : -1;
    g_plan.imageValid = r.Chance(1, 2);
    test::CaughtException caught;
    __try {
        return fn();
    } __except (test::CatchGameException(GetExceptionInformation(), &caught)) {
        ++g_thrown;
        return 0xdead;
    }
}

std::int32_t Coordinate(test::Rng& r) {
    return r.Chance(1, 12) ? static_cast<std::int32_t>(r.Next32()) : r.Range(-40, 600);
}

void PutRect(test::Rng& r, std::uint8_t* b, std::size_t at) {
    const std::int32_t left = Coordinate(r), top = Coordinate(r);
    kit::Put(b, at, static_cast<std::uint32_t>(left));
    kit::Put(b, at + 4, static_cast<std::uint32_t>(top));
    kit::Put(b, at + 8, static_cast<std::uint32_t>(r.Chance(1, 8) ? Coordinate(r) : left + r.Range(0, 40)));
    kit::Put(b, at + 12, static_cast<std::uint32_t>(r.Chance(1, 8) ? Coordinate(r) : top + r.Range(0, 400)));
}

void SetUpSurface(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kSurfaceAt + 8, kIfaceAt);
    kit::FakeComObject(b, kIfaceAt);
    PutRect(r, b, kClipAt);
    PutRect(r, b, kRectArgAt);
}

// A scroll bar's element at kThis: the track, range, position and page
// (often values whose thumb lands on .5: range 4 and an odd height).
void SetUpScrollBar(test::Rng& r, std::uint8_t* b) {
    SetUpSurface(r, b);
    PutRect(r, b, kThis - 0x24);
    const std::uint32_t pick = r.Below(8);
    std::int32_t range = 0, position = 0, page = 0;
    if (pick == 0) {
        range = 0;
    } else if (pick < 4) {
        range = 4;
        position = r.Range(-1, 5);
        page = r.Range(0, 5);
        const std::int32_t top = r.Range(0, 300);
        kit::Put(b, kThis - 0x20, static_cast<std::uint32_t>(top));
        kit::Put(b, kThis - 0x18, static_cast<std::uint32_t>(top + 2 * r.Range(0, 60) + 1));
    } else if (pick < 7) {
        range = r.Range(1, 200);
        position = r.Range(-5, range + 5);
        page = r.Range(-3, range + 5);
    } else {
        range = static_cast<std::int32_t>(r.Next32());
        position = static_cast<std::int32_t>(r.Next32());
        page = static_cast<std::int32_t>(r.Next32());
        if (range == 0) {
            range = 1;
        }
    }
    kit::Put(b, kThis - 0x14, static_cast<std::uint32_t>(range));
    kit::Put(b, kThis - 0x10, static_cast<std::uint32_t>(position));
    kit::Put(b, kThis - 0x0c, static_cast<std::uint32_t>(page));
    kit::VbPtr(b, kThis - 0x2f0, 0x2f0, 3);
}

// A dialog's element at kThis: the vbptr (at this-0xc0) back to it, its rect.
void SetUpDialog(test::Rng& r, std::uint8_t* b) {
    SetUpSurface(r, b);
    kit::VbPtr(b, kThis - 0xc0, 0xc0, 3);
    PutRect(r, b, kThis + 8);
}

struct Members {
    ScrollBarDrawFn draw = &CVScrollBar_Draw;
    DialogFillBackgroundFn fill = &CDialog_FillBackground;
};

void CompareAll(test::Context& ctx, const Members& ours, const Members& original, int cases) {
    kit::Stubs stubs;
    stubs.This<kGroupDraw, 3>()
        .This<kGroupFillBackground, 2>()
        .This<kSurfaceLock, 3>()
        .This<kCheckResult, 2>()
        .Std<kGraphicsData, 0>()
        .This<kDrawGuiImage, 7>()
        .This<kImageIsValid, 0>();
    test::ScopedJump guiImage(kGuiImagePointer, reinterpret_cast<const void*>(&GuiImagePointerStub));
    auto draw = [](ScrollBarDrawFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            return Catching(r, 9, [&] {
                return static_cast<std::uint32_t>(fn(base + kThis, nullptr,
                                                     static_cast<std::uint32_t>(base + kSurfaceAt),
                                                     reinterpret_cast<const RECT*>(base + kClipAt),
                                                     static_cast<std::uint32_t>(base + kRectArgAt)));
            });
        };
    };
    kit::Compare(ctx, "CVScrollBar::Draw", cases, &SetUpScrollBar, draw(original.draw), draw(ours.draw),
                 0xffffffffu, &Effect);
    auto fill = [](DialogFillBackgroundFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            return Catching(r, 4, [&] {
                return fn(base + kThis, nullptr, static_cast<std::uint32_t>(base + kSurfaceAt),
                          reinterpret_cast<const RECT*>(base + kClipAt));
            });
        };
    };
    kit::Compare(ctx, "CDialog::FillBackground", cases, &SetUpDialog, fill(original.fill), fill(ours.fill),
                 0xffffffffu, &Effect);
}

// A track one pixel shorter.
std::int32_t __fastcall WrongDraw(std::uintptr_t self, void* edx, std::uint32_t surface, const RECT* clip,
                                  std::uint32_t rect) {
    Field<std::int32_t>(self, kTrack + 12) -= 1;
    const std::int32_t result = CVScrollBar_Draw(self, edx, surface, clip, rect);
    Field<std::int32_t>(self, kTrack + 12) += 1;
    return result;
}

// Draws the image even when it is not valid.
std::uint32_t __fastcall WrongFill(std::uintptr_t self, void*, std::uint32_t surface, const RECT* clip) {
    SurfaceDesc desc;
    Lock(surface, &desc);
    S3RE_CALL_AS(kDrawGuiImage, GfxDword_DrawGuiImage, DrawGuiImageFn)(static_cast<std::uint32_t>(self + kDialogBackground), nullptr,
                                                    &desc, 0, *clip, kOpaque);
    return static_cast<std::uint32_t>(Unlock(surface, desc));
}

// Wrong (the old version): the catch (...)'s unlock in an SEH filter, i.e.
// before the throwing frame unwinds.
int UnlockInFilter(std::uint32_t surface, const SurfaceDesc* desc) {
    Unlock(surface, *desc);
    return EXCEPTION_CONTINUE_SEARCH;
}
std::uint32_t __fastcall WrongFillFilterOrder(std::uintptr_t self, void*, std::uint32_t surface, const RECT* clip) {
    const auto* rectTop = reinterpret_cast<const LONG*>(CallAt<Thiscall0>(kElementRect)(VirtualBase(self, kDialogVbPtr),
                                                                                          nullptr));
    const LONG top = rectTop[1];
    const auto* rectLeft = reinterpret_cast<const LONG*>(CallAt<Thiscall0>(kElementRect)(VirtualBase(self, kDialogVbPtr),
                                                                                           nullptr));
    const LONG left = rectLeft[0];
    std::uint32_t point = 0;
    S3RE_CALL(kPoint16, Point16_Construct)(&point, nullptr, static_cast<std::uint32_t>(left),
                                           static_cast<std::uint32_t>(top));
    const std::uintptr_t image = self + kDialogBackground;
    if (static_cast<std::uint8_t>(CallAt<Thiscall0>(kImageIsValid)(image, nullptr)) == 0) {
        return CallAt<Thiscall2>(kGroupFillBackground)(self + kDialogGroupPart, nullptr, surface, Address(clip));
    }
    SurfaceDesc desc;
    Lock(surface, &desc);
    __try {
        S3RE_CALL_AS(kDrawGuiImage, GfxDword_DrawGuiImage, DrawGuiImageFn)(static_cast<std::uint32_t>(image), nullptr, &desc, point,
                                                        *clip, kOpaque);
    } __except (UnlockInFilter(surface, &desc)) {
    }
    return static_cast<std::uint32_t>(Unlock(surface, desc));
}

Members OriginalMembers() {
    Members original;
    original.draw = Original_CVScrollBar_Draw;
    original.fill = Original_CDialog_FillBackground;
    return original;
}

}  // namespace

S3RE_TEST(UiSurfaceDraws_MatchOriginal) {
    g_thrown = 0;
    CompareAll(ctx, Members{}, OriginalMembers(), 2000);
    S3RE_EXPECT(g_thrown > 500);  // the catch (...) blocks ran
}

S3RE_TEST(UiSurfaceDraws_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 3; ++k) {
        Members wrong;
        if (k == 0) {
            wrong.draw = &WrongDraw;
        } else if (k == 1) {
            wrong.fill = &WrongFill;
        } else {
            wrong.fill = &WrongFillFilterOrder;  // only the unlock's order differs
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, OriginalMembers(), 300);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong draw %d not caught", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
