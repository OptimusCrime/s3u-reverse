// Small members of the lobby's dialogs.

#include "game/ui/lobby_dialog_members.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/menus_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/debug_log.h"
#include "game/ui/controls_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <memory>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {
using namespace ui;

namespace {

namespace logon_status {
constexpr std::uint32_t kClosedTextId = 0x9005f;  // raw-ok: a text id (CGraphicsData::TextAddress)
constexpr std::uint32_t kModalResult2 = 2;
constexpr std::uint32_t kCommandAfterResult2 = 11;
constexpr std::uint32_t kCommandOtherwise = 1;
}  // namespace logon_status

}  // namespace

// Ends the lobby log-on status dialog: disconnects from the lobby, passes the result on as a command and shows the
// closing text.
void CLogonStatusDialog::Close(std::uint32_t command) {
    state = -1;
    shared->DisconnectFromLobby();
    DebugLog(texts::kSurvived);
    Element()->PostCommand(command, 0u);
    const auto text = graphics->TextAddress(logon_status::kClosedTextId, 0xffffffffu);
    std::string argument;
    if (text != nullptr) {
        argument = text;
    }
    status_text.SetText(argument);
}

// Shows the download dialog (probably an update offered by the lobby) modally, then ends the status dialog with its
// outcome.
void CLogonStatusDialog::RunDownloadDialog() {
    const auto dialog = std::make_unique<CDownloadDialog>(graphics, draw_thread, shared);
    const std::uint32_t result = draw_thread->RunModalDialog(dialog.get());
    Close(result == logon_status::kModalResult2 ? logon_status::kCommandAfterResult2 : logon_status::kCommandOtherwise);
}

// Forgets the serial number stored in the game's configuration (probably after the lobby server rejected it).
void Lobby_ClearSerial() {
    const std::string serial;
    g_config->SetSerial(&serial);
}

S3RE_METHOD(0x0043c440, CCreatePlayerDialog::SetNameText);

// Puts a text into the "create player" dialog's name field.
void CCreatePlayerDialog::SetNameText(const std::string& text) { name_edit.SetText(text); }

S3RE_METHOD(0x0043aa30, CLogonStatusDialog::Close);
S3RE_METHOD(0x0043bed0, CLogonStatusDialog::RunDownloadDialog);
S3RE_FUNCTION(0x0043abc0, Lobby_ClearSerial);

}  // namespace s3re::game
