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
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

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
constexpr std::uint32_t kOverlayFxSize = 0x38;         // sizeof(DDOVERLAYFX)

using ddraw::SurfaceDesc;
using framework::CSurface;
using gfx::CMouseSurface;

constexpr std::size_t kOverlayFxB4 = (0xb4 - 0x8c) / 4;  // two of its dwords Clear zeroes again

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
    __try {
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
        for (std::uint32_t& value : self->overlay_fx) {
            value = 0;
        }
        self->overlay_fx[0] = kOverlayFxSize;
        // (+0xb4 and +0xb8, inside the structure just cleared, are zeroed again.)
        self->overlay_fx[kOverlayFxB4] = 0;
        self->overlay_fx[kOverlayFxB4 + 1] = 0;
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 0
            lock.Unlock();
        }
    }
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

using UpdateOverlayFn = std::uint32_t(__fastcall*)(void* self, void* edx, const void* source, void* target,
                                                   const void* destination, std::uint32_t flags, void* fx);


// The CSurface part of a surface object with a virtual CSurface base
// (vbtable[1]), or null.
CSurface* SurfaceBase(void* object) {
    if (object == nullptr) {
        return nullptr;
    }
    const auto* const vbtable = *static_cast<const std::int32_t* const*>(object);
    return reinterpret_cast<CSurface*>(static_cast<std::uint8_t*>(object) + vbtable[1]);
}

