// CUpDown, the number spinner of the menus: a text with the value and two buttons.

#include "game/framework/win32_errors.h"
#include "game/ui/ui_static_text.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::int32_t kInvalidSenderLine = 3075;  // dialog.cpp line of the assert

constexpr std::size_t kTextBufferSize = 1024;

}  // namespace

S3RE_METHOD(0x00422b80, CUpDown::GetValue);
S3RE_METHOD(0x00422b90, CUpDown::SetValue);
S3RE_METHOD(0x00422bf0, CUpDown::SetRange);
S3RE_METHOD(0x00422c20, CUpDown::UpdateText);
S3RE_METHOD(0x00422e50, CUpDown::OnButtonClicked);

// Returns the number a spinner shows.
std::int32_t CUpDown::GetValue() { return value; }

// Sets the number a spinner shows (kept within its range); on a change the text is updated and the owner notified.
void CUpDown::SetValue(std::int32_t value) {
    if (value < min) {
        value = min;
    } else if (value > max) {
        value = max;
    }
    if (value == this->value) {
        return;
    }
    this->value = value;
    UpdateText();
    ui::SenderCallback* listener = this->listener;
    if (listener != nullptr) {
        // The original passes 0 for a null up-down (dead: this is never null).
        listener->Invoke(Element());
    }
}

// Sets a spinner's range and re-clamps its value.
void CUpDown::SetRange(std::int32_t min, std::int32_t max) {
    this->min = min;
    const std::int32_t value = this->value;
    this->max = max;
    SetValue(value);
}

// Shows a spinner's value as its text.
void CUpDown::UpdateText() {
    char buffer[kTextBufferSize];
    msvc6::Sprintf(buffer, texts::kIntFormat, value);
    const std::string argument = buffer;
    CStaticText_SetText(&this->text, argument);
}

// Reacts to a click on a spinner's up or down button: one step up or down within the range.
void CUpDown::OnButtonClicked(ui::CScreenElement* button) {
    std::int32_t value = this->value;
    if (button == up.Element()) {
        if (value < max) {
            ++value;
        }
    } else if (button == down.Element()) {
        if (value > min) {
            --value;
        }
    } else {
        Win32_ThrowAssertmentFailed(texts::kInvalidSender, texts::kDialogFile, kInvalidSenderLine);
    }
    SetValue(value);
}

}  // namespace s3re::game
