// CLogicThread::ProcessEvents (0x00524fa0), part: menu 5, the selected
// settler group (0x52ec5a..0x52fe70).
//
// Purpose: the buttons of the group menu. The page (world ui_special_menu)
// is chosen by UpdateGroupMenu (0x542990) from the current group
// (g_currentSettlerGroup); the big button of most pages is at columns
// 4..36, rows 82..91, and acts only for a non-empty group:
//   page 0  (soldiers and others) "hold position": sends the group first
//           when it changed (SetSettlerGroup 0x03), then HoldPosition (0x1b).
//   page 1  (a single mage of the local player) the eight spells (columns
//           4..15, from rows 84..91 upwards): one the player has the mana
//           for becomes the chosen spell (world spell_chosen, DebugLog);
//           the tooltips are the race's spell names. With a spell chosen,
//           the big button cancels it. When the group isn't a single own
//           mage (and no spell is chosen) the menu closes. In campaign
//           mission 67 the page works only with bit 0x1000 of player 0's
//           mission_state.
//   page 2  (ferries) UnloadShip (0x16) for each ferry of the group on
//           water (terrain 5 or 6).
//   page 3  (trade ships) command 0x1a for each trade ship on water.
//   page 4  (type 41) LoadShip (0x19) for each settler of the type.
//   pages 5..7 (pioneers, types 22 and 23) the group (sent first when it
//           changed) gets MoveUnitsMode2 (0x0e) to its own average position.
// Commands are sent only while g_gameOutcome != 0, as in the original.

#include "game/logic/events/process_events.h"

#include "game/enums/commands.h"
#include "game/enums/races.h"
#include "game/enums/settler_types.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/settlers/settler_groups.h"
#include "game/texts.h"
#include "game/typed_fields.h"

