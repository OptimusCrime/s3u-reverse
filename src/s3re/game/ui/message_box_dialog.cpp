#include "game/framework/win32_errors.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/call.h"
#include "game/strings.h"
#include "game/texts.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <memory>

namespace s3re::game {

namespace {

constexpr std::uint32_t kCancelResult = 2;
constexpr std::uint32_t kBoxImage = 0x20010;    // GUI group 2, frame 16
constexpr std::uint32_t kInputImage = 0x20011;  // GUI group 2, frame 17
constexpr std::uint32_t kOkText = 0x90078;      // raw-ok: a text id (group 9, text 0x78), not an offset
constexpr std::uint32_t kCancelText = 0x90079;  // raw-ok: a text id
constexpr std::uint32_t kButtonFile = 0x20001;
constexpr std::uint32_t kTextFont = 0x24;
constexpr std::uint32_t kTextFormat = 16;

enum : std::uint32_t {
    kFlagOk = 1,
    kFlagCancel = 2,
    kFlagInput = 4,
    kFlagAsciiOnly = 8,
    kFlagAnyCharacter = 16,
    kFlagPassword = 32,
};

namespace build = ui::build;

// Reports that there was no memory for an object.
void CheckMemory(bool allocated, const GameText& expression, std::uint32_t line) {
    if (!allocated) {
        Win32_ThrowOutOfMemory(expression, texts::kNetdialogsFile, line);
    }
}

}  // namespace

// Builds the menus' message box: a title text, optionally an OK and a Cancel button and an input field whose text OK
// writes back into the caller's string (flags 1, 2, 4; flags 8..32 are input field options).
CMessageBox::CMessageBox(gfx::CGraphicsData* graphics, const std::string* title, std::string* callersText,
                         std::uint32_t flags)
    : CDialog(Scaled(50, 40, 150, 90), build::GuiImage(graphics, kBoxImage)),
      text(callersText),
      ok_functor(this, ui::On<&CMessageBox::OnOk>) {
    if ((flags & kFlagOk) != 0) {  // 0x492909
        ok_button = std::make_unique<ui::CTextButton>(Place{Scaled(120, 79, 145, 85)}, kOkText, 0, kButtonFile);
        ok_button->click_functor = &ok_functor;
        CScreenGroup::AddChild(ok_button->Element());
        SetDefaultButton(ok_button.get());
    }
    if ((flags & kFlagCancel) != 0) {  // 0x49299d
        cancel_button = std::make_unique<ui::CTextButton>(Place{Scaled(90, 79, 115, 85)}, kCancelText, 0, kButtonFile);
        cancel_button->command_id = kCancelResult;
        CScreenGroup::AddChild(cancel_button->Element());
        SetCancelButton(cancel_button.get());
    }
    Place label{Scaled(55, 45, 145, 75)};
    if ((flags & kFlagInput) != 0) {  // 0x492a32
        input_field = std::make_unique<ui::CEditControl>(Scaled(55, 69, 145, 75), callersText);
        CScreenGroup::AddChild(input_field->Element());
        background = gfx::GuiImage(graphics, kInputImage);
        if ((flags & kFlagAsciiOnly) != 0) {
            input_field->ascii_only = 1;
        }
        if ((flags & kFlagAnyCharacter) != 0) {
            input_field->any_character = 1;
        }
        if ((flags & kFlagPassword) != 0) {
            input_field->password = 1;
        }
        input_field->Element()->SetFlag1F(0);
        label = Place{Scaled(55, 45, 145, 65)};  // above the input field
    }
    text_control = std::make_unique<ui::CStaticText>(label, title, kTextFont);
    text_control->SetFormat(kTextFormat);
    text_control->SetFlag1F(1);
    CScreenGroup::AddChild(text_control.get());
    if (input_field != nullptr) {
        input_field->Element()->SetFocus(nullptr);
    }
}

S3RE_METHOD(0x004927e0, CMessageBox::CMessageBox);

}  // namespace s3re::game
