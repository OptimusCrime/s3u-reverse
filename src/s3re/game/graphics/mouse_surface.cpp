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
#include "registration.h"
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

// Our replacements called here.

namespace {

using ddraw::SurfaceDesc;
using framework::CSurface;
using gfx::CMouseSurface;

}  // namespace

S3RE_METHOD(0x00469130, gfx::CMouseSurface::SetHotspot);

// Purpose: sets the cursor image's hotspot (the point of the image that is
// at the mouse position).
void gfx::CMouseSurface::SetHotspot(std::int32_t x, std::int32_t y) {
    lock.Enter();
    hotspot_y = y;
    hotspot_x = x;
    lock.Leave();
}

S3RE_METHOD(0x00469310, gfx::CMouseSurface::Clear);

// Purpose: blanks the cursor surface (all pixels 0) before a new cursor
// image is drawn into it.
void gfx::CMouseSurface::Clear() {
    framework::CLock lock{};  // the scoped Win32::CLock
    lock.Lock(&this->lock);
    S3RE_TRY {
        SurfaceDesc desc{};
        desc.size = sizeof(SurfaceDesc);
        ddraw::GetSurfaceDescChecked(this, &desc);
        Lock(nullptr, &desc, 0);
        auto* row = static_cast<std::uint16_t*>(desc.surface);
        for (std::uint32_t y = 0; y < desc.height; ++y) {
            for (std::uint32_t x = 0; x < desc.width; ++x) {  // (the width is re-read per pixel)
                row[x] = 0;
            }
            row += static_cast<std::uint32_t>(desc.pitch) >> 1;
        }
        ddraw::UnlockChecked(this, desc.surface);
        // (The original zeroes src_key, +0xb4, a second time after setting the size.)
        std::memset(&overlay_fx, 0, sizeof(overlay_fx));
        overlay_fx.size = sizeof(overlay_fx);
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
//   &fx +0x8c) (0x5bfc70). The update sits in `try {} catch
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

S3RE_METHOD(0x00468fe0, gfx::CMouseSurface::Construct);

// Purpose: constructor of the software cursor's overlay surface (shown,
// at the screen centre of 800 x 600, no target yet).
s3re::game::gfx::CMouseSurface* gfx::CMouseSurface::Construct() {
    return ::new (this) CMouseSurface();
}

gfx::CMouseSurface::CMouseSurface() {
    lock.Construct();
    target = nullptr;
    hotspot_x = 0;
    hotspot_y = 0;
    x = kStartX;
    y = kStartY;
    shown = 1;
}

S3RE_METHOD(0x00469070, gfx::CMouseSurface::Destroy);

// Purpose: destructor of the cursor surface.
void gfx::CMouseSurface::Destroy() {
    this->CMouseSurface::~CMouseSurface();
}

// (The original stores no vtable: the compiler saw that nothing reads it.)
gfx::CMouseSurface::~CMouseSurface() noexcept(false) {
    lock.Destroy();
}

S3RE_METHOD(0x004690c0, gfx::CMouseSurface::Create);

// Purpose: creates the cursor overlay of the given size on the target
// surface, with the image's hotspot.
void gfx::CMouseSurface::Create(framework::CPrimarySurface* target, std::uint32_t width,
                                              std::uint32_t height, std::int32_t hotX, std::int32_t hotY) {
    lock.Enter();
    COverlaySurface::Create(width, height);
    hotspot_y = hotY;
    hotspot_x = hotX;
    this->target = target;
    const CSurface* const base = target;
    for (int i = 0; i < 4; ++i) {
        target_rect[i] = base->rect[i];
    }
    lock.Leave();
}

S3RE_METHOD(0x00469160, gfx::CMouseSurface::Show);

// Purpose: shows the cursor (counted: as many Shows as Hides).
void gfx::CMouseSurface::Show() {
    lock.Enter();
    ++shown;
    SetPosition(x, y);
    lock.Leave();
}

S3RE_METHOD(0x00469190, gfx::CMouseSurface::Hide);

// Purpose: hides the cursor (the overlay disappears when the count drops to
// 0).
std::uint32_t gfx::CMouseSurface::Hide() {
    lock.Enter();
    if (--shown <= 0) {
        COverlaySurface::Hide(target);
    }
    return lock.Leave();
}

S3RE_METHOD(0x004691e0, gfx::CMouseSurface::SetPosition);

// Purpose: moves the cursor overlay to the mouse position (clipped to the
// target surface).
void gfx::CMouseSurface::SetPosition(std::int32_t x, std::int32_t y) {
    lock.Enter();
    this->x = x;
    this->y = y;
    PixelRect cursor;
    cursor.left = x - hotspot_x;
    cursor.top = y - hotspot_y;
    cursor.right = rect[2] + cursor.left;
    cursor.bottom = rect[3] + cursor.top;
    PixelRect clip;
    IntersectRectangles(&clip, &cursor, target_rect);
    PixelRect source;
    source.left = rect[0] - clip.left + cursor.left;
    source.top = rect[1] - clip.top + cursor.top;
    source.right = clip.right - cursor.right + rect[2];
    source.bottom = clip.bottom - cursor.bottom + rect[3];
    if (shown > 0) {
        UpdateOverlay(this, &source, &clip);
    }
    lock.Leave();
}

S3RE_METHOD(0x00469470, gfx::CMouseSurface::IsOverlaySupported);

// Purpose: whether the display driver can show the cursor as a hardware
// overlay (otherwise the game draws it itself).
std::uint8_t gfx::CMouseSurface::IsOverlaySupported() {
    framework::CLock lock{};  // the scoped Win32::CLock
    lock.Lock(&this->lock);
    std::uint32_t driver[kCapsBytes / 4];  // uninitialized in the original too
    std::uint32_t hel[kCapsBytes / 4];
    S3RE_TRY {
        owner->DDGetCaps(driver, hel);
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
