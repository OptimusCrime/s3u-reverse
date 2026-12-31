#pragma once

// What the hooked constructors of CScreenGroup and the classes with a
// CScreenGroup part need.

#include "game/call.h"
#include "game/strings.h"
#include "game/ui/screen_element_layout.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"

#include <cstdint>

namespace s3re::msvc6 {}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacement called here.
void CStaticText_SetText(ui::CStaticText* self, msvc6::String text);  // ui/ui_static_text.cpp

// The rectangle of a member, passed to its constructor by address.
struct Place {
    PixelRect rect;
    operator const PixelRect*() const { return &rect; }
};

// The original builds string("") on its stack for a text without a caption.
inline constexpr msvc6::String kNoCaption{};

// The dialogs' layout is in units of 4 pixels (the original calls
// Lobby_ScaleBy4 0x44c450 or has it inlined).
constexpr PixelRect Scaled(std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom) {
    return PixelRect{left * 4, top * 4, right * 4, bottom * 4};
}

// string(text) for one expression, or an empty string for no text.
class TextCopy {
public:
    explicit TextCopy(const char* text) : string_(OrEmpty(text)) {}
    const msvc6::String* get() const { return &string_; }

private:
    msvc6::String string_;
};

// label.SetText(text) with the game's by-value string argument.
inline void SetLabel(ui::CStaticText& label, const char* text) { CStaticText_SetText(&label, OrEmpty(text)); }

}  // namespace s3re::game
