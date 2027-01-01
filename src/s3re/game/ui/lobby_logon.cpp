#include "game/ui/lobby_serial_prompt.h"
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

// Logs on to the internet lobby with the name and password typed into the logon dialog: asks for the serial, maybe
// creates a new player first, then shows the logon status dialog and remembers the login.
void CLogonDialog::LogOn(ui::CScreenElement* sender) {
    std::string serial;
    LogOnBody(this, &serial, sender);
}

S3RE_METHOD(0x0043a130, CLogonDialog::LogOn);

}  // namespace s3re::game
