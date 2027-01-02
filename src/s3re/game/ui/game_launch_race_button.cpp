#include "game/enums/races.h"
#include "game/framework/win32_api_idioms.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr int kStateSetup = 4;  // the shared data's states in which races can change
constexpr int kStateSetupToo = 5;
constexpr int kTextRaceLocked = 0x900ac;  // raw-ok: a text id
constexpr int kRandomRace = 0xff;

// The dialog's race buttons and the race each one chooses.
struct RaceButton {
    ui::CImageButton* button;
    int race;
};
std::array<RaceButton, 5> RaceButtons(CGameLaunchDialog* self) {
    return {{
        {&self->race_button0, kRandomRace},
        {&self->race_button1, static_cast<std::uint32_t>(Race::Roman)},
        {&self->race_button2, static_cast<std::uint32_t>(Race::Egyptian)},
        {&self->race_button3, static_cast<std::uint32_t>(Race::Asian)},
        {&self->race_button4, static_cast<std::uint32_t>(Race::Amazon)},
    }};
}

int RaceOf(CGameLaunchDialog* self, const ui::CScreenElement* sender) {
    int state = 0;
    if (self->in_lobby == 0) {
        framework::CLock lock{};  // a Win32::CLock
        lock.Lock(self->shared->GetLock());
        state = self->shared->net_state;
        lock.Unlock();
    }
    if (self->in_lobby == 0 && state != kStateSetup && state != kStateSetupToo) {
        // x64-ok: no race, as in the original
        return static_cast<int>(framework::MessageParameterOf(sender));
    }
    for (const RaceButton& button : RaceButtons(self)) {
        if (sender == button.button->Element()) {
            return button.race;
        }
    }
    return static_cast<int>(framework::MessageParameterOf(sender));  // x64-ok: no race, as in the original
}

}  // namespace

S3RE_METHOD(0x0048ddf0, CGameLaunchDialog::OnRaceButton);

// A race button of the game launch dialog: the local player asks for that race (or a random one), unless the player's
// choice is locked; then a message says so.
void CGameLaunchDialog::OnRaceButton(ui::CScreenElement* sender) {
    if (!g_gameSettings.FirstSetupHasParty()) {
        return;
    }
    const int race = RaceOf(this, sender);
    if (!g_gameSettings.FirstSetupHasParty()) {
        return;
    }
    const int local = g_gameSettings.LocalPlayerId();
    if (!g_gameSettings.PlayerSetupById(local)->RaceLocked()) {
        g_gameSettings.PlayerSetupById(local)->SetRequestedRace(race);
        return;
    }
    draw_thread->ShowText(kTextRaceLocked);
    g_gameSettings.PlayerSetupById(local)->Race();
}

}  // namespace s3re::game
