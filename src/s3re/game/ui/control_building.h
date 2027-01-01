#pragma once

// What the constructors of CScreenGroup and the classes with a CScreenGroup part need.

#include "game/call.h"
#include "game/strings.h"
#include "game/ui/screen_element_layout.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <string>

namespace s3re::msvc6 {}  // namespace s3re::msvc6

namespace s3re::game {

void CStaticText_SetText(ui::CStaticText* self, std::string text);  // ui/ui_static_text.cpp

// For a text without a caption.
inline constexpr std::string kNoCaption{};

// The dialogs' layout is in units of 4 pixels.
constexpr PixelRect Scaled(std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom) {
    return PixelRect{left * 4, top * 4, right * 4, bottom * 4};
}

// label.SetText(text) with the game's by-value string argument.
inline void SetLabel(ui::CStaticText& label, const char* text) { CStaticText_SetText(&label, OrEmpty(text)); }

}  // namespace s3re::game
