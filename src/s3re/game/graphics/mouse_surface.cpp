// The software mouse cursor's surface, a DirectDraw overlay. Position and visibility are changed under its lock, by the
// window's and the drawing threads.

#include "game/framework/critical_section.h"
#include "game/graphics/mouse_surface_layout.h"
#include "game/framework/surface_access.h"
#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "system/drawing.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using ddraw::SurfaceDesc;
using framework::CSurface;
using gfx::CMouseSurface;

}  // namespace

S3RE_METHOD(0x00469130, gfx::CMouseSurface::SetHotspot);

// Sets the cursor image's hotspot (the point of the image that is at the mouse position).
void gfx::CMouseSurface::SetHotspot(std::int32_t x, std::int32_t y) {
    lock.Enter();
    hotspot_y = y;
    hotspot_x = x;
    lock.Leave();
}

S3RE_METHOD(0x00469310, gfx::CMouseSurface::Clear);

// Blanks the cursor surface (all pixels 0) before a new cursor image is drawn into it.
void gfx::CMouseSurface::Clear() {
    const GameLock locked(&this->lock);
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
}

namespace {

constexpr std::int32_t kStartX = 400;
constexpr std::int32_t kStartY = 300;
// raw-ok: DDOVER flag bits, not an offset; DDOVER_SHOW | DDOVER_DDFX | 0x80000 (DDOVER_KEYDESTOVERRIDE)
constexpr std::uint32_t kOverlayShow = 0x86000;

// DDCAPS as IsOverlaySupported reads it (0x16c bytes).
constexpr std::uint32_t kCapsBytes = 0x16c;
constexpr std::size_t kCapsCaps = 0x04 / 4;
constexpr std::size_t kCapsColourKey = 0x0c / 4;
constexpr std::size_t kCapsMaxVisibleOverlays = 0x44 / 4;
constexpr std::size_t kCaps88 = 0x88 / 4;
constexpr std::size_t kCaps8C = 0x8c / 4;
constexpr std::uint32_t kCapsOverlay = 0x800;  // DDCAPS_OVERLAY
constexpr std::uint32_t kCaps4000 = 0x4000;
constexpr std::uint32_t kCapsAlignment = 0x1e;  // DDCAPS_ALIGNBOUNDARYDEST .. ALIGNSIZESRC
constexpr std::uint32_t kColourKey2000 = 0x2000;

// 0x46929e..0x4692cc. (The original has a catch around it for a CAppNotActiveException**, which nothing throws.)
void UpdateOverlay(CMouseSurface* surface, PixelRect* source, PixelRect* clip) {
    surface->DDUpdateOverlay(source, surface->target, clip, kOverlayShow, &surface->overlay_fx);
}

}  // namespace

S3RE_METHOD(0x00468fe0, gfx::CMouseSurface::CMouseSurface);

// Constructor of the software cursor's overlay surface (shown, at the screen centre of 800 x 600, no target yet).
gfx::CMouseSurface::CMouseSurface() {
    target = nullptr;
    hotspot_x = 0;
    hotspot_y = 0;
    x = kStartX;
    y = kStartY;
    shown = 1;
}

S3RE_METHOD(0x00469070, gfx::CMouseSurface::~CMouseSurface);

gfx::CMouseSurface::~CMouseSurface() noexcept(false) = default;

S3RE_METHOD(0x004690c0, gfx::CMouseSurface::Create);

// Creates the cursor overlay of the given size on the target surface, with the image's hotspot.
void gfx::CMouseSurface::Create(framework::CPrimarySurface* target, std::uint32_t width, std::uint32_t height,
                                std::int32_t hotX, std::int32_t hotY) {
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

// Shows the cursor (counted: as many Shows as Hides).
void gfx::CMouseSurface::Show() {
    lock.Enter();
    ++shown;
    SetPosition(x, y);
    lock.Leave();
}

S3RE_METHOD(0x00469190, gfx::CMouseSurface::Hide);

// Hides the cursor (the overlay disappears when the count drops to 0).
std::uint32_t gfx::CMouseSurface::Hide() {
    lock.Enter();
    if (--shown <= 0) {
        COverlaySurface::Hide(target);
    }
    return lock.Leave();
}

S3RE_METHOD(0x004691e0, gfx::CMouseSurface::SetPosition);

// Moves the cursor overlay to the mouse position (clipped to the target surface).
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

// Whether the display driver can show the cursor as a hardware overlay (otherwise the game draws it itself).
std::uint8_t gfx::CMouseSurface::IsOverlaySupported() {
    const GameLock locked(&lock);
    std::uint32_t driver[kCapsBytes / 4];
    std::uint32_t hel[kCapsBytes / 4];
    owner->DDGetCaps(driver, hel);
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
    return supported ? 1 : 0;
}

}  // namespace s3re::game
