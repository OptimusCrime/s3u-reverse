// The checks behind the game setup dialog's OK button.

#include "game/framework/win32_errors.h"
#include "game/ui/map_checksum_check.h"
#include "containers/vector.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "registration.h"

#include <cstddef>
#include <numeric>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game::ui {}  // namespace s3re::game::ui

namespace s3re::game {

namespace {

using namespace ui::dialog;
namespace msg = ui::message;

constexpr std::uint32_t kTextMapNeedsS3 = 0x9016f;      // raw-ok: text ids
constexpr std::uint32_t kTextNoTeamSetups = 0x90095;    // raw-ok
constexpr std::uint32_t kTextDefaultName = 0x90035;     // raw-ok
constexpr std::uint32_t kTextNoGameName = 0x9002b;      // raw-ok
constexpr std::uint32_t kTextTooManyPlayers = 0x9002a;  // raw-ok
constexpr std::uint32_t kTextLadderMap = 0x90134;       // raw-ok
constexpr std::uint32_t kTextLadderTeams = 0x90135;     // raw-ok
constexpr std::uint32_t kTextLadderEven = 0x90136;      // raw-ok
constexpr std::uint32_t kTextLadderNoAi = 0x90137;      // raw-ok
constexpr std::uint32_t kTextLadderTwo = 0x90153;       // raw-ok
constexpr std::uint32_t kTextLadderNoEcoWar = 0x90167;  // raw-ok
constexpr std::uint32_t kTextEconomicWar = 0x9016a;     // raw-ok

constexpr std::int32_t kComputerCountLine = 3764;
constexpr std::uint32_t kLadderTeamCount = 2;
constexpr std::int32_t kLadderMinimumPerTeam = 2;
constexpr std::uint32_t kKnownMapKind = 1;  // CheckMapChecksum's kind: the known maps

std::int32_t Sum(const containers::Vector<int>& values) { return std::accumulate(values.begin(), values.end(), 0); }

void Show(CGameSetupDialog* self, std::uint32_t textId) {
    msg::ShowTextMessage(self->graphics, self->draw_thread, textId);
}

bool HasNoGameName(CGameSetupDialog* self) {
    const std::string& name = self->game_name;
    if (name == texts::kEmpty.c_str()) {
        return true;
    }
    const char* defaultName = self->graphics->TextAddress(kTextDefaultName, msg::kAnyRace);
    if (defaultName != nullptr) {
        return name == defaultName;
    }
    return name.empty();
}

std::string MapPath(const CGameSetupDialog* self) {
    return self->map_folder + texts::kBackslash.c_str() + self->map_name;
}

// The chosen map is not the random map and not a known ladder map.
bool LadderMapRejected(CGameSetupDialog* self) {
    const std::string path = MapPath(self);
    if (path == texts::kRandomMapPath.c_str()) {
        return false;
    }
    const std::uint32_t checksum = self->map_file->GetChecksum();
    std::uint32_t unusedThis = 0;
    return (game::ui::CheckMapChecksum(&unusedThis, &path, checksum, kKnownMapKind) & 0xff) == 0;
}

// The ladder rules: two teams of equal size without computer players (with the Option flag at least 2 players each), no
// economic war, and a known or random map. False after a message.
bool CheckLadder(CGameSetupDialog* self) {
    const std::string& saved = g_mapDirSavedMulti;
    if (self->map_folder == saved) {
        return true;
    }
    std::uint32_t text = 0;
    containers::Vector<int>& humans = self->humans_per_team;
    containers::Vector<int>& computers = self->computers_per_team;
    if (LadderMapRejected(self)) {
        text = kTextLadderMap;
    } else if (humans.size() != kLadderTeamCount) {
        text = kTextLadderTeams;
    } else {
        std::int32_t* first = &humans.At(0);
        const std::int32_t second = humans.At(1);
        if (*first != second) {
            text = kTextLadderEven;
        } else {
            std::int32_t* firstAi = &computers.At(0);
            const std::int32_t secondAi = computers.At(1);
            if (*firstAi + secondAi != 0) {
                text = kTextLadderNoAi;
            } else if (self->by_clan != 0 && humans.At(0) < kLadderMinimumPerTeam) {
                text = kTextLadderTwo;
            } else if (self->goods_objective != 0) {
                text = kTextLadderNoEcoWar;
            } else {
                return true;
            }
        }
    }
    Show(self, text);
    return false;
}

// Whether an economic war is allowed: two equal teams without computer players, and no ladder game.
bool EconomicWarAllowed(CGameSetupDialog* self) {
    containers::Vector<int>& humans = self->humans_per_team;
    containers::Vector<int>& computers = self->computers_per_team;
    if (humans.size() != kLadderTeamCount) {
        return false;
    }
    std::int32_t* first = &humans.At(0);
    const std::int32_t second = humans.At(1);
    if (*first != second) {
        return false;
    }
    std::int32_t* firstAi = &computers.At(0);
    const std::int32_t secondAi = computers.At(1);
    if (*firstAi + secondAi != 0) {
        return false;
    }
    return self->ladder == 0;
}

}  // namespace

S3RE_METHOD(0x0048abd0, CGameSetupDialog::Validate);

// Checks the multiplayer game settings before the host opens the game (map available, a team setup, a game name, the
// player limit, the ladder and Economic War rules) and explains each problem in a message box; the OK button only goes
// on when it returns true.
std::uint32_t CGameSetupDialog::Validate() {
    bool ok = true;
    ReadControls();
    if (map_needs_s3 != 0 && random_amazons == 0) {
        Show(this, kTextMapNeedsS3);
        ok = false;
    }
    if (team_setup == 0 && team_setups.empty()) {
        Show(this, kTextNoTeamSetups);
        ok = false;
    }
    if (HasNoGameName(this)) {
        Show(this, kTextNoGameName);
        ok = false;
    }
    const std::int32_t humans = Sum(humans_per_team);
    if (humans > static_cast<std::int32_t>(max_players)) {
        Show(this, kTextTooManyPlayers);
        return 0;
    }
    if (!ok) {
        return 0;
    }
    const std::int32_t computers = Sum(computers_per_team);
    if (single_player != 0 && computers != humans - 1) {
        Win32_ThrowAssertmentFailed(texts::kWrongComputerCount.c_str(), texts::kNetdialogsFile.c_str(),
                                    kComputerCountLine);
    }
    if (ladder != 0 && single_player == 0) {
        if (!CheckLadder(this)) {
            ok = false;
        }
    }
    if (goods_objective != 0 && single_player == 0) {
        if (!ok || !EconomicWarAllowed(this)) {
            ok = false;
            Show(this, kTextEconomicWar);
        }
    }
    return ok ? 1u : 0u;
}

}  // namespace s3re::game
