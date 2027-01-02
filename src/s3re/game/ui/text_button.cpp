#include "game/strings.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"
#include "game/ui/text_by_id.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

constexpr int kTextButtonStyle = 4;
constexpr int kTextButtonPressedFrame = 1;
constexpr int kNoFrame = -1;

}  // namespace

// Builds a button labelled with a text from the game's text table. Builds a button with a text label (most menu
// buttons).
ui::CTextButton::CTextButton(const PixelRect& place, const std::string& label, int isToggle, int gfxFile)
    : CImageButton(place, isToggle, gfxFile, 0, kTextButtonPressedFrame, kNoFrame) {
    text = label;
    style = kTextButtonStyle;
}

ui::CTextButton::CTextButton(const PixelRect& place, int textId, int isToggle, int gfxFile)
    : CImageButton(place, isToggle, gfxFile, 0, kTextButtonPressedFrame, kNoFrame) {
    style = kTextButtonStyle;
    text = TextById(textId);
}

// 0x42ab70
ui::CTextButton::~CTextButton() noexcept(false) = default;

S3RE_METHOD(0x0041b470, ui::CTextButton::CTextButton);
S3RE_METHOD(0x0041b640, ui::CTextButton::CTextButton);

}  // namespace s3re::game
