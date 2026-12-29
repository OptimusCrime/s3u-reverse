#pragma once

// The destruction of the controls that are members of a dialog. The
// compiler inlined the destructors to different depths, and the functions
// called are part of what the tests compare, so there is a function for
// each form; they all destroy the member completely.

#include "game/call.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace s3re::msvc6 {
// msvc6/deleting_destructors.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here.

namespace ui {

inline void EraseString(msvc6::String& s) {
    s.Erase(0, msvc6::detail::Npos());
    s.Tidy(1);
}

// A CStaticText: its text's destructor called, or inlined as erase and
// _Tidy; then the element's.
inline void DestroyText(CStaticText& label) {
    label.text.Destroy();
    label.CScreenElement::Destroy();
}

}  // namespace ui
}  // namespace s3re::game