namespace s3re::game::events {

namespace {

constexpr std::int32_t kMenuClosed = 0;
constexpr std::int32_t kMenuGroup = 5;

// The pages (world ui_special_menu, UpdateGroupMenu 0x542990).
constexpr std::int32_t kPageGroup = 0;
constexpr std::int32_t kPageMage = 1;
constexpr std::int32_t kPageFerries = 2;
constexpr std::int32_t kPageTradeShips = 3;
constexpr std::int32_t kPageType41 = 4;
constexpr std::int32_t kPagePioneers = 5;
constexpr std::int32_t kPageType22 = 6;
constexpr std::int32_t kPageType23 = 7;

constexpr std::uint32_t kFeedbackGroup = 0x39;  // PushUiFeedback for the group buttons (probably a sound)
constexpr std::uint32_t kFeedbackSpell = 0x31;
constexpr std::uint32_t kSignal = 1;

// Campaign mission 67 enables the mage page only with this bit of player
// 0's mission_state (CheckGameEnd sets it).
constexpr std::int32_t kMageMission = 67;
constexpr std::int32_t kMissionMageUnlocked = 0x1000;

constexpr std::int32_t kSpells = 8;
// The spell buttons' rows (spell k: kSpellTop[k] .. kSpellBottom[k]; rows
// 75 and the others where two meet belong to both, as in the original).
constexpr std::int32_t kSpellTop[kSpells] = {84, 75, 68, 60, 52, 44, 36, 28};
constexpr std::int32_t kSpellBottom[kSpells] = {91, 83, 75, 67, 59, 51, 43, 35};
// The spell tooltips per race (game texts, group 8).
constexpr std::uint32_t kSpellTooltips[kRaces][kSpells] = {
    {0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39},
    {0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x41},
    {0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49},
    {0x16d, 0x16c, 0x16b, 0x16a, 0x168, 0x169, 0x166, 0x167},
};

// Command 0x1a, sent by the trade ship page; ExecuteCommands has no
// handler for it (re/execute_commands.md), so it does nothing.
constexpr std::uint8_t kCommandTradeShip = 0x1a;

constexpr std::uintptr_t kDebugLog = 0x00428720;

bool In(std::int32_t value, std::int32_t low, std::int32_t high) {
    return value >= low && value <= high;
}

// g_settlerGroupChanged by a signed group number (-1 reads before the
// table, as the original does).
std::int32_t& GroupChanged(std::int32_t group) {
    return *(&g_settlerGroupChanged.get()[0] + group);
}

std::uint8_t& Command(Run& run, std::int32_t index) {
    return run.frame->command[index];
}

void CommandHeader(Run& run, CommandId id, std::uint8_t size) {
    Command(run, 0) = static_cast<std::uint8_t>(NetMessage::CommandRequest);
    Command(run, 1) = static_cast<std::uint8_t>(id);
    Command(run, 2) = size;
}

// The big button of the group pages: columns 4..36, rows 82..91, a real
// click, a non-empty current group.
bool GroupButton(const Run& run) {
    return In(run.column, 4, 36) && In(run.row, 82, 91) && run.Acting() &&
           GroupCount(g_currentSettlerGroup) != 0;
}

// 0x52ecdf..0x52ed86 (and pages 5..7): SetSettlerGroup {0x21, 3, size, ?,
// player, group, count (big-endian), the settlers (big-endian words)} when
// the group changed; then it is marked unchanged.
void SendGroupIfChanged(Run& run) {
    const std::int32_t group = g_currentSettlerGroup;
    if (GroupChanged(group) == 0) {
        return;
    }
    const std::uint16_t count = GroupCount(group);
    const auto pairs = static_cast<std::uint8_t>((count + 1) / 2);
    CommandHeader(run, CommandId::SetSettlerGroup, static_cast<std::uint8_t>((pairs + 2) << 2));
    Command(run, 4) = static_cast<std::uint8_t>(run.world()->local_player);
    Command(run, 5) = static_cast<std::uint8_t>(group);
    Command(run, 6) = static_cast<std::uint8_t>(count >> 8);
    Command(run, 7) = static_cast<std::uint8_t>(count);
    for (std::int32_t i = 0; i < count; ++i) {
        const std::uint16_t settler = GroupEntry(group, i);
        Command(run, 8 + 2 * i) = static_cast<std::uint8_t>(settler >> 8);
        Command(run, 9 + 2 * i) = static_cast<std::uint8_t>(settler);
    }
    if (g_gameOutcome != 0) {
        PushCommand(run, static_cast<std::uint32_t>(Command(run, 2)) >> 2, kSignal);
    }
    GroupChanged(g_currentSettlerGroup) = 0;
}

// 0x52ecac..0x52edca: page 0: hold position.
void HoldPositionPage(Run& run) {
    if (!GroupButton(run)) {
        return;
    }
    Feedback(run, kFeedbackGroup);
    SendGroupIfChanged(run);
    CommandHeader(run, CommandId::HoldPosition, 8);
    Command(run, 4) = static_cast<std::uint8_t>(run.world()->local_player);
    Command(run, 5) = static_cast<std::uint8_t>(g_currentSettlerGroup);
    if (g_gameOutcome != 0) {
        PushCommand(run, 2, kSignal);
    }
}

// 0x52ee79..0x52f4b7: the spell buttons of page 1.
void SpellButtons(Run& run) {
    const std::int32_t column = run.column;
    if (column < 4 || column > 15) {
        return;
    }
    const std::int32_t row = run.row;
    for (std::int32_t spell = 0; spell < kSpells; ++spell) {
        if (!In(row, kSpellTop[spell], kSpellBottom[spell])) {
            continue;
        }
        CGameData* world = run.world();
        const auto& player = world->players[world->local_player];
        if (run.Acting()) {
            if (static_cast<std::uint32_t>(player.mana) < static_cast<std::uint32_t>(player.spell_mana[spell])) {
                continue;
            }
            Feedback(run, kFeedbackSpell);
            run.world()->ui_2d29c = spell + 1;
            RefreshUi(run);
            using LogFn = void(__cdecl*)(const char*, std::int32_t);
            reinterpret_cast<LogFn>(kDebugLog)(texts::kSpellChosenLog, run.world()->ui_2d29c);
        } else {
            const std::int32_t race = player.race;
            if (race >= 0 && race < kRaces) {
                run.thread->tooltip = Tooltip(kSpellTooltips[race][spell]);
            }
        }
    }
}

// 0x52edd8..0x52f528: page 1: the mage's spells.
void MagePage(Run& run) {
    CGameData* world = run.world();
    if (g_campaignMission == kMageMission && (world->players[0].mission_state & kMissionMageUnlocked) == 0) {
        return;
    }
    // A single settler: the local player's mage.
    bool mage = false;
    if (GroupCount(g_currentSettlerGroup) == 1) {
        const auto& settler = world->settlers[GroupEntry(g_currentSettlerGroup, 0)];
        if (settler.owner == world->local_player && TypeOf(settler) == SettlerType::Mage) {
            mage = true;
        }
    }
    if (world->ui_2d29c == 0) {
        if (!mage) {
            world->ui_selection_mode = kMenuClosed;
            RefreshUi(run);
            return;
        }
        SpellButtons(run);
        return;
    }
    // 0x52f4d7: a spell is chosen: the big button cancels it.
    if (In(run.column, 4, 36) && In(run.row, 82, 91) && run.Acting()) {
        world->ui_2d29c = 0;
        RefreshUi(run);
    }
}

// 0x52f56d..0x52f799: pages 2 and 3: a command for each settler of `type`
// in the group that is on water.
void ShipPage(Run& run, SettlerType type, std::uint8_t command) {
    if (!GroupButton(run)) {
        return;
    }
    for (std::int32_t i = 0; i < GroupCount(g_currentSettlerGroup); ++i) {
        const std::uint16_t number = GroupEntry(g_currentSettlerGroup, i);
        if (TypeOf(run.world()->settlers[number]) != type) {
            continue;
        }
        Feedback(run, kFeedbackGroup);
        CGameData* world = run.world();
        const auto& settler = world->settlers[number];
        const std::uint8_t terrain = world->tiles[settler.x][settler.y].terrain;
        if (terrain != kTerrainWater5 && terrain != kTerrainWater6) {
            continue;
        }
        Command(run, 0) = static_cast<std::uint8_t>(NetMessage::CommandRequest);
        Command(run, 1) = command;
        Command(run, 2) = 8;
        Command(run, 4) = static_cast<std::uint8_t>(run.world()->local_player);
        Command(run, 5) = static_cast<std::uint8_t>(number >> 8);
        Command(run, 6) = static_cast<std::uint8_t>(number);
        if (g_gameOutcome != 0) {
            PushCommand(run, 2, kSignal);
        }
    }
}

// 0x52f7e3..0x52f89e: page 4: LoadShip for each settler of type 41 (the
// feedback comes for every settler of the group).
void LoadShipPage(Run& run) {
    if (!GroupButton(run)) {
        return;
    }
    for (std::int32_t i = 0; i < GroupCount(g_currentSettlerGroup); ++i) {
        Feedback(run, kFeedbackGroup);
        const std::uint16_t number = GroupEntry(g_currentSettlerGroup, i);
        if (TypeOf(run.world()->settlers[number]) != SettlerType::Catapult) {
            continue;
        }
        CommandHeader(run, CommandId::LoadShip, 8);
        Command(run, 4) = static_cast<std::uint8_t>(run.world()->local_player);
        Command(run, 5) = static_cast<std::uint8_t>(number >> 8);
        Command(run, 6) = static_cast<std::uint8_t>(number);
        if (g_gameOutcome != 0) {
            PushCommand(run, 2, kSignal);
        }
    }
}

// 0x52f8e4..0x52fe60: pages 5..7: the group moves to its own average
// position (MoveUnitsMode2 {0x21, 0x0e, 12, ?, player, group, x, y}, x and y
// big-endian words; unsigned averages).
void MoveToAveragePage(Run& run) {
    if (!GroupButton(run)) {
        return;
    }
    SendGroupIfChanged(run);
    Feedback(run, kFeedbackGroup);
    const std::int32_t group = g_currentSettlerGroup;
    const std::uint32_t count = GroupCount(group);
    std::uint32_t sumX = 0;
    std::uint32_t sumY = 0;
    for (std::uint32_t i = 0; i < count; ++i) {
        const auto& settler = run.world()->settlers[GroupEntry(group, static_cast<std::int32_t>(i))];
        sumX += settler.x;
        sumY += settler.y;
    }
    const std::uint32_t x = sumX / count;
    const std::uint32_t y = sumY / count;
    CommandHeader(run, CommandId::MoveUnitsMode2, 12);
    Command(run, 4) = static_cast<std::uint8_t>(run.world()->local_player);
    Command(run, 5) = static_cast<std::uint8_t>(g_currentSettlerGroup);
    Command(run, 6) = static_cast<std::uint8_t>(x >> 8);
    Command(run, 7) = static_cast<std::uint8_t>(x);
    Command(run, 8) = static_cast<std::uint8_t>(y >> 8);
    Command(run, 9) = static_cast<std::uint8_t>(y);
    if (g_gameOutcome != 0) {
        PushCommand(run, 3, kSignal);
    }
}

}  // namespace

void SoldiersClick(Run& run) {
    CGameData* world = run.world();
    if (world->ui_selection_mode != kMenuGroup) {
        return;
    }
    switch (world->ui_special_menu) {
    case kPageGroup: HoldPositionPage(run); break;
    case kPageMage: MagePage(run); break;
    case kPageFerries: ShipPage(run, SettlerType::Ferry, static_cast<std::uint8_t>(CommandId::UnloadShip)); break;
    case kPageTradeShips: ShipPage(run, SettlerType::TradeShip, kCommandTradeShip); break;
    case kPageType41: LoadShipPage(run); break;
    case kPagePioneers:
    case kPageType22:
    case kPageType23: MoveToAveragePage(run); break;
    default: break;
    }
}

}  // namespace s3re::game::events
