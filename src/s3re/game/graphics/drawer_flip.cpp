#include "game/framework/directx_input_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/directx_draw.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::size_t kVsyncEnabled = 4;      // GameConfig::bytes58[4] (+0x5c): wait for the vertical blank
constexpr std::size_t kUseFlipCallback = 2;   // bytes58[2] (+0x5a): copy with the flip callback (else flip)
constexpr std::uint32_t kWaitBlankBegin = 1;  // DDWAITVB_BLOCKBEGIN

// 0x42cdd2..0x42cdde: the wait; a CDirectDrawException turns the option off.
void WaitForVerticalBlank(CDrawer* self) {
    try {
        self->DDWaitForVerticalBlank(kWaitBlankBegin, nullptr);
    } catch (framework::CDirectDrawException* caught) {
        const std::unique_ptr<framework::CDirectDrawException> owned(caught);
        g_config->bytes58[kVsyncEnabled] = 0;
    }
}

std::uint32_t Flip(CDrawer* self) {
    if (g_config->bytes58[kUseFlipCallback] == 0) {
        return DirectX_CFlipSurface_Flip(self->primary_surface, nullptr);
    }
    const PixelRect rect{0, 0, g_displayWidth, g_displayHeight};
    if (g_config->bytes58[kVsyncEnabled] != 0) {
        WaitForVerticalBlank(self);
    }
    return self->flip_callback(self->draw_surface, self->back_surface, 1, &rect, &rect);
}

void LogFlipCrash() { DebugLog(texts::kDoFlipCrash, static_cast<std::uint32_t>(g_config->bytes58[kUseFlipCallback])); }

}  // namespace

S3RE_METHOD(0x0042cd70, CDrawer::DoFlip);

// Puts the finished frame on the screen: flips the primary surface, or copies the drawn picture with the blit function
// chosen for the pixel format (optionally after waiting for the vertical blank).
std::uint32_t CDrawer::DoFlip() {
    try {
        return Flip(this);
    } catch (...) {
        LogFlipCrash();
        throw;
    }
}

}  // namespace s3re::game
