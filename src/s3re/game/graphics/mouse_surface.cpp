// Dirk::CMouseSurface (Dirk\MenuShared.cpp): the software mouse cursor's
// surface.
//
// CMouseSurface::SetHotspot (0x00469130): thiscall (x, y) ret 8: under the
//   surface's critical section (+0x4c; Enter 0x60d670, Leave 0x60d680)
//   stores +0x6c = y, +0x68 = x: the offsets SetPosition 0x4691e0
//   subtracts from the mouse position. EAX = Leave's.
// CMouseSurface::Clear (0x00469310): thiscall (): under a CLock of +0x4c
//   (0x60da00 / 0x60da20): a zeroed DDSURFACEDESC (dwSize 0x6c) filled by
//   IDirectDrawSurface::GetSurfaceDesc (COM slot 0x58 of +8) and checked
//   by CSurface::CheckResult(hr, "CSurface::DDGetSurfaceDesc") (0x5bf2e0;
//   once more when that returns DDERR_SURFACELOST); CSurface::Lock(0,
//   &desc, 0) (0x5bf050); every 16-bit pixel of width x height zeroed row
//   by row (rows lPitch / 2 pixels apart, the width re-read per pixel);
//   IDirectDrawSurface::Unlock(lpSurface) (slot 0x80) checked as
//   "CSurface::DDUnlock" (retried once when lost); the DDOVERLAYFX at
//   +0x8c zeroed with dwSize 0x38 (and its +0xb4 / +0xb8 zeroed once more).
//   EAX = ~CLock's.

#include "game/graphics/mouse_surface_layout.h"
#include "game/framework/surface_access.h"
#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"
#include "system/drawing.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).

namespace {

constexpr std::uintptr_t kEnter = 0x0060d670;  // Win32::CCriticalSection::Enter
constexpr std::uintptr_t kLeave = 0x0060d680;  // Win32::CCriticalSection::Leave
constexpr std::uintptr_t kLockConstruct = 0x0060da00;  // Win32::CLock::CLock(section)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;    // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uintptr_t kCheckResult = S3RE_CODE(0x005bf2e0, DirectX_CSimpleSurface_CheckResult);    // DirectX::CSurface::CheckResult(hr, where)
constexpr std::uintptr_t kSurfaceLock = 0x005bf050;    // DirectX::CSurface::Lock(rect, desc, flags)

using ddraw::SurfaceDesc;
using framework::CSurface;
using gfx::CMouseSurface;

}  // namespace

void __fastcall CMouseSurface_SetHotspot(gfx::CMouseSurface* self, void* edx, std::int32_t x, std::int32_t y);
using SetHotspotFn = decltype(&CMouseSurface_SetHotspot);

S3RE_HOOK(0x00469130, CMouseSurface_SetHotspot, decltype(&CMouseSurface_SetHotspot), Original_CMouseSurface_SetHotspot,
          CMouseSurface_SetHotspot);

// Purpose: sets the cursor image's hotspot (the point of the image that is
// at the mouse position).
void __fastcall CMouseSurface_SetHotspot(gfx::CMouseSurface* self, void* /*edx*/, std::int32_t x, std::int32_t y) {
    self->lock.Enter();
    self->hotspot_y = y;
    self->hotspot_x = x;
    self->lock.Leave();
}

void __fastcall CMouseSurface_Clear(gfx::CMouseSurface* self, void* edx);
using ClearFn = decltype(&CMouseSurface_Clear);

S3RE_HOOK(0x00469310, CMouseSurface_Clear, decltype(&CMouseSurface_Clear), Original_CMouseSurface_Clear, CMouseSurface_Clear);

