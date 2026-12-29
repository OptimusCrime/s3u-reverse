#pragma once

// Labels from the game's text table, for the constructors that take a text id
// (CStaticText, CTextButton).

#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/screen_element_layout.h"
#include "msvc6/string.h"

#include <cstdint>

namespace s3re::game {

// ui/screen_element.cpp
gfx::CGraphicsData* Dialog_GraphicsData();

inline constexpr std::uint32_t kAllTextIds = 0xffffffffu;  // TextAddress's second argument

// The text with this id from the graphics data the element `element` sees
// (null when there is none).
inline const char* TextById(const ui::CScreenElement* element, std::uint32_t textId) {
    auto* graphics = Dialog_GraphicsData();
    return (graphics)->TextAddress(textId, kAllTextIds);
}

inline void EmptyString(msvc6::String& text) {
    text.ptr = nullptr;
    text.len = 0;
    text.res = 0;
}

}  // namespace s3re::game
