#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Builds a button drawn with GFX frames (normal, pressed, hover).
ui::CImageButton::CImageButton(const PixelRect* place, std::uint32_t isToggle, std::uint32_t gfxFile,
                               std::uint32_t normalFrame, std::uint32_t pressedFrame, std::uint32_t hoverFrame)
    : CButton(*place, isToggle) {
    file = gfxFile;
    normal = normalFrame;
    pressed = pressedFrame;
    hover = hoverFrame;
}

S3RE_METHOD(0x0041abe0, ui::CImageButton::CImageButton);

}  // namespace s3re::game