// Purpose: blanks the cursor surface (all pixels 0) before a new cursor
// image is drawn into it.
void __fastcall CMouseSurface_Clear(gfx::CMouseSurface* self, void* /*edx*/) {
    framework::CLock lock{};  // the scoped Win32::CLock
    lock.Lock(&self->lock);
    S3RE_TRY {
        SurfaceDesc desc{};
        desc.size = sizeof(SurfaceDesc);
        ddraw::GetSurfaceDescChecked(self, &desc);
        self->Lock(nullptr, &desc, 0);
        auto* row = static_cast<std::uint16_t*>(desc.surface);
        for (std::uint32_t y = 0; y < desc.height; ++y) {
            for (std::uint32_t x = 0; x < desc.width; ++x) {  // (the width is re-read per pixel)
                row[x] = 0;
            }
            row += static_cast<std::uint32_t>(desc.pitch) >> 1;
        }
        ddraw::UnlockChecked(self, desc.surface);
        // (The original zeroes src_key, +0xb4, a second time after setting the size.)
        std::memset(&self->overlay_fx, 0, sizeof(self->overlay_fx));
        self->overlay_fx.size = sizeof(self->overlay_fx);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 0
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

// ---------------------------------------------------------------------------
// wip/drawer-r9: the cursor overlay's lifetime, position and visibility.
//
// CMouseSurface::CMouseSurface (0x00468fe0): COverlaySurface() (0x5bfba0);
//   CCriticalSection(+0x4c) (0x60d650); +0x64 = +0x68 = +0x6c = 0, +0x70 =
//   400, +0x74 = 300, +0x78 = 1; vtable 0x6574f8. EAX = this.
// ~CMouseSurface (0x00469070): ~CCriticalSection(+0x4c) (0x60d660), then
//   ~CSurface (0x5bf240; no vtable store). EAX = ~CSurface's.
// Create (0x004690c0): (target, width, height, hotX, hotY) ret 14h: under
//   the section: COverlaySurface::Create(width, height) (0x5bfbc0); +0x6c =
//   hotY, +0x68 = hotX, +0x64 = target; +0x7c = the target's CSurface rect
//   (+0x38 of its virtual CSurface base). EAX = Leave's.
// Show (0x00469160): under the section: ++shown, SetPosition(x, y). EAX =
//   Leave's.
// Hide (0x00469190): under the section: --shown; at <= 0
//   COverlaySurface::Hide(target's CSurface base or 0) (0x5bfc50). EAX =
//   Leave's.
// SetPosition (0x004691e0; its exit 0x4692e3 is a separate start in the
//   inventory): (x, y) ret 8: under the section: +0x70 = x, +0x74 = y; the
//   cursor rect r = (x - hotX, y - hotY, rect.right + that, rect.bottom +
//   that); clip = IntersectRect(r, target rect); the source rect (rect.left -
//   clip.left + r.left, rect.top - clip.top + r.top, clip.right - r.right +
//   rect.right, clip.bottom - r.bottom + rect.bottom) (as the original
//   computes it); when shown > 0: COverlaySurface::UpdateOverlay(&source,
//   target base or 0, &clip, DDOVER_SHOW | DDOVER_DDFX | 0x80000 (0x86000),
//   &fx +0x8c) (0x5bfc70). The update sits in `try { } catch
//   (DirectX::CAppNotActiveException** e) { delete e; }` (the type
//   descriptor 0x69c3a0, ".PAPAV..."), which nothing in the game throws; ours
//   is an SEH filter (msvc6/catch_match.h). EAX = Leave's.
// IsOverlaySupported (0x00469470): under a CLock of the section:
//   CDirectDraw::DDGetCaps(&driver, &hel) (0x5bedb0) on the owner (+0xc);
//   true only if the driver caps have DDCAPS_OVERLAY (0x800), at least one
//   visible overlay (+0x44), not (DDCAPS_OVERLAYSTRETCH-like bit 0x4000
//   with +0x88 set and +0x8c clear), none of the alignment bits 0x1e, and
//   the colour-key caps have 0x2000. AL = the result, the rest of EAX
//   ~CLock's.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uintptr_t kOverlayCreate = 0x005bfbc0;     // COverlaySurface::Create(width, height) ret 8
constexpr std::uintptr_t kOverlayHide = 0x005bfc50;       // COverlaySurface::Hide(target) ret 4
constexpr std::uintptr_t kOverlayUpdate = 0x005bfc70;     // COverlaySurface::UpdateOverlay(src, target, dst, flags, fx)
constexpr std::uintptr_t kSectionConstruct = 0x0060d650;  // Win32::CCriticalSection::CCriticalSection
constexpr std::uintptr_t kSectionDestroy = 0x0060d660;    // Win32::CCriticalSection::~CCriticalSection
constexpr std::uintptr_t kDDGetCaps = 0x005bedb0;         // DirectX::CDirectDraw::DDGetCaps(driver, hel) ret 8

constexpr std::int32_t kStartX = 400;
constexpr std::int32_t kStartY = 300;
constexpr std::uint32_t kOverlayShow = 0x86000;  // raw-ok: DDOVER flag bits, not an offset; DDOVER_SHOW | DDOVER_DDFX | 0x80000 (DDOVER_KEYDESTOVERRIDE)
constexpr char kAppNotActivePointerPointerName[] = ".PAPAVCAppNotActiveException@DirectX@@";

// DDCAPS as IsOverlaySupported reads it (0x16c bytes).
constexpr std::uint32_t kCapsBytes = 0x16c;
constexpr std::size_t kCapsCaps = 0x04 / 4;
constexpr std::size_t kCapsColourKey = 0x0c / 4;
constexpr std::size_t kCapsMaxVisibleOverlays = 0x44 / 4;
constexpr std::size_t kCaps88 = 0x88 / 4;
constexpr std::size_t kCaps8C = 0x8c / 4;
constexpr std::uint32_t kCapsOverlay = 0x800;      // DDCAPS_OVERLAY
constexpr std::uint32_t kCaps4000 = 0x4000;
constexpr std::uint32_t kCapsAlignment = 0x1e;     // DDCAPS_ALIGNBOUNDARYDEST .. ALIGNSIZESRC
constexpr std::uint32_t kColourKey2000 = 0x2000;

int AppNotActiveFilter(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(
        record, type_descriptor::kCAppNotActiveExceptionPointerPointer, kAppNotActivePointerPointerName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

// 0x46929e..0x4692cc: the overlay update inside its try.
void UpdateOverlay(CMouseSurface* surface, PixelRect* source, PixelRect* clip) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        surface->DDUpdateOverlay(source, surface->target, clip, kOverlayShow, &surface->overlay_fx);
    } S3RE_CATCH(AppNotActiveFilter(S3RE_THROWN, &caught)) {
        msvc6::GameOperatorDelete(caught);
    } S3RE_CATCH_END
}

}  // namespace

s3re::game::gfx::CMouseSurface* __fastcall CMouseSurface_Construct(gfx::CMouseSurface* self, void* edx);
void __fastcall CMouseSurface_Destroy(gfx::CMouseSurface* self, void* edx);
void __fastcall CMouseSurface_Create(gfx::CMouseSurface* self, void* edx, framework::CPrimarySurface* target, std::uint32_t width,
                                              std::uint32_t height, std::int32_t hotX, std::int32_t hotY);
void __fastcall CMouseSurface_Show(gfx::CMouseSurface* self, void* edx);
std::uint32_t __fastcall CMouseSurface_Hide(gfx::CMouseSurface* self, void* edx);
void __fastcall CMouseSurface_SetPosition(gfx::CMouseSurface* self, void* edx, std::int32_t x, std::int32_t y);
std::uint8_t __fastcall CMouseSurface_IsOverlaySupported(gfx::CMouseSurface* self, void* edx);
using MouseCreateFn = decltype(&CMouseSurface_Create);
using MouseSetPositionFn = decltype(&CMouseSurface_SetPosition);

S3RE_HOOK(0x00468fe0, CMouseSurface_Construct, decltype(&CMouseSurface_Construct), Original_CMouseSurface_Construct,
          CMouseSurface_Construct);

// Purpose: constructor of the software cursor's overlay surface (shown,
// at the screen centre of 800 x 600, no target yet).
s3re::game::gfx::CMouseSurface* __fastcall CMouseSurface_Construct(gfx::CMouseSurface* self, void* /*edx*/) {
    return ::new (self) CMouseSurface();
}

gfx::CMouseSurface::CMouseSurface() {
    lock.Construct();
    target = nullptr;
    hotspot_x = 0;
    hotspot_y = 0;
    x = kStartX;
    y = kStartY;
    shown = 1;
    S3RE_ORIGINAL_VTABLE(this, kCMouseSurface);
}

S3RE_HOOK(0x00469070, CMouseSurface_Destroy,decltype(&CMouseSurface_Destroy), Original_CMouseSurface_Destroy, CMouseSurface_Destroy);

// Purpose: destructor of the cursor surface.
void __fastcall CMouseSurface_Destroy(gfx::CMouseSurface* self, void* /*edx*/) {
    self->CMouseSurface::~CMouseSurface();
}

// (The original stores no vtable: the compiler saw that nothing reads it.)
gfx::CMouseSurface::~CMouseSurface() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCMouseSurface);
    lock.Destroy();
}

