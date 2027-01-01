#include "game/call.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::dialog;
namespace msg = ui::message;

constexpr std::uint32_t kTextNotSynchronized = 0x900af;  // raw-ok: text ids
constexpr std::uint32_t kTextNotReady = 0x900ae;         // raw-ok
constexpr std::uint32_t kTextSlotsOpen = 0x900b0;        // raw-ok

GameSettings& Settings() { return g_gameSettings.get(); }

void ShowText(CGameLaunchDialog* self, std::uint32_t textId) {
    msg::ShowTextMessage(self->graphics, self->draw_thread, textId);
}

// Whether every player is synchronized and ready and has a slot; false after a message.
bool CheckPlayers(CGameLaunchDialog* self) {
    bool ok = true;
    std::int32_t i = 0;
    do {
        if (i >= static_cast<std::int32_t>(Settings().PlayerCount())) {
            break;
        }
        DirkPlayer player(*Settings().PlayerSetup(i));
        if (player.Value58() != 0) {
            ShowText(self, kTextNotSynchronized);
            ok = false;
        } else if ((player.Flag54() & 0xff) == 0) {
            ShowText(self, kTextNotReady);
            ok = false;
        } else if (player.Type() == 0) {
            ShowText(self, kTextSlotsOpen);
            ok = false;
        }
        ++i;
    } while (ok);
    return ok;
}

bool PlayersAreReady(CGameLaunchDialog* self) {
    return (Settings().FirstSetupHasParty() & 0xff) != 0 && (self->in_lobby != 0 || CheckPlayers(self));
}

}  // namespace

S3RE_METHOD(0x004912d0, CGameLaunchDialog::CanStartGame);

// Before a multiplayer game starts, checks that every player is synchronized, ready and that all slots are filled;
// tells the host what is missing in a message box.
std::uint32_t CGameLaunchDialog::CanStartGame() { return PlayersAreReady(this) ? 1u : 0u; }

}  // namespace s3re::game
