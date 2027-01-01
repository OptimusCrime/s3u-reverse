#pragma once

// Helpers of the dialog constructors and handlers.

#include "game/call.h"
#include "game/ui/screen_element_layout.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace s3re::game::ui::dialog {

// The element of a control that may be null.
template <typename Control>
inline ui::CScreenElement* ElementOf(const Control* control) {
    return control == nullptr ? nullptr : control->Element();
}

}  // namespace s3re::game::ui::dialog