S3RE_HOOK(0x004690c0, CMouseSurface_Create, decltype(&CMouseSurface_Create), Original_CMouseSurface_Create, CMouseSurface_Create);

// Purpose: creates the cursor overlay of the given size on the target
// surface, with the image's hotspot.
void __fastcall CMouseSurface_Create(gfx::CMouseSurface* self, void* /*edx*/, framework::CPrimarySurface* target, std::uint32_t width,
                                              std::uint32_t height, std::int32_t hotX, std::int32_t hotY) {
    self->lock.Enter();
    S3RE_CALL(kOverlayCreate, DirectX_COverlaySurface_Create)(self, nullptr, width, height);
    self->hotspot_y = hotY;
    self->hotspot_x = hotX;
    self->target = target;
    const CSurface* const base = target;
    for (int i = 0; i < 4; ++i) {
        self->target_rect[i] = base->rect[i];
    }
    self->lock.Leave();
}

S3RE_HOOK(0x00469160, CMouseSurface_Show, decltype(&CMouseSurface_Show), Original_CMouseSurface_Show, CMouseSurface_Show);

// Purpose: shows the cursor (counted: as many Shows as Hides).
void __fastcall CMouseSurface_Show(gfx::CMouseSurface* self, void* /*edx*/) {
    self->lock.Enter();
    ++self->shown;
    self->SetPosition(self->x, self->y);
    self->lock.Leave();
}

