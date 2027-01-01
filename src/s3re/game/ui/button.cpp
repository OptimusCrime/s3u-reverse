// CButton's construction and destruction. Its members: ui_button_scroll.cpp; layouts in re/ui_classes.md.

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Builds a button: not pressed, no listeners.
CButton::CButton(PixelRect place, std::uint32_t isToggle) : CControl(place) {
    click_functor = nullptr;
    press_functor = nullptr;
    state_functor = nullptr;
    command_id = 0;
    toggle = static_cast<std::uint8_t>(isToggle & 1);
    pressed = 0;
    checked = 0;
}

// Tells the state listener when the button is destroyed while pressed.
// 0x41a900
CButton::~CButton() noexcept(false) {
    if (pressed != 0 && state_functor != nullptr) {
        state_functor->Invoke(Element());
    }
}

S3RE_METHOD(0x0041a830, CButton::CButton);

}  // namespace s3re::game
