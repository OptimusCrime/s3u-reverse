// The DirectX wrapper classes' surfaces: DirectDraw errors, copying and filling, release; the landscape surface's
// tables.

#include "game/graphics/directx_surface.h"
#include "game/graphics/direct_draw.h"
#include "game/framework/directx_input_layout.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/raw.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/threads.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::int32_t kSurfaceLost = static_cast<std::int32_t>(0x887601c2);
constexpr std::int32_t kWasStillDrawing = static_cast<std::int32_t>(0x8876021c);
constexpr std::uint32_t kDDBltWaitAsync = 0x01000200;  // raw-ok: DDBLT flag bits, not an offset
constexpr std::uint32_t kDDBltFastWait = 0x10;

using framework::CLandscapeSurface;

}  // namespace

// Turns a failed DirectDraw call into the game's C++ exception (CDirectDrawException with the error code and the name
// of the call); the framework catches it and reports the error.
std::uint32_t DirectX_ThrowIfDDFailed(std::int32_t hr, const char* where) {
    if (hr < 0) {
        throw framework::CDirectDrawException(hr, where);
    }
    return 0;
}

S3RE_FUNCTION(0x00405d10, DirectX_ThrowIfDDFailed);

S3RE_METHOD(0x005bf2e0, framework::CSimpleSurface::CheckResult);

// Checks the result of a DirectDraw call on a surface: a lost surface is restored through its owner, other failures
// become the game's DirectDraw exception.
std::int32_t framework::CSimpleSurface::CheckResult(std::int32_t hr, const char* where) {
    if (hr == kSurfaceLost) {
        owner->RestoreLostSurfaces();
        return hr;
    }
    DirectX_ThrowIfDDFailed(hr, where);
    return hr;
}

S3RE_METHOD(0x005bf0c0, framework::CSimpleSurface::DDBlt);

// Copies or fills a rectangle on a DirectDraw surface (the game's basic drawing call for the menus and the map),
// waiting while the card is busy and restoring lost surfaces.
std::uint32_t framework::CSimpleSurface::DDBlt(const PixelRect* dst, s3re::game::framework::CSimpleSurface* src,
                                               const PixelRect* srcRect, std::uint32_t flags, void* fx) {
    std::int32_t hr;
    do {
        ddraw::Surface* source = src != nullptr ? src->surface : nullptr;
        hr = surface->Blt(dst, source, srcRect, flags | kDDBltWaitAsync, fx);
        if (hr != 0 && hr != kWasStillDrawing) {
            hr = CheckResult(hr, texts::kDDBltName.c_str());
        }
        if (hr == kWasStillDrawing) {
            PauseThread(0);
        }
    } while (hr != 0);
    return 0;
}

void framework::CSimpleSurface::Fill(const PixelRect* area, std::uint32_t colour) {
    ddraw::BltFx fx{};
    fx.size = sizeof(fx);
    fx.fill_colour = colour;
    DDBlt(area, nullptr, nullptr, ddraw::kBltColorFill, &fx);
}

S3RE_METHOD(0x005bf130, framework::CSimpleSurface::DDBltFast);

// Copies a rectangle of one surface to a position on another without scaling (DirectDraw's fast blit), with the same
// waiting and error handling as DDBlt.
std::uint32_t framework::CSimpleSurface::DDBltFast(std::uint32_t x, std::uint32_t y,
                                                   s3re::game::framework::CSimpleSurface* src, const PixelRect* srcRect,
                                                   std::uint32_t flags) {
    std::int32_t hr;
    do {
        hr = surface->BltFast(x, y, src->surface, srcRect, flags | kDDBltFastWait);
        if (hr != 0 && hr != kWasStillDrawing) {
            hr = CheckResult(hr, texts::kDDBltFastName.c_str());
        }
        if (hr == kWasStillDrawing) {
            PauseThread(0);
        }
    } while (hr != 0);
    return 0;
}

std::uint32_t framework::CSurface::Release() {
    createdInterface->Release();
    createdInterface = nullptr;
    surface = nullptr;
    pixelFormat[0] = 0;  // no pixel format
    caps = 0;
    return 0;
}

S3RE_METHOD(0x005bf240, framework::CSurface::~CSurface);

// Destructor of a DirectDraw surface wrapper: releases the interface if there is one.
framework::CSurface::~CSurface() noexcept(false) {
    if (createdInterface != nullptr) {
        CSurface::Release();
    }
}

framework::CLandscapeSurface::~CLandscapeSurface() noexcept(false) = default;

bool framework::CLandscapeSurface::RestoreIfLost() { return COffscreenSurface::RestoreIfLost(); }

namespace {

constexpr std::size_t kLandscapeTextures = 217;
constexpr std::size_t kTexelBytes = 1000000;
constexpr std::size_t kColours = 257;
constexpr std::size_t kShades = 256 * 128;

}  // namespace

// Creates the landscape surface (the off-screen surface the map's terrain is drawn into) and allocates its pattern and
// palette tables.
framework::CLandscapeSurface::CLandscapeSurface(gfx::CGraphicsData* graphicsData)
    : width(0),
      height(0),
      blit(nullptr),
      unk88(0),
      unk8c(0),
      graphics(graphicsData),
      texture_starts(kLandscapeTextures),
      texels(kTexelBytes),
      colours(kColours),
      shades(kShades) {}

S3RE_METHOD(0x0054bd30, framework::CLandscapeSurface::CLandscapeSurface);

}  // namespace s3re::game
