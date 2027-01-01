#include "containers/vector.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr std::uint32_t kSetupFree = 0;
constexpr std::uint32_t kSetupTeams = 1;
constexpr std::uint32_t kSetupFixed = 2;

// The fixed setups' rebuild: A = `count` times `kind`, B = `count` zeros.
void Rebuild(CGameSetupDialog* self, std::int32_t kind, std::uint32_t count) {
    self->humans_locked = 0;
    self->computers_locked = 0;
    self->humans_default = kind;
    self->computers_default = 0;
    self->team_count = count;
    containers::Vector<int>& a = self->humans_per_team;
    containers::Vector<int>& b = self->computers_per_team;
    a.Clear();
    a.Append(kind);
    a.Append(kind);
    b.Clear();
    b.Append(0);
    b.Append(0);
}

// The map's or the chosen setup's teams; false when +0x31c4 is already set
// (the 0x48a834 exit).
bool SetUpTeams(CGameSetupDialog* self, bool& fromMap) {
    const std::uint32_t setup = self->team_setup;
    const std::uint32_t variant = self->team_variant;
    containers::Vector<int>& a = self->humans_per_team;
    containers::Vector<int>& b = self->computers_per_team;
    if (setup == kSetupFree && !self->team_setups.empty()) {
        // 0x48a175: the map's party setup.
        if (self->teams_locked == 0) {
            self->humans_locked = 0;
            self->computers_locked = self->single_player;
        } else {
            self->humans_locked = 1;
            self->computers_locked = 1;
        }
        self->ladder = 0;
        self->by_clan = 0;
        self->goods_objective = 0;
        self->map_file->ReadPartySetup(static_cast<std::uint32_t>(variant), a, b, &self->computers_locked);
        self->team_count = a.size();
        self->humans_default = a.At(0);
        self->computers_default = b.At(0);
        fromMap = true;
        return true;
    }
    if (setup == kSetupFree || (setup == kSetupTeams && variant == 0)) {
        // 0x48a241: two free teams.
        Rebuild(self, 1, 2);
        if (self->single_player == 0) {
            self->ladder = 1;
            return false;
        }
        return true;
    }
    if (setup == kSetupTeams && variant == 3) {
        // 0x48a2fc: one team.
        self->humans_locked = 0;
        self->computers_locked = 0;
        self->humans_default = 1;
        self->computers_default = 0;
        self->team_count = 1;
        a.Clear();
        b.Clear();
        a.Append(1);
        b.Append(0);
        return true;
    }
    if (setup == kSetupTeams && static_cast<std::int32_t>(variant) >= 1) {
        // 0x48a381: as many teams as set (2 when none).
        self->humans_locked = 0;
        self->computers_locked = 0;
        self->humans_default = 1;
        self->computers_default = 0;
        a.Clear();
        b.Clear();
        if (self->team_count == 0) {
            self->team_count = 2;
        }
        for (std::int32_t i = 0; i < static_cast<std::int32_t>(static_cast<std::uint32_t>(self->team_count)); ++i) {
            a.Append(1);
            b.Append(0);
        }
        return true;
    }
    if (setup == kSetupFixed && variant <= 2) {
        // 0x48a442 / 0x48a4ea / 0x48a59a: two teams of kind 2, 3, 4.
        Rebuild(self, 2 + variant, 2);
        return true;
    }
    if (setup == kSetupFixed && variant == 3) {
        // 0x48a64b: three teams of kind 2.
        self->humans_locked = 0;
        self->computers_locked = 0;
        self->humans_default = 2;
        self->computers_default = 0;
        self->team_count = 3;
        a.Clear();
        a.Append(2);
        a.Append(2);
        a.Append(2);
        b.Clear();
        b.Append(0);
        b.Append(0);
        b.Append(0);
        return true;
    }
    // 0x48a822
    self->humans_locked = 0;
    self->computers_locked = 0;
    return true;
}

}  // namespace

S3RE_METHOD(0x0048a150, CGameSetupDialog::ApplyTeamSetup);

// Turns the chosen team setup of the game setup dialog (from the map, free, or one of the fixed setups) into the
// per-team lists the dialog shows and the game starts with.
void CGameSetupDialog::ApplyTeamSetup() {
    bool fromMap = false;
    const bool clearC4 = SetUpTeams(this, fromMap);
    if (!fromMap) {
        if (clearC4) {
            ladder = 0;
        }
        by_clan = 0;
        goods_objective = 0;
    }
    // 0x48a840
    if (single_player == 0) {
        return;
    }
    containers::Vector<int>& a = humans_per_team;
    containers::Vector<int>& b = computers_per_team;
    b.At(0) = std::max(a.At(0) - 1, 0);
    for (std::uint32_t i = 1; i < b.size(); ++i) {
        b[i] = a.At(static_cast<std::int32_t>(i));
    }
}

}  // namespace s3re::game
