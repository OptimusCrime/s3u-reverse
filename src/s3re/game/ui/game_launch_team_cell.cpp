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

constexpr int kStateSetup = 4;  // the shared data's states in which teams can change
constexpr int kStateSetupToo = 5;
constexpr int kTextHost = 0x900b1;      // raw-ok: a text id
constexpr int kTextSavegame = 0x9012a;  // raw-ok: a text id
constexpr int kTextOption2A = 0x90144;  // raw-ok: a text id
constexpr int kNoPlayer = -1;           // PlayerIdForRow: no player in the row

// The local player joins the row's player's team (leaving "ready" when the
// team changes).
void JoinTeamOfRow(CGameLaunchDialog* self, int row) {
    const int id = self->PlayerIdForRow(row);
    if (id == kNoPlayer) {
        return;
    }
    const int local = g_gameSettings.LocalPlayerId();
    const int team = g_gameSettings.PlayerSetup(id)->Party();
    if (g_gameSettings.PlayerSetupById(local)->Party() != team) {
        g_gameSettings.PlayerSetupById(local)->SetReady(false);
    }
    g_gameSettings.PlayerSetupById(local)->RequestParty(team);
}

}  // namespace

// A click on a player's team cell in the game launch dialog: the local player asks to join that player's team, unless
// the game's settings don't allow team changes (host, savegame, fixed teams: then a message says so).
void CGameLaunchDialog::OnTeamCell(ui::CScreenElement* /*column*/, int row, int /*c*/) {
    if (!g_gameSettings.FirstSetupHasParty()) {
        return;
    }
    framework::CLock lock{};  // a Win32::CLock (one pointer)
    lock.Lock(shared->GetLock());
    const int state = shared->net_state;
    lock.Unlock();
    if (state != kStateSetup && state != kStateSetupToo) {
        return;
    }
    if (g_gameSettings.IsHost()) {
        draw_thread->ShowText(kTextHost);
        return;
    }
    if (g_gameSettings.IsSavegame()) {
        draw_thread->ShowText(kTextSavegame);
        return;
    }
    if (g_gameSettings.Option2A()) {
        draw_thread->ShowText(kTextOption2A);
        return;
    }
    JoinTeamOfRow(this, row);
}

S3RE_METHOD(0x0048d9e0, CGameLaunchDialog::OnTeamCell);

}  // namespace s3re::game