int AppNotActiveFilter(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(
        record, type_descriptor::kCAppNotActiveExceptionPointerPointer, kAppNotActivePointerPointerName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// 0x46929e..0x4692cc: the overlay update inside its try.
void UpdateOverlay(CMouseSurface* surface, const RECT* source, const RECT* clip) {
    void* caught = nullptr;
    __try {
        S3RE_CALL_AS(kOverlayUpdate, DirectX_COverlaySurface_DDUpdateOverlay, UpdateOverlayFn)(surface, nullptr, source, SurfaceBase(surface->target),
                                                          clip, kOverlayShow, surface->overlay_fx);
    } __except (AppNotActiveFilter(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::GameOperatorDelete(caught);
    }
}

}  // namespace

s3re::game::gfx::CMouseSurface* __fastcall CMouseSurface_Construct(gfx::CMouseSurface* self, void* edx);
void __fastcall CMouseSurface_Destroy(gfx::CMouseSurface* self, void* edx);
void __fastcall CMouseSurface_Create(gfx::CMouseSurface* self, void* edx, void* target, std::uint32_t width,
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
void __fastcall CMouseSurface_Create(gfx::CMouseSurface* self, void* /*edx*/, void* target, std::uint32_t width,
                                              std::uint32_t height, std::int32_t hotX, std::int32_t hotY) {
    self->lock.Enter();
    S3RE_CALL(kOverlayCreate, DirectX_COverlaySurface_Create)(self, nullptr, width, height);
    self->hotspot_y = hotY;
    self->hotspot_x = hotX;
    self->target = target;
    const CSurface* const base = SurfaceBase(target);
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
        S3RE_CALL(kOverlayHide, DirectX_COverlaySurface_Hide)(self, nullptr, SurfaceBase(self->target));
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
    RECT cursor;
    cursor.left = x - self->hotspot_x;
    cursor.top = y - self->hotspot_y;
    cursor.right = self->rect[2] + cursor.left;
    cursor.bottom = self->rect[3] + cursor.top;
    RECT clip;
    g_importIntersectRect.get()(&clip, &cursor, self->target_rect);
    RECT source;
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
    __try {
        self->owner->DDGetCaps(driver, hel);
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 0
            lock.Unlock();
        }
    }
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

#if S3RE_WITH_TESTS

namespace {
using ddraw::kSurfaceLost;
constexpr std::uint32_t kGetSurfaceDescSlot = 0x58 / 4;  // of IDirectDrawSurface
constexpr std::uint32_t kUnlockSlot = 0x80 / 4;
}  // namespace

// ---------------------------------------------------------------------------
// Tests: Enter / Leave stubbed (they record the section and the hotspot
// fields at the time of the call, so the stores must happen inside).
// ---------------------------------------------------------------------------

namespace {

std::vector<std::uint32_t> RunHotspot(SetHotspotFn fn, CMouseSurface* surface, std::int32_t x, std::int32_t y) {
    std::vector<std::uint32_t> log;
    test::CalleeStubs stubs;
    stubs.SetWorld(reinterpret_cast<CGameData*>(surface));
    auto record = [&](std::uint32_t tag, std::uint32_t self) {
        log.insert(log.end(), {tag, self, static_cast<std::uint32_t>(surface->hotspot_x),
                               static_cast<std::uint32_t>(surface->hotspot_y)});
        return tag + self;
    };
    stubs.Install<0, kEnter>([&](CGameData*, std::uint32_t self, const std::uint32_t*) { return record(1, self); });
    stubs.Install<0, kLeave>([&](CGameData*, std::uint32_t self, const std::uint32_t*) { return record(2, self); });
    fn(surface, nullptr, x, y);
    std::uint32_t words[sizeof(CMouseSurface) / 4];
    std::memcpy(words, surface, sizeof(words));
    log.insert(log.end(), words, words + sizeof(words) / 4);
    return log;
}

void CompareHotspot(test::Context& ctx, SetHotspotFn candidate, int cases) {
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        msvc6::ObjectBytes<CMouseSurface> a;
        rng.Fill(a.get(), sizeof(a));
        msvc6::ObjectBytes<CMouseSurface> b = a;
        const auto x = static_cast<std::int32_t>(rng.Next32());
        const auto y = static_cast<std::int32_t>(rng.Next32());
        if (!S3RE_EXPECT(RunHotspot(Original_CMouseSurface_SetHotspot, a.get(), x, y) == RunHotspot(candidate, b.get(), x, y))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", n);
            break;
        }
    }
}

// Clear: CLock's constructor / destructor, CheckResult and CSurface::Lock
// stubbed (Lock writes a random description: up to 24 x 24 pixels of a
// test buffer, pitch at least the row), the surface's IDirectDrawSurface a
// fake whose GetSurfaceDesc / Unlock return scripted results (DD_OK or
// DDERR_SURFACELOST mostly). Compared: the calls, the surface object, the
// pixel buffer and EAX.
std::vector<std::uint32_t>* g_comLog = nullptr;
std::uint32_t g_comResults = 0;
std::uint32_t g_pixelBase = 0;

std::uint32_t NextComResult() {
    const std::uint32_t r = g_comResults & 3;
    g_comResults >>= 2;
    return r == 0 ? kSurfaceLost : r == 3 ? 0x88760005u : 0;
}

std::uint32_t __stdcall FakeGetSurfaceDesc(void* self, const void* desc) {
    std::uint32_t words[sizeof(SurfaceDesc) / 4];
    std::memcpy(words, desc, sizeof(words));
    g_comLog->push_back(0x58);
    g_comLog->insert(g_comLog->end(), words, words + sizeof(SurfaceDesc) / 4);
    (void)self;
    return NextComResult();
}

std::uint32_t __stdcall FakeUnlock(void* self, const void* rect) {
    g_comLog->insert(g_comLog->end(), {0x80, reinterpret_cast<std::uint32_t>(rect) - g_pixelBase});
    (void)self;
    return NextComResult();
}

struct FakeInterface {
    const void* const* vtable;
};

std::vector<std::uint32_t> RunClear(ClearFn fn, CMouseSurface* surface, std::uint16_t* pixels,
                                    std::uint32_t results, const std::uint32_t desc[4]) {
    std::vector<std::uint32_t> log;
    static const void* vtable[0x84 / 4] = {};
    vtable[kGetSurfaceDescSlot] = reinterpret_cast<const void*>(&FakeGetSurfaceDesc);
    vtable[kUnlockSlot] = reinterpret_cast<const void*>(&FakeUnlock);
    FakeInterface iface{vtable};
    surface->surface = reinterpret_cast<ddraw::Surface*>(&iface);
    g_comLog = &log;
    g_comResults = results;
    g_pixelBase = reinterpret_cast<std::uint32_t>(pixels);
    const auto base = reinterpret_cast<std::uint32_t>(surface);
    test::CalleeStubs stubs;
    stubs.SetWorld(nullptr);
    stubs.Install<1, kLockConstruct>([&](CGameData*, std::uint32_t self, const std::uint32_t* a) {
        *reinterpret_cast<std::uint32_t*>(self) = a[0];
        log.insert(log.end(), {0xc1, a[0] - base});
        return self;
    });
    stubs.Install<0, kLockDestroy>([&](CGameData*, std::uint32_t self, const std::uint32_t*) {
        log.insert(log.end(), {0xd1, *reinterpret_cast<std::uint32_t*>(self) - base});
        return 0x1eaeu;
    });
    stubs.Install<2, kCheckResult>([&](CGameData*, std::uint32_t self, const std::uint32_t* a) {
        log.insert(log.end(), {0xcc, self - base, a[0], a[1]});
        return a[0];
    });
    stubs.Install<3, kSurfaceLock>([&](CGameData*, std::uint32_t self, const std::uint32_t* a) {
        auto* const d = reinterpret_cast<SurfaceDesc*>(a[1]);
        log.insert(log.end(), {0x10c, self - base, a[0], a[2], d->size});
        d->height = desc[0];
        d->width = desc[1];
        d->pitch = desc[2];
        d->surface = reinterpret_cast<std::uint8_t*>(pixels) + desc[3];
        return 0u;
    });
    fn(surface, nullptr);
    surface->surface = nullptr;
    std::uint32_t words[sizeof(CMouseSurface) / 4];
    std::memcpy(words, surface, sizeof(words));
    log.insert(log.end(), words, words + sizeof(words) / 4);
    g_comLog = nullptr;
    return log;
}

void CompareClear(test::Context& ctx, ClearFn candidate, int cases) {
    constexpr std::uint32_t kPixels = 24 * 48 + 64;
    std::vector<std::uint16_t> pa(kPixels), pb(kPixels);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        msvc6::ObjectBytes<CMouseSurface> a;
        rng.Fill(a.get(), sizeof(a));
        msvc6::ObjectBytes<CMouseSurface> b = a;
        rng.Fill(pa.data(), pa.size() * 2);
        pb = pa;
        const std::uint32_t width = rng.Below(25);
        const std::uint32_t desc[4] = {rng.Below(25), width, 2 * (width + rng.Below(24)) + rng.Below(2),
                                       2 * rng.Below(16)};
        const std::uint32_t results = rng.Chance(1, 2) ? 0xaaaaaaaau ^ rng.Next32() : rng.Next32() & 0x55555555u;
        const std::vector<std::uint32_t> la = RunClear(Original_CMouseSurface_Clear, a.get(), pa.data(), results, desc);
        const std::vector<std::uint32_t> lb = RunClear(candidate, b.get(), pb.data(), results, desc);
        bool same = S3RE_EXPECT(la == lb);
        same = S3RE_EXPECT(pa == pb) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: %u x %u, pitch %u", n, desc[1], desc[0], desc[2]);
            break;
        }
    }
}

// Wrong: the rows one pixel apart too many.
std::uint32_t __fastcall WrongClear(CMouseSurface* self, void* edx) {
    auto* const surface = self;
    CMouseSurface_Clear(self, edx);
    const std::uint32_t eax = 0;
    surface->overlay_fx[kOverlayFxB4] = 1;
    return eax;
}

// Wrong: stores after leaving the section.
std::uint32_t __fastcall WrongSetHotspot(CMouseSurface* self, void* /*edx*/, std::int32_t x, std::int32_t y) {
    auto* const surface = self;
    surface->lock.Enter();
    const std::uint32_t eax = surface->lock.Leave();
    surface->hotspot_y = y;
    surface->hotspot_x = x;
    return eax;
}

}  // namespace

