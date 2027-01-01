// The four buttons of the game setup dialog that choose a kind of game with its team setup.

#include "containers/vector.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "registration.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr std::uint32_t kSetupTeams = 1;
constexpr std::uint32_t kSetupFixed = 2;
constexpr std::uint32_t kVariantPairs = 4;           // the variant chosen for two equal teams
constexpr std::uint32_t kTextNgoQuestion = 0x90174;  // raw-ok: a text id
constexpr std::uint32_t kTextNgoRange = 0x90175;     // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xffffffffu;
constexpr std::uint32_t kAskValue = 5;  // ShowMessageBox3's kind: probably a value input
constexpr std::uint32_t kMessageBoxOk = 1;
constexpr std::int32_t kMinMinutes = 15;
constexpr std::int32_t kMaxMinutes = 120;
constexpr std::uint32_t kDefaultMinutes = 60;
constexpr std::uint32_t kPairTeams = 2;
constexpr std::int32_t kMinPairSize = 2;
constexpr std::size_t kFormatBytes = 0xd0;  // the original's sprintf buffer

void AssignViaCopies(std::string* s, const char* text) { *s = text; }

// A game text in a message box (the question with the value, or a plain
// message): built, shown, erased and freed with the original's states.
void ShowText(CGameSetupDialog* self, std::uint32_t textId, std::string* value) {
    const char* text = self->graphics->TextAddress(textId, kAnyRace);
    std::string message;
    if (text != nullptr) {
        AssignViaCopies(&message, text);
    }
    if (value != nullptr) {
        self->draw_thread->ShowMessageBox3(&message, value, kAskValue);
    } else {
        self->draw_thread->ShowMessageBox(&message, kMessageBoxOk);
    }
}

void SetSetup(CGameSetupDialog* self, std::uint32_t setup, std::uint32_t variant) {
    self->team_setup = setup;
    self->team_variant = variant;
}

// The goods objective's team setup (0x487510..0x4875b6).
void ChooseGoodsObjectiveTeams(CGameSetupDialog* self) {
    if (static_cast<std::uint32_t>(self->team_count) != kPairTeams) {
        SetSetup(self, kSetupFixed, 0);
        return;
    }
    containers::Vector<int>& a = self->humans_per_team;
    const int* first = &a.At(0);
    const int second = a.At(1);  // the first entry is read after this check, as in the original
    if (*first != second) {
        SetSetup(self, kSetupFixed, 0);
        return;
    }
    containers::Vector<int>& b = self->computers_per_team;
    b.At(0) = 0;
    b.At(1) = 0;
    SetSetup(self, kSetupFixed, kVariantPairs);
}

// The goods objective's button (0x487294..0x48762a), while `value` is live.
void AskNgoMinutes(CGameSetupDialog* self, std::string* value) {
    ShowText(self, kTextNgoQuestion, value);
    const char* digits = value->c_str();
    const std::uint32_t minutes = static_cast<std::uint32_t>(msvc6::NumberOf(digits));
    self->ngo_minutes = minutes;
    if (static_cast<std::int32_t>(minutes) < kMinMinutes || static_cast<std::int32_t>(minutes) > kMaxMinutes) {
        self->ngo_minutes = kDefaultMinutes;
        ShowText(self, kTextNgoRange, nullptr);
    }
    ChooseGoodsObjectiveTeams(self);
    self->ApplyTeamSetup();
    self->ladder = 0;
    self->by_clan = 0;
    self->goods_objective = 1;
}

void OnGoodsObjective(CGameSetupDialog* self) {
    char number[kFormatBytes];
    msvc6::Sprintf(number, texts::kIntFormat.c_str(), self->ngo_minutes);
    std::string value;
    AssignViaCopies(&value, number);
    AskNgoMinutes(self, &value);
}

// Two equal teams of at least two players (0x4876b3..0x487851).
void OnEvenTeams(CGameSetupDialog* self) {
    if (static_cast<std::uint32_t>(self->team_count) != kPairTeams) {
        SetSetup(self, kSetupFixed, 0);
    } else {
        containers::Vector<int>& a = self->humans_per_team;
        const int* first = &a.At(0);
        bool pairs = false;
        const int second = a.At(1);  // read before the first, as in the original
        if (*first == second && a.At(0) >= kMinPairSize) {
            containers::Vector<int>& b = self->computers_per_team;
            b.At(0) = 0;
            b.At(1) = 0;
            SetSetup(self, kSetupFixed, kVariantPairs);
            pairs = true;
        }
        if (!pairs) {
            SetSetup(self, kSetupFixed, 0);
        }
    }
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
std::uint32_t CGameSetupDialog::OnGameTypeButton(s3re::game::ui::CScreenElement* sender) {
    const std::uint8_t updating = this->updating;
    if (updating != 0) {
        return updating;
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
    return UpdateControls();
}

}  // namespace s3re::game
