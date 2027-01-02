#pragma once

// The game's calls of a surface: the result goes through CheckResult, which restores a lost surface or throws; after a
// lost surface the call is made once more.

#include "game/framework/framework_layout.h"
#include "game/graphics/direct_draw.h"
#include "game/texts.h"

#include <cstdint>

namespace s3re::game::ddraw {

// call() checked as `where`; once more when the surface was lost.
template <typename Call>
__forceinline int CheckedTwice(framework::CSimpleSurface* surface, const char* where, Call call) {
    const auto result = static_cast<int>(surface->CheckResult(call(), where));
    if (result != kSurfaceLost) {
        return result;
    }
    return static_cast<int>(surface->CheckResult(call(), where));
}

__forceinline int UnlockChecked(framework::CSimpleSurface* surface, void* pixels) {
    return CheckedTwice(surface, texts::kDDUnlock.c_str(), [&] { return surface->surface->Unlock(pixels); });
}

__forceinline int GetSurfaceDescChecked(framework::CSurface* surface, SurfaceDesc* desc) {
    return CheckedTwice(surface, texts::kDDGetSurfaceDesc.c_str(),
                        [&] { return surface->surface->GetSurfaceDesc(desc); });
}

__forceinline int ReleaseDCChecked(framework::CSurface* surface, void* dc) {
    return CheckedTwice(surface, texts::kDDReleaseDC.c_str(), [&] { return surface->surface->ReleaseDC(dc); });
}

// GetDC until it works: still drawing retries at once, other results go
// through CheckResult and retry while it returns non-zero. GetDC may leave
// *dc as it was.
__forceinline void GetDCChecked(framework::CSurface* surface, DeviceContext* dc) {
    for (;;) {
        int hr = surface->surface->GetDC(dc);
        if (hr != kOk && hr != kWasStillDrawing) {
            hr = surface->CheckResult(hr, texts::kDDGetDC.c_str());
        }
        if (hr == kOk) {
            return;
        }
    }
}

}  // namespace s3re::game::ddraw
