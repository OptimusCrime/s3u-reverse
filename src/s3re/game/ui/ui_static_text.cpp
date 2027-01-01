// CStaticText, the text label of the menus and the tooltip.

#include "game/ui/ui_static_text.h"
#include "game/strings.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/text_by_id.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

// A label without its own font uses font id 36 (0x24);
// style 5 (meaning not known) is every new label's.
constexpr std::uint32_t kDefaultFormat = 36;  // DT_VCENTER | DT_SINGLELINE
constexpr std::uint32_t kDefaultFontType = 5;

}  // namespace

S3RE_METHOD(0x0041c580, ui::CStaticText::~CStaticText);

// Destructor of a text label: releases its text, then destroys the element part.
ui::CStaticText::~CStaticText() noexcept(false) = default;

S3RE_METHOD(0x0041c3e0, ui::CStaticText::CStaticText);

// Builds a text label showing a text from the game's text table. Constructor of a text label of the menus (also the
// tooltip's).
ui::CStaticText::CStaticText(const PixelRect& place, const std::string& label, std::uint32_t font)
    : CStaticControl(place) {
    unk20 = 0;
    text = label;
    unk38 = 0;
    format = font != 0 ? font : kDefaultFormat;
    font_type = kDefaultFontType;
    transparent = 1;
}

ui::CStaticText::CStaticText(const PixelRect& place, std::uint32_t textId, std::uint32_t font) : CStaticControl(place) {
    unk20 = 0;
    unk38 = 0;
    format = font != 0 ? font : kDefaultFormat;
    font_type = kDefaultFontType;
    transparent = 1;
    text = OrEmpty(TextById(textId));
}

S3RE_METHOD(0x0041c680, ui::CStaticText::CStaticText);

S3RE_METHOD(0x0041ca60, ui::CStaticText::SetFontType);

// Sets a text label's font type (the Dialog font and colour index; the tooltip uses 0xc).
void ui::CStaticText::SetFontType(std::uint32_t fontType) { font_type = fontType; }

void CStaticText_SetText(ui::CStaticText* self, std::string text);
S3RE_FUNCTION(0x0041c810, CStaticText_SetText);

namespace {}  // namespace

// Changes a text label's text (and redraws it). Used by the menus for every label whose text changes: numbers of
// spinners and progress bars, list cells, dialog titles.
void CStaticText_SetText(ui::CStaticText* self, std::string text) {
    self->text = text;
    self->Invalidate();
    // The by-value argument's destructor (0x41c93f..0x41c9d7).
}

}  // namespace s3re::game
