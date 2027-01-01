// The four buttons of the game setup dialog that choose a kind of game with its team setup.

#include "containers/vector.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/strings.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "registration.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr std::uint32_t kSetupTeams = 1;
constexpr std::uint32_t kSetupFixed = 2;
constexpr std::uint32_t kVariantPairs = 4;           // the variant chosen for two equal teams
constexpr std::uint32_t kTextNgoQuestion = 0x90174;  // raw-ok: a text id
constexpr std::uint32_t kTextNgoRange = 0x90175;     // raw-ok: a text id
constexpr std::uint32_t kAskValue = 5;               // AskInMessageBox's kind: probably a value input
constexpr std::int32_t kMinMinutes = 15;
constexpr std::int32_t kMaxMinutes = 120;
constexpr std::uint32_t kDefaultMinutes = 60;
constexpr std::int32_t kPairTeams = 2;
constexpr std::int32_t kMinPairSize = 2;
constexpr std::int32_t kAnySize = 0;

void SetSetup(CGameSetupDialog* self, std::uint32_t setup, std::uint32_t variant) {
    self->team_setup = setup;
    self->team_variant = variant;
}

// Two teams of equal size (at least `minSize`) play without computers, as pairs; other teams keep their players.
void ChoosePairsIfEqual(CGameSetupDialog* self, std::int32_t minSize) {
    SetSetup(self, kSetupFixed, 0);
    const containers::Vector<int>& humans = self->humans_per_team;
    if (self->team_count == kPairTeams && humans.ValueAt(0) == humans.ValueAt(1) && humans.ValueAt(0) >= minSize) {
        self->computers_per_team.At(0) = 0;
        self->computers_per_team.At(1) = 0;
        SetSetup(self, kSetupFixed, kVariantPairs);
    }
}

// The goods objective's button: asks for its minutes.
void OnGoodsObjective(CGameSetupDialog* self) {
    std::string value = std::to_string(static_cast<std::int32_t>(self->ngo_minutes));
    self->draw_thread->AskInMessageBox(self->graphics->Text(kTextNgoQuestion), value, kAskValue);
    const std::uint32_t minutes = static_cast<std::uint32_t>(msvc6::NumberOf(value.c_str()));
    self->ngo_minutes = minutes;
    if (static_cast<std::int32_t>(minutes) < kMinMinutes || static_cast<std::int32_t>(minutes) > kMaxMinutes) {
        self->ngo_minutes = kDefaultMinutes;
        self->draw_thread->ShowMessageBox(self->graphics->Text(kTextNgoRange));
    }
    ChoosePairsIfEqual(self, kAnySize);
    self->ApplyTeamSetup();
    self->ladder = 0;
    self->by_clan = 0;
    self->goods_objective = 1;
}

// Two equal teams of at least two players.
void OnEvenTeams(CGameSetupDialog* self) {
    ChoosePairsIfEqual(self, kMinPairSize);
    self->ApplyTeamSetup();
    self->ladder = 1;
    self->by_clan = 1;
    self->goods_objective = 0;
}

template <typename Control>
bool IsSender(const Control& control, const ui::CScreenElement* sender) {
    return sender == control.Element();
}

}  // namespace

S3RE_METHOD(0x004871f0, CGameSetupDialog::OnGameTypeButton);

// One of the team setup buttons of the game setup dialog: sets the chosen setup; the goods objective's button first
// asks for its minutes (15..120), even teams only become pairs when both teams are equal.
void CGameSetupDialog::OnGameTypeButton(s3re::game::ui::CScreenElement* sender) {
    if (updating != 0) {
        return;
    }
    ReadControls();
    if (IsSender(fixed_setup_button, sender)) {
        SetSetup(this, kSetupFixed, kVariantPairs);
        goods_objective = 0;
        ApplyTeamSetup();
    }
    if (IsSender(goods_objective_button, sender)) {
        OnGoodsObjective(this);
    } else if (IsSender(duel_button, sender)) {
        SetSetup(this, kSetupTeams, 0);
        goods_objective = 0;
        ApplyTeamSetup();
    } else if (IsSender(clan_button, sender)) {
        OnEvenTeams(this);
    }
    UpdateControls();
}

}  // namespace s3re::game
