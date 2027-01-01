// Menus::priv::CLogonDialog::LogOn (0x0043a130, Dirk\LobbyDialogs.cpp; was
// Lobby_sub_43a130): thiscall (std::uint32_t arg) ret 4, void. Called by
// the logon dialog's members 0x439c20 / 0x439ec0 when the player logs on
// to the internet lobby.
//
//   serial = "";
//   name (+0xd0) = the name edit's text (+0x1bc, CEditControl::GetText
//     0x418a10; the temporary erased 0x407b10 and freed);
//   password (+0xe0) = the password edit's text (+0x24c; inline destroy);
//   serial = Lobby_AskSerial(this) (0x439540; inline destroy);
//   remember = the check box (+0x498) IsChecked (0x41a9a0);
//   if serial.compare(0, len, "", 0) (0x40a140) != 0:
//     if arg == the address of the virtual base at +0x2e0:
//       arg's low byte = 1; a CCreatePlayerDialog (operator new 0x4ac,
//       0x43bf90 (+0xc4, +0xc8, 1); null: ThrowOutOfMemory("lpDialog",
//       LobbyDialogs.cpp, 304)); its SetNameText(name) (0x43c440); unless
//       the menu thread's (+0xc8) RunModalDialog (0x496cd0) answers 2:
//       done (the dialog is not deleted); else its GetTexts(name,
//       password) (0x43c460);
//     else arg's low byte = 0;
//     g_config.SetString14(name) (0x412130), SetByte24(remember)
//     (0x412280); a CLogonStatusDialog (operator new 0x244, 0x43a5a0
//     (+0xc4, +0xc8, +0xc0, &name, &password, arg, remember, 1); null:
//     ThrowOutOfMemory("lpStatusDialog", LobbyDialogs.cpp, 323));
//     result = RunModalDialog of it; it is deleted (through its virtual
//     base: slot 0 with 1); result 2: g_config.SetLobbyLogin(1, name,
//     password, remember) (0x412380); result 1: done; otherwise (and
//     after 2) the dialog's own virtual base posts the result
//     (CScreenElement::PostCommand 0x416140 (result, 0)).
//   serial destroyed (inline).
//
// Known difference (uninitialized stack data): `remember` is IsChecked's AL
// stored into the low byte of an uninitialized frame dword (0x43a2e5) and
// passed on as that whole dword; ours has 0 in the upper bytes (the callees
// store / test the low byte only).
//
// Not mirrored: the original's unwind actions for the string temporaries
// (states 1..6; GetText / Lobby_AskSerial / the assignments do not throw
// game exceptions). Mirrored: the serial's destruction and the operator
// delete of a dialog whose constructor throws.

#include "game/call.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/controls_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/address_number.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <memory>

namespace s3re::game {

// ui/lobby_serial_prompt.cpp
std::string Lobby_AskSerial(s3re::game::CLogonDialog* self);

namespace {

constexpr std::uint32_t kModalOk = 2;
constexpr std::uint32_t kModalCancel = 1;

void LogOnBody(CLogonDialog* d, std::string* serial, const ui::CScreenElement* sender) {
    d->name = d->name_edit.GetText();
    d->password = d->password_edit.GetText();
    *serial = Lobby_AskSerial(d);
    const std::uint32_t remember = d->remember_box.IsChecked();
    if (serial->empty()) {
        return;
    }
    // The original keeps "a new player" in the low byte of the argument's
    // stack slot.
    const bool newPlayer = sender == d->log_on_button.Element();
    if (newPlayer) {
        // (The original never frees this dialog.)
        const auto dialog = std::make_unique<CCreatePlayerDialog>(d->graphics, d->draw_thread);
        dialog->SetNameText(&d->name);
        if (d->draw_thread->RunModalDialog(dialog.get()) != kModalOk) {
            return;
        }
        dialog->GetTexts(&d->name, &d->password);
    }
    g_config->SetPlayerName(&d->name);
    g_config.get().SetByte24(remember);
    std::uint32_t result = 0;
    {
        const auto dialog = std::make_unique<CLogonStatusDialog>(d->graphics, d->draw_thread, d->shared, &d->name,
                                                                 &d->password, newPlayer ? 1u : 0u, remember);
        result = d->draw_thread->RunModalDialog(dialog.get());
    }
    if (result == kModalOk) {
        g_config.get().SetLobbyLogin(1, &d->name, &d->password, remember);
    } else if (result == kModalCancel) {
        return;
    }
    d->Element()->PostCommand(result, 0);
}

}  // namespace

// Purpose: Logs on to the internet lobby with the name and password typed
// into the logon dialog: asks for the serial, maybe creates a new player
// first, then shows the logon status dialog and remembers the login.
void CLogonDialog::LogOn(ui::CScreenElement* sender) {
    std::string serial;
    LogOnBody(this, &serial, sender);
}

S3RE_METHOD(0x0043a130, CLogonDialog::LogOn);

}  // namespace s3re::game