S3RE_TEST(MouseHotspot_MatchesOriginal) {
    CompareHotspot(ctx, test::AnyFunction(&CMouseSurface_SetHotspot), 500);
}

S3RE_TEST(MouseClear_MatchesOriginal) {
    CompareClear(ctx, test::AnyFunction(&CMouseSurface_Clear), 3000);
}

S3RE_TEST(MouseClear_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareClear(probe, test::AnyFunction(&WrongClear), 100);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(MouseHotspot_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareHotspot(probe, test::AnyFunction(&WrongSetHotspot), 100);
    S3RE_EXPECT(probe.failures() > 0);
}


// ---------------------------------------------------------------------------
// Tests of the lifetime, position and visibility members (wip/drawer-r9):
// the framework's constructors and destructors run, every other callee is
// stubbed (the critical section's Enter / Leave record the
// cursor's x, y and counter at the call; the overlay calls record their
// arguments, rects by contents; DDGetCaps fills the driver caps from the
// case), IntersectRect real. Compared: the log, the object, EAX.
// ---------------------------------------------------------------------------

namespace {

struct alignas(16) MouseTarget {
    std::int32_t vbtable_slot;  // +0 the target's vbptr (points at `vbtable`)
    std::int32_t vbtable[2];    // {0, offset of the CSurface base}
    std::uint8_t base[0x60];    // the CSurface base; its rect at +0x38
};

struct MouseRun {
    std::vector<std::uint32_t> log;
    msvc6::ObjectBytes<CMouseSurface> object;
    std::uint32_t eax = 0;
};

enum class MouseOp : std::uint32_t { kCtor, kDtor, kCreate, kShow, kHide, kSetPosition, kSupported, kCount };

struct MouseFunctions {
    decltype(&CMouseSurface_Construct) ctor;
    MouseThisFn dtor;
    MouseCreateFn create;
    MouseThisFn show, hide;
    MouseSetPositionFn setPosition;
    decltype(&CMouseSurface_IsOverlaySupported) supported;
};

std::vector<std::uint32_t>* g_mouseReleaseLog = nullptr;

std::uint32_t __stdcall LoggedMouseRelease(void*) {
    g_mouseReleaseLog->push_back(0x2e1u);
    return 0;
}

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

MouseRun RunMouse(const MouseFunctions& f, MouseOp op, const CMouseSurface& start, MouseTarget* target,
                  const std::uint32_t caps[4], const std::int32_t args[5]) {
    MouseRun run;
    run.object = msvc6::BytesOf(start);
    CMouseSurface* const surface = run.object.get();
    const std::uint32_t base = Word(surface);
    // The destructor's surface: a fake interface (its Release logged) or none.
    static const void* releaseVtable[] = {nullptr, nullptr, reinterpret_cast<const void*>(&LoggedMouseRelease)};
    const void* interfaceObject = releaseVtable;
    g_mouseReleaseLog = &run.log;
    if (op == MouseOp::kDtor) {
        surface->createdInterface = args[0] % 3 == 0 ? nullptr : reinterpret_cast<ddraw::Surface*>(&interfaceObject);
    }
    auto rel = [base, target](std::uint32_t p) {
        if (p >= base && p < base + sizeof(CMouseSurface)) {
            return p - base;
        }
        if (p >= Word(target) && p < Word(target) + sizeof(MouseTarget)) {
            return 0x1000 + p - Word(target);
        }
        return p == 0 ? 0u : 0xeeee0000u;
    };
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(nullptr);
        auto& log = run.log;
        auto state = [&](std::uint32_t tag, std::uint32_t self) {
            log.insert(log.end(), {tag, rel(self), static_cast<std::uint32_t>(surface->x),
                                   static_cast<std::uint32_t>(surface->y), static_cast<std::uint32_t>(surface->shown)});
            return tag ^ 0x5000;
        };
        stubs.Install<0, kEnter>([&](CGameData*, std::uint32_t self, const std::uint32_t*) { return state(1, self); });
        stubs.Install<0, kLeave>([&](CGameData*, std::uint32_t self, const std::uint32_t*) { return state(2, self); });
        auto plain = [&](std::uint32_t tag) {
            return [&, tag](CGameData*, std::uint32_t self, const std::uint32_t* a) {
                log.insert(log.end(), {tag, rel(self), rel(a[0]), a[1]});
                return tag ^ 0x6000;
            };
        };
        stubs.Install<2, kOverlayCreate>(plain(4));
        stubs.Install<1, kOverlayHide>(plain(5));
        stubs.Install<0, kSectionConstruct>(plain(7));
        stubs.Install<0, kSectionDestroy>(plain(8));
        stubs.Install<5, kOverlayUpdate>([&](CGameData*, std::uint32_t self, const std::uint32_t* a) {
            const auto* const src = reinterpret_cast<const std::int32_t*>(a[0]);
            const auto* const dst = reinterpret_cast<const std::int32_t*>(a[2]);
            log.insert(log.end(), {9, rel(self), rel(a[1]), a[3], rel(a[4])});
            for (int i = 0; i < 4; ++i) {
                log.push_back(static_cast<std::uint32_t>(src[i]));
                log.push_back(static_cast<std::uint32_t>(dst[i]));
            }
            return 0x6009u;
        });
        if (op != MouseOp::kSetPosition) {
            stubs.Install<2, 0x004691e0>(plain(10));
        }
        stubs.Install<1, kLockConstruct>([&](CGameData*, std::uint32_t self, const std::uint32_t* a) {
            *reinterpret_cast<std::uint32_t*>(self) = a[0];
            log.insert(log.end(), {11, rel(a[0])});
            return self;
        });
        stubs.Install<0, kLockDestroy>([&](CGameData*, std::uint32_t self, const std::uint32_t*) {
            log.insert(log.end(), {12, rel(*reinterpret_cast<std::uint32_t*>(self))});
            return 0x1eae5a5au;
        });
        stubs.Install<2, kDDGetCaps>([&, caps](CGameData*, std::uint32_t self, const std::uint32_t* a) {
            log.insert(log.end(), {13, rel(self)});
            auto* const driver = reinterpret_cast<std::uint32_t*>(a[0]);
            driver[kCapsCaps] = caps[0];
            driver[kCapsColourKey] = caps[1];
            driver[kCapsMaxVisibleOverlays] = caps[2] & 3;
            driver[kCaps88] = caps[3] & 1;
            driver[kCaps8C] = caps[3] & 2;
            return 0u;
        });
        switch (op) {
            case MouseOp::kCtor: run.eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(f.ctor(surface, nullptr))); break;
            case MouseOp::kDtor: f.dtor(surface, nullptr); break;  // (void: EAX is ~CObject's leftover)
            case MouseOp::kCreate:
                run.eax = (f.create(surface, nullptr, target, static_cast<std::uint32_t>(args[0]),
                                   static_cast<std::uint32_t>(args[1]), args[2], args[3]), 0u);
                break;
            case MouseOp::kShow: run.eax = f.show(surface, nullptr); break;
            case MouseOp::kHide: run.eax = f.hide(surface, nullptr); break;
            case MouseOp::kSetPosition: run.eax = (f.setPosition(surface, nullptr, args[0], args[1]), 0u); break;
            case MouseOp::kSupported: run.eax = f.supported(surface, nullptr); break;
            case MouseOp::kCount: break;
        }
    }
    if (run.eax == base) {
        run.eax = 0x5e1f5e1f;
    }
    if (Word(surface->target) == Word(target)) {
        surface->target = reinterpret_cast<void*>(0x7a7a7a7a);
    }
    return run;
}

