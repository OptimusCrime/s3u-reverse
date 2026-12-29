// CGameLaunchDialog::OnRaceButton (0x0048ddf0; Dirk\netdialogs.cpp; a
// start Ghidra missed, wip/b1-part3: re/extra_functions.tsv). thiscall
// (sender) ret 4: the functor of the race buttons of the game launch
// dialog.
//
// Only when GameSettings::FirstSetupHasParty 0x431900 (on g_gameSettings;
// else EAX = its). Unless +0xcc is set, the shared data's (+0xc4) state
// +8 is read under its lock (GetLock 0x4672d0, CLock 0x60da00 / ~CLock
// 0x60da20; no unwinding state). With +0xcc set or the state 4 or 5, the
// sender is compared with the race buttons' elements (control +0x68c: 0xff
// (random), +0x70c: 0, +0x78c: 1, +0x80c: 2, +0x88c: 3; null checks on the
// controls' addresses); otherwise, or for another sender, the "race" is the
// sender value itself. Then FirstSetupHasParty again (false: EAX = its);
// the local player's setup (LocalPlayerId 0x434cb0, PlayerSetupById
// 0x435390):
// - its byte +0x68 clear (GetMemberByte68 0x49f580; probably "ready" or
//   "fixed"): SetRequestedRace 0x49f550 (race); EAX = its;
// - otherwise the text 0x900ac (TextAddress 0x5faaa0 on +0xc8, (id, -1))
//   in a message box (ShowMessageBox 0x496d50 on +0xc0, (&message, 1)),
//   the message built and destroyed inline (allocator bytes: the sender's
//   low byte, its argument slot); then GetMemberDword64 0x49f510 of the
//   setup: EAX = its.
// Unwinding (funcinfo 0x6799b0): the message (_Tidy_free 0x401d20 while
// built or destroyed, ~string 0x401b60 around the message box), the
// temporaries (_Tidy_free).

#include "game/enums/races.h"
#include "game/call.h"
#include "game/framework/win32_api_idioms.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_locks.cpp
// net/menu_shared_data.cpp
// net/net_player_setup.cpp
// ui/game_settings_access.cpp
// ui/game_settings_players.cpp

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::int32_t kStateSetup = 4;  // the shared data's states in which races can change
constexpr std::int32_t kStateSetupToo = 5;
constexpr std::uint32_t kTextRaceLocked = 0x900ac;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;     // TextAddress's second argument
constexpr std::uint32_t kRandomRace = 0xff;

// The dialog's race buttons and the race each one chooses.
struct RaceButton {
    ui::CImageButton* button;
    std::uint32_t race;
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

GameSettings* Settings() { return &g_gameSettings.get(); }

std::uint32_t RaceOf(CGameLaunchDialog* self, std::uintptr_t sender) {
    std::int32_t state = 0;
    if (self->in_lobby == 0) {
        framework::CLock lock{};  // a Win32::CLock
        lock.Lock(self->shared->GetLock());
        state = self->shared->net_state;
        lock.Unlock();
    }
    if (self->in_lobby == 0 && state != kStateSetup && state != kStateSetupToo) {
        return static_cast<std::uint32_t>(sender);  // x64-ok: a number, no address
    }
    for (const RaceButton& button : RaceButtons(self)) {
        if (sender == static_cast<std::uintptr_t>(framework::MessageParameterOf(button.button->Element()))) {
            return button.race;
        }
    }
    return static_cast<std::uint32_t>(sender);  // x64-ok: a number, no address
}

// The message 0x900ac (0x48df94..0x48e148).
void ShowRaceLocked(CGameLaunchDialog* self, std::uint8_t allocator) {
    ui::message::MessageForm form;
    form.end = ui::message::End::kRelease;
    ui::message::ShowTextMessage(self->graphics, self->draw_thread, kTextRaceLocked, kAnyRace, allocator, form);
}

}  // namespace

void __fastcall CGameLaunchDialog_OnRaceButton(CGameLaunchDialog* self, void* edx, std::uintptr_t sender);
using OnRaceButtonFn = decltype(&CGameLaunchDialog_OnRaceButton);

S3RE_HOOK(0x0048ddf0, CGameLaunchDialog_OnRaceButton, decltype(&CGameLaunchDialog_OnRaceButton), Original_CGameLaunchDialog_OnRaceButton,
          CGameLaunchDialog_OnRaceButton);

// Purpose: A race button of the game launch dialog: the local player asks
// for that race (or a random one), unless the player's choice is locked;
// then a message says so.
void __fastcall CGameLaunchDialog_OnRaceButton(CGameLaunchDialog* self, void*, std::uintptr_t sender) {
    const std::uint32_t party = Settings()->FirstSetupHasParty();
    if ((party & 0xff) == 0) {
        return;
    }
    const std::uint32_t race = RaceOf(self, sender);
    const std::uint32_t again = Settings()->FirstSetupHasParty();
    if ((again & 0xff) == 0) {
        return;
    }
    const std::uint32_t local = Settings()->LocalPlayerId();
    if ((Settings()->PlayerSetupById(local)->RaceLocked() & 0xff) == 0) {
        Settings()->PlayerSetupById(local)->SetRequestedRace(race);
        return;
    }
    ShowRaceLocked(self, static_cast<std::uint8_t>(sender));
    Settings()->PlayerSetupById(local)->Race();
}

}  // namespace s3re::game
