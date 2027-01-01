#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kEmptyNameText = 0x90020;  // raw-ok: a text id (CGraphicsData::TextAddress)
constexpr std::int32_t kAllVariants = -1;
constexpr std::uint32_t kShowFlag = 1;        // ShowMessageBox's second argument
constexpr std::uint32_t kConfirmCommand = 2;  // PostCommand(2, 0): the dialog's OK result

bool NameIsEmpty(CCreateGroupDialog* dialog) { return dialog->name_edit.GetText().empty(); }

}  // namespace

// The OK button of the dialog that creates a lobby group: with no group name typed it shows a message (probably "enter
// a name"), otherwise it closes the dialog with the OK result.
void CCreateGroupDialog::OnConfirm(ui::CScreenElement*) {
    CCreateGroupDialog* const dialog = this;
    if (!NameIsEmpty(dialog)) {
        dialog->Element()->PostCommand(kConfirmCommand, 0);
        return;
    }
    const char* text = (dialog->graphics)->TextAddress(kEmptyNameText, static_cast<std::uint32_t>(kAllVariants));
    std::string message;
    if (text != nullptr) {
        message = text;
    }
    (dialog->owner)->ShowMessageBox(&message, kShowFlag);
}

namespace {

constexpr std::uint32_t kEmptyPlayerNameText = 0x90070;   // raw-ok: a text id (CGraphicsData::TextAddress)
constexpr std::uint32_t kEmptyPasswordText = 0x90071;     // raw-ok: a text id
constexpr std::uint32_t kPasswordMismatchText = 0x90072;  // raw-ok: a text id

bool EditIsEmpty(ui::CEditControl* edit) { return edit->GetText().empty(); }

const char* PlayerText(CCreatePlayerDialog* dialog, std::uint32_t id) {
    return (dialog->graphics)->TextAddress(id, static_cast<std::uint32_t>(kAllVariants));
}

// Shows the message for an empty name or password.
void ShowEmptyFieldMessage(CCreatePlayerDialog* dialog, std::uint32_t id) {
    const char* text = PlayerText(dialog, id);
    std::string message;
    if (text != nullptr) {
        message = text;
    }
    (dialog->owner)->ShowMessageBox(&message, kShowFlag);
}

// Whether the password and its repetition differ (repetition read first).
bool PasswordsDiffer(CCreatePlayerDialog* dialog) {
    const std::string repeat = dialog->repeat_edit.GetText();
    return dialog->password_edit.GetText() != repeat;
}

}  // namespace

// The OK button of the dialog that creates a lobby player account: complains about an empty name, an empty password or
// a mistyped password repetition, otherwise closes the dialog with the OK result.
void CCreatePlayerDialog::OnConfirm(ui::CScreenElement*) {
    CCreatePlayerDialog* const dialog = this;
    if (EditIsEmpty(&dialog->name_edit)) {
        ShowEmptyFieldMessage(dialog, kEmptyPlayerNameText);
        return;
    }
    if (EditIsEmpty(&dialog->password_edit)) {
        ShowEmptyFieldMessage(dialog, kEmptyPasswordText);
        return;
    }
    if (!PasswordsDiffer(dialog)) {
        dialog->Element()->PostCommand(kConfirmCommand, 0);
        return;
    }
    const char* text = PlayerText(dialog, kPasswordMismatchText);
    std::string message;
    if (text != nullptr) {
        message = text;
    }
    (dialog->owner)->ShowMessageBox(&message, kShowFlag);
}

S3RE_METHOD(0x0043e510, CCreateGroupDialog::OnConfirm);
S3RE_METHOD(0x0043c670, CCreatePlayerDialog::OnConfirm);

}  // namespace s3re::game