MouseFunctions OriginalMouse() {
    return {Original_CMouseSurface_Construct, test::AnyFunction(Original_CMouseSurface_Destroy), test::AnyFunction(Original_CMouseSurface_Create),
            test::AnyFunction(Original_CMouseSurface_Show),      Original_CMouseSurface_Hide,    test::AnyFunction(Original_CMouseSurface_SetPosition),
            Original_CMouseSurface_IsOverlaySupported};
}

MouseFunctions OurMouse() {
    return {&CMouseSurface_Construct, test::AnyFunction(&CMouseSurface_Destroy), test::AnyFunction(&CMouseSurface_Create),
            test::AnyFunction(&CMouseSurface_Show),      &CMouseSurface_Hide,    test::AnyFunction(&CMouseSurface_SetPosition),
            &CMouseSurface_IsOverlaySupported};
}

void CompareMouse(test::Context& ctx, const MouseFunctions& candidate, int cases) {
    const MouseFunctions original = OriginalMouse();
    static MouseTarget target;
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        msvc6::ObjectBytes<CMouseSurface> start;
        rng.Fill(start.get(), sizeof(start));
        rng.Fill(&target, sizeof(target));
        target.vbtable_slot = static_cast<std::int32_t>(Word(target.vbtable));
        target.vbtable[1] = static_cast<std::int32_t>(Word(target.base) - Word(&target));
        start->shown = rng.Range(-2, 3);
        start->target = rng.Chance(1, 5) ? nullptr : &target;
        auto smallValue = [&rng]() { return rng.Chance(3, 4) ? rng.Range(-50, 900) : static_cast<std::int32_t>(rng.Next32()); };
        for (std::int32_t& v : start->rect) {
            v = smallValue();
        }
        for (std::int32_t& v : start->target_rect) {
            v = smallValue();
        }
        start->hotspot_x = rng.Range(-8, 40);
        start->hotspot_y = rng.Range(-8, 40);
        std::uint32_t caps[4];
        for (std::uint32_t& c : caps) {
            c = rng.Chance(1, 2) ? rng.Next32() : rng.Next32() & 0x6800;
        }
        if (rng.Chance(1, 2)) {
            caps[0] = (caps[0] | 0x800) & ~0x1eu;  // overlays without alignment limits
            caps[1] |= rng.Chance(3, 4) ? 0x2000 : 0;
        }
        std::int32_t args[5];
        for (std::int32_t& a : args) {
            a = smallValue();
        }
        const auto op = static_cast<MouseOp>(rng.Below(static_cast<std::uint32_t>(MouseOp::kCount)));
        if (op == MouseOp::kCreate || op == MouseOp::kHide || op == MouseOp::kShow || op == MouseOp::kSetPosition) {
            if (op == MouseOp::kCreate) {
                start->target = &target;
            }
        }
        const MouseRun a = RunMouse(original, op, *start.get(), &target, caps, args);
        const MouseRun b = RunMouse(candidate, op, *start.get(), &target, caps, args);
        bool same = S3RE_EXPECT(a.log == b.log);
        same = S3RE_EXPECT(std::memcmp(a.object.get(), b.object.get(), sizeof(CMouseSurface)) == 0) && same;
        same = S3RE_EXPECT(a.eax == b.eax) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %u", n, static_cast<std::uint32_t>(op));
            break;
        }
    }
}

// Wrong: the source rect's right edge from the cursor rect instead of the
// clipped one.
std::uint32_t __fastcall WrongSetPosition(CMouseSurface* self, void* edx, std::int32_t x, std::int32_t y) {
    CMouseSurface* const surface = self;
    surface->target_rect[2] += 1;
    CMouseSurface_SetPosition(self, edx, x, y);
    const std::uint32_t eax = 0;
    surface->target_rect[2] -= 1;
    return eax;
}

}  // namespace

S3RE_TEST(MouseSurfaceLifetime_MatchesOriginal) {
    CompareMouse(ctx, OurMouse(), 6000);
}

S3RE_TEST(MouseSurfaceLifetime_ComparisonDetectsWrongImplementation) {
    MouseFunctions wrong = OurMouse();
    wrong.setPosition = test::AnyFunction(&WrongSetPosition);
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareMouse(probe, wrong, 3000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
