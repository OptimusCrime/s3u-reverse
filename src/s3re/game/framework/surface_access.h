#pragma once

// DirectX::CSurface's calls of its IDirectDrawSurface as the game makes them
// everywhere (inlined in the original): the result goes through
// CSurface::CheckResult, which restores a lost surface or throws; after a
// lost surface the call is made once more.

#include "game/framework/framework_layout.h"
#include "game/graphics/direct_draw.h"
#include "game/texts.h"

#include <cstdint>

namespace s3re::game::ddraw {

// call() checked as `where`; once more when the surface was lost. (CheckResult
// and the unlock are CSimpleSurface's: the game unlocks the flip chain's back
// buffer, a bare CSimpleSurface, with them; InitSurfaces 0x42eae8.)
template <typename Call>
__forceinline std::int32_t CheckedTwice(framework::CSimpleSurface* surface, const char* where, Call call) {
    const auto result = static_cast<std::int32_t>(surface->CheckResult(call(), where));
    if (result != kSurfaceLost) {
        return result;
    }
    return static_cast<std::int32_t>(surface->CheckResult(call(), where));
}

__forceinline std::int32_t UnlockChecked(framework::CSimpleSurface* surface, void* pixels) {
    return CheckedTwice(surface, texts::kDDUnlock.c_str(), [&] { return surface->surface->Unlock(pixels); });
}

__forceinline std::int32_t GetSurfaceDescChecked(framework::CSurface* surface, SurfaceDesc* desc) {
    return CheckedTwice(surface, texts::kDDGetSurfaceDesc.c_str(),
                        [&] { return surface->surface->GetSurfaceDesc(desc); });
}

__forceinline std::int32_t ReleaseDCChecked(framework::CSurface* surface, void* dc) {
    return CheckedTwice(surface, texts::kDDReleaseDC.c_str(), [&] { return surface->surface->ReleaseDC(dc); });
}

// GetDC until it works: still drawing retries at once, other results go
// through CheckResult and retry while it returns non-zero. GetDC may leave
// *dc as it was.
__forceinline void GetDCChecked(framework::CSurface* surface, DeviceContext* dc) {
    for (;;) {
        std::int32_t hr = surface->surface->GetDC(dc);
        if (hr != kOk && hr != kWasStillDrawing) {
            hr = static_cast<std::int32_t>(surface->CheckResult(hr, texts::kDDGetDC.c_str()));
        }
        if (hr == kOk) {
            return;
        }
    }
}

}  // namespace s3re::game::ddraw
