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

// Text ids (CGraphicsData::TextAddress).
constexpr std::uint32_t kEmptyNameText = 0x90020;         // raw-ok: a text id
constexpr std::uint32_t kEmptyPlayerNameText = 0x90070;   // raw-ok: a text id
constexpr std::uint32_t kEmptyPasswordText = 0x90071;     // raw-ok: a text id
constexpr std::uint32_t kPasswordMismatchText = 0x90072;  // raw-ok: a text id

constexpr std::uint32_t kConfirmCommand = 2;  // PostCommand(2, 0): the dialog's OK result

}  // namespace

// The OK button of the dialog that creates a lobby group: with no group name typed it shows a message (probably "enter
// a name"), otherwise it closes the dialog with the OK result.
void CCreateGroupDialog::OnConfirm(ui::CScreenElement*) {
    if (name_edit.GetText().empty()) {
        owner->ShowText(kEmptyNameText);
    } else {
        Element()->PostCommand(kConfirmCommand, 0);
    }
}

// The OK button of the dialog that creates a lobby player account: complains about an empty name, an empty password or
// a mistyped password repetition, otherwise closes the dialog with the OK result.
void CCreatePlayerDialog::OnConfirm(ui::CScreenElement*) {
    if (name_edit.GetText().empty()) {
        owner->ShowText(kEmptyPlayerNameText);
    } else if (password_edit.GetText().empty()) {
        owner->ShowText(kEmptyPasswordText);
    } else if (password_edit.GetText() != repeat_edit.GetText()) {
        owner->ShowText(kPasswordMismatchText);
    } else {
        Element()->PostCommand(kConfirmCommand, 0);
    }
}

S3RE_METHOD(0x0043e510, CCreateGroupDialog::OnConfirm);
S3RE_METHOD(0x0043c670, CCreatePlayerDialog::OnConfirm);

}  // namespace s3re::game