using MouseThisFn = decltype(&CMouseSurface_Hide);
S3RE_HOOK(0x00469190, CMouseSurface_Hide, MouseThisFn, Original_CMouseSurface_Hide, CMouseSurface_Hide);

// Purpose: hides the cursor (the overlay disappears when the count drops to
// 0).
std::uint32_t __fastcall CMouseSurface_Hide(gfx::CMouseSurface* self, void* /*edx*/) {
    self->lock.Enter();
    if (--self->shown <= 0) {
        S3RE_CALL(kOverlayHide, DirectX_COverlaySurface_Hide)(self, nullptr, self->target);
    }
    return self->lock.Leave();
}

S3RE_HOOK(0x004691e0, CMouseSurface_SetPosition, decltype(&CMouseSurface_SetPosition), Original_CMouseSurface_SetPosition,
          CMouseSurface_SetPosition);

// Purpose: moves the cursor overlay to the mouse position (clipped to the
// target surface).
void __fastcall CMouseSurface_SetPosition(gfx::CMouseSurface* self, void* /*edx*/, std::int32_t x, std::int32_t y) {
    self->lock.Enter();
    self->x = x;
    self->y = y;
    PixelRect cursor;
    cursor.left = x - self->hotspot_x;
    cursor.top = y - self->hotspot_y;
    cursor.right = self->rect[2] + cursor.left;
    cursor.bottom = self->rect[3] + cursor.top;
    PixelRect clip;
    IntersectRectangles(&clip, &cursor, self->target_rect);
    PixelRect source;
    source.left = self->rect[0] - clip.left + cursor.left;
    source.top = self->rect[1] - clip.top + cursor.top;
    source.right = clip.right - cursor.right + self->rect[2];
    source.bottom = clip.bottom - cursor.bottom + self->rect[3];
    if (self->shown > 0) {
        UpdateOverlay(self, &source, &clip);
    }
    self->lock.Leave();
}

S3RE_HOOK(0x00469470, CMouseSurface_IsOverlaySupported, decltype(&CMouseSurface_IsOverlaySupported), Original_CMouseSurface_IsOverlaySupported,
          CMouseSurface_IsOverlaySupported);

// Purpose: whether the display driver can show the cursor as a hardware
// overlay (otherwise the game draws it itself).
std::uint8_t __fastcall CMouseSurface_IsOverlaySupported(gfx::CMouseSurface* self, void* /*edx*/) {
    framework::CLock lock{};  // the scoped Win32::CLock
    lock.Lock(&self->lock);
    std::uint32_t driver[kCapsBytes / 4];  // uninitialized in the original too
    std::uint32_t hel[kCapsBytes / 4];
    S3RE_TRY {
        self->owner->DDGetCaps(driver, hel);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 0
            lock.Unlock();
        }
    } S3RE_END;
    const std::uint32_t caps = driver[kCapsCaps];
    bool supported = (caps & kCapsOverlay) != 0 && driver[kCapsMaxVisibleOverlays] >= 1;
    if (supported && (caps & kCaps4000) != 0 && driver[kCaps88] != 0 && driver[kCaps8C] == 0) {
        supported = false;
    }
    if (supported && (caps & kCapsAlignment) != 0) {
        supported = false;
    }
    if (supported && (driver[kCapsColourKey] & kColourKey2000) == 0) {
        supported = false;
    }
    lock.Unlock();
    return supported ? 1 : 0;
}

}  // namespace s3re::game
