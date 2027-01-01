#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::int32_t kStateSetup = 4;  // the shared data's states in which teams can change
constexpr std::int32_t kStateSetupToo = 5;
constexpr std::uint32_t kTextHost = 0x900b1;      // raw-ok: a text id
constexpr std::uint32_t kTextSavegame = 0x9012a;  // raw-ok: a text id
constexpr std::uint32_t kTextOption2A = 0x90144;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xFFFFFFFFu;   // TextAddress's second argument
constexpr std::uint32_t kMessageBoxOk = 1;
constexpr std::uint32_t kNoPlayer = 0xFFFFFFFFu;  // PlayerIdForRow: no player in the row
constexpr std::uint32_t kNotReady = 0;

GameSettings& Settings() { return g_gameSettings.get(); }

// The text in a message box (0x48da56..0x48db37 and its two copies).
void ShowText(CGameLaunchDialog* self, std::uint32_t textId) {
    const char* text = self->graphics->TextAddress(textId, kAnyRace);
    std::string message;
    if (text != nullptr) {
        message = text;
    }
    self->draw_thread->ShowMessageBox(&message, kMessageBoxOk);
}

// The local player joins the row's player's team (leaving "ready" when the
// team changes).
void JoinTeamOfRow(CGameLaunchDialog* self, std::uint32_t row) {
    const std::uint32_t id = static_cast<std::uint32_t>(self->PlayerIdForRow(row));
    if (id == kNoPlayer) {
        return;
    }
    const std::uint32_t local = Settings().LocalPlayerId();
    const std::uint32_t team = Settings().PlayerSetup(id)->Party();
    if (Settings().PlayerSetupById(local)->Party() != team) {
        Settings().PlayerSetupById(local)->SetFlag54(kNotReady);
    }
    Settings().PlayerSetupById(local)->RequestParty(team);
}

}  // namespace

// A click on a player's team cell in the game launch dialog: the local player asks to join that player's team, unless
// the game's settings don't allow team changes (host, savegame, fixed teams: then a message says so).
void CGameLaunchDialog::OnTeamCell(ui::CScreenElement* /*column*/, std::uint32_t row, std::uint32_t /*c*/) {
    const std::uint32_t party = Settings().FirstSetupHasParty();
    if ((party & 0xff) == 0) {
        return;
    }
    framework::CLock lock{};  // a Win32::CLock (one pointer)
    lock.Lock(shared->GetLock());
    const std::int32_t state = shared->net_state;
    lock.Unlock();
    if (state != kStateSetup && state != kStateSetupToo) {
        return;
    }
    if ((Settings().IsHost() & 0xff) != 0) {
        ShowText(this, kTextHost);
        return;
    }
    if (Settings().IsSavegame() != 0) {
        ShowText(this, kTextSavegame);
        return;
    }
    if (Settings().Option2A() != 0) {
        ShowText(this, kTextOption2A);
        return;
    }
    JoinTeamOfRow(this, row);
}

S3RE_METHOD(0x0048d9e0, CGameLaunchDialog::OnTeamCell);

}  // namespace s3re::game
