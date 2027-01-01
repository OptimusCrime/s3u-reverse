// The connection dialog's "search games" and "new game" buttons.

#include "game/framework/critical_section.h"
#include "game/ui/controls_layout.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr std::uint32_t kTextBusy = 0x900b3;          // raw-ok: a text id
constexpr std::uint32_t kTextNoConnection = 0x90018;  // raw-ok: a text id
constexpr std::uint32_t kTextNoName = 0x90070;        // raw-ok: a text id
constexpr std::uint32_t kNoSelection = 0xffffffffu;
constexpr std::uint32_t kCommandNewGame = 12;  // PostCommand's command: probably "continue to the game setup"

void ShowText(CConnectionDialog* self, std::uint32_t textId) {
    ui::message::ShowTextMessage(self->graphics, self->draw_thread, textId);
}

bool Busy(CConnectionDialog* self) { return self->shared->busy != 0; }

std::uint32_t Selection(CConnectionDialog* self) { return self->provider_list->GetSelection(); }

void OpenConnection(CConnectionDialog* self, const std::string* address) {
    self->shared->RequestOpenConnection(address);
}

// OnNewGame's part under the lock (0x47f33e..0x47f453).
void StartNewGame(CConnectionDialog* self) {
    if (self->shared->requested_state == static_cast<std::int32_t>(MenuNetState::kIdle)) {
        const std::string address = self->address_edit->GetText();
        OpenConnection(self, &address);
    }
    std::string name = self->name_edit->GetText();
    g_config->SetPlayerName(&name);
    self->shared->player_name = name;
    self->Element()->PostCommand(kCommandNewGame, 0u);
}

}  // namespace

S3RE_METHOD(0x0047df70, CConnectionDialog::OnSearchGames);
S3RE_METHOD(0x0047efd0, CConnectionDialog::OnNewGame);

// The connection dialog's "search games" button: opens the chosen connection (with the address typed in) so that the
// running games can be listed; refused while another network task runs or without a connection.
void CConnectionDialog::OnSearchGames(ui::CScreenElement*) {
    if (Busy(this)) {
        ShowText(this, kTextBusy);
        return;
    }
    const std::uint32_t selection = Selection(this);
    if (selection == kNoSelection) {
        ShowText(this, kTextNoConnection);
        return;
    }
    const std::string address = address_edit->GetText();
    OpenConnection(this, &address);
}

// The connection dialog's "new game" button: with a connection and a player name, stores the name, opens the connection
// if needed and moves on to the game setup.
void CConnectionDialog::OnNewGame(ui::CScreenElement*) {
    if (Busy(this)) {
        ShowText(this, kTextBusy);
        return;
    }
    const std::uint32_t selection = Selection(this);
    if (selection == kNoSelection) {
        ShowText(this, kTextNoConnection);
        return;
    }
    std::string name = name_edit->GetText();
    if (name == texts::kEmpty.c_str()) {
        ShowText(this, kTextNoName);
        return;
    }
    const GameLock locked(shared->GetLock());
    StartNewGame(this);
}

}  // namespace s3re::game
