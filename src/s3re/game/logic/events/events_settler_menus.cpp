// CLogicThread::ProcessEvents (0x00524fa0), part: menu 3, the settler
// menus (0x52c237..0x52e1b0).
//
// Purpose: the settler pages of the side panel (drawn by
// panel_settlers.cpp). Four tabs (rows 11..18) choose the page (world
// ui_2d2a0; the fourth also sets draw_flag_2d280). Pages 2 and 3 work on
// the area the thread holds (thread area_in_view != 0; area number
// area_high * 256 + area_low) and send commands (pushed only while
// g_gameOutcome != 0):
//   page 2  the three shares of the area (ChangeToolSettings kinds 1..3,
//           one step more or less); the specialists: the local player's
//           geologists, thieves or pioneers around the screen centre as
//           settler group 0 (SelectSettlersOfType, three ranges each), and
//           carriers made into geologists, thieves, pioneers or pioneers
//           back into carriers at the screen centre, 5 or 1 at a time
//           (ConvertCarriers);
//   page 3  the soldier promotions of the three kinds (PromoteSoldiers,
//           only with enough mana and below the last level), the three
//           percentages up / down by 5 or 1 (ChangeToolSettings 4..9) and
//           a switch of the area (kind 10);
//   page 4  a click on the goods grid chooses the good of the history
//           chart (world chart_selection; a good the local player's race
//           doesn't have chooses none).
// Every button acts on a real click (most with a feedback sound first)
// and sets its tooltip on the hover event; the Amazons get their own
// texts for many of them. Page 4 has no tooltips.

#include "game/logic/events/process_events.h"

#include "game/enums/commands.h"
#include "game/enums/races.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/tables.h"

namespace s3re::game::events {

namespace {

constexpr std::int32_t kMenuSettlers = 3;
constexpr std::int32_t kPageShares = 2;    // and the specialists
constexpr std::int32_t kPageSoldiers = 3;  // promotions and the tool percentages
constexpr std::int32_t kPageGoods = 4;     // the goods history chart

// PushUiFeedback values of these buttons (probably sounds): a small and a
// big step up and down (a switch: big up = on, big down = off).
constexpr std::uint32_t kFeedbackMore = 0x2f;
constexpr std::uint32_t kFeedbackLess = 0x30;
constexpr std::uint32_t kFeedbackMuchMore = 0x31;
constexpr std::uint32_t kFeedbackMuchLess = 0x32;

constexpr std::uint8_t kCommandSize12 = 12;  // bytes (3 dwords)
constexpr std::uint8_t kCommandSize8 = 8;    // bytes (2 dwords)
constexpr std::uint32_t kCommandSignal = 1;

constexpr std::int32_t kLastSoldierLevel = 2;

struct Rect {
    std::int32_t firstColumn, lastColumn, firstRow, lastRow;
};

bool In(const Run& run, const Rect& rect) {
    return run.column >= rect.firstColumn && run.column <= rect.lastColumn && run.row >= rect.firstRow &&
           run.row <= rect.lastRow;
}

bool LocalPlayerIsAmazon(const Run& run) {
    const CGameData* world = run.world();
    return world->players[world->local_player].race == static_cast<std::int32_t>(Race::Amazon);
}

// The hover event: the tooltip, the Amazons' own text if there is one.
void SetTooltip(Run& run, std::uint32_t text, std::uint32_t amazonText) {
    run.thread->tooltip = Tooltip(LocalPlayerIsAmazon(run) ? amazonText : text);
}

std::uint8_t* BeginCommand(Run& run, CommandId id, std::uint8_t size) {
    std::uint8_t* command = run.frame->command;
    command[0] = static_cast<std::uint8_t>(NetMessage::CommandRequest);
    command[1] = static_cast<std::uint8_t>(id);
    command[2] = size;  // byte 3 is not written
    return command;
}

void SendCommand(Run& run, std::uint32_t dwords) {
    if (g_gameOutcome != 0) {
        PushCommand(run, dwords, kCommandSignal);
    }
}

// ChangeToolSettings(kind, value, player, area as a big-endian word).
void ToolSettingsCommand(Run& run, std::uint8_t kind, std::uint8_t value) {
    std::uint8_t* command = BeginCommand(run, CommandId::ChangeToolSettings, kCommandSize12);
    command[4] = kind;
    command[5] = value;
    command[6] = static_cast<std::uint8_t>(run.world()->local_player);
    command[7] = static_cast<std::uint8_t>(run.thread->area_high);
    command[8] = static_cast<std::uint8_t>(run.thread->area_low);
    SendCommand(run, 3);
}

// ---------------------------------------------------------------- tabs

struct Tab {
    Rect rect;
    std::int32_t page;
    std::uint32_t tooltip;
};
constexpr Tab kTabs[] = {
    {{0, 9, 11, 18}, 1, 0x5a},  // 0x52c244..0x52c39c
    {{10, 19, 11, 18}, 2, 0x5b},
    {{20, 29, 11, 18}, 3, 0x5c},
    {{30, 39, 11, 18}, kPageGoods, 0x155},
};

void Tabs(Run& run) {
    for (const Tab& tab : kTabs) {
        if (!In(run, tab.rect)) {
            continue;
        }
        if (!run.Acting()) {
            run.thread->tooltip = Tooltip(tab.tooltip);
            continue;
        }
        Feedback(run);
        CGameData* world = run.world();
        world->ui_2d2a0 = tab.page;
        world->refresh_ui = 1;
        if (tab.page == kPageGoods) {
            world->draw_flag_2d280 = 1;
        }
        CallThread<callee::kClearSelection>(run.thread);
    }
}

// ---------------------------------------------------------------- page 2

// 0x52c3bb..0x52c826: the three shares, one step more (value 1) or less (0).
struct ShareButton {
    std::int32_t firstRow;  // three rows
    std::uint8_t kind;
    std::uint8_t value;
};
constexpr ShareButton kShareButtons[] = {
    {30, 1, 1}, {33, 1, 0}, {38, 2, 1}, {41, 2, 0}, {46, 3, 1}, {49, 3, 0},
};
constexpr std::int32_t kShareFirstColumn = 2, kShareLastColumn = 5;

void Shares(Run& run) {
    for (const ShareButton& button : kShareButtons) {
        if (!In(run, {kShareFirstColumn, kShareLastColumn, button.firstRow, button.firstRow + 2})) {
            continue;
        }
        if (!run.Acting()) {
            SetTooltip(run, 0x67u + button.kind - 1, 0x17fu + button.kind - 1);
            continue;
        }
        Feedback(run, button.value != 0 ? kFeedbackMore : kFeedbackLess);
        ToolSettingsCommand(run, button.kind, button.value);
        CallThread<callee::kClearSelection>(run.thread);
    }
}

// 0x52c826..0x52cb2d: the local player's specialists of a type around the
// screen centre as settler group 0 (SelectSettlersOfType modes 3, 2, 1:
// the larger area, up to 100 nearby, the nearest one).
struct SelectButton {
    Rect rect;
    SettlerType type;
    std::uint32_t mode;
    std::uint32_t tooltip, amazonTooltip;
};
constexpr SelectButton kSelectButtons[] = {
    {{1, 3, 62, 65}, SettlerType::Geologist, 3, 0xb2, 0x185},
    {{1, 3, 66, 69}, SettlerType::Geologist, 2, 0xb2, 0x185},
    {{1, 3, 70, 73}, SettlerType::Geologist, 1, 0xb2, 0x185},
    {{1, 3, 76, 79}, SettlerType::Thief, 3, 0xb3, 0x186},
    {{1, 3, 80, 83}, SettlerType::Thief, 2, 0xb3, 0x186},
    {{1, 3, 84, 87}, SettlerType::Thief, 1, 0xb3, 0x186},
    {{21, 23, 62, 65}, SettlerType::Pioneer, 3, 0xb4, 0x187},
    {{21, 23, 66, 69}, SettlerType::Pioneer, 2, 0xb4, 0x187},
    {{21, 23, 70, 73}, SettlerType::Pioneer, 1, 0xb4, 0x187},
};

void SelectSpecialists(Run& run) {
    for (const SelectButton& button : kSelectButtons) {
        if (!In(run, button.rect)) {
            continue;
        }
        if (!run.Acting()) {
            SetTooltip(run, button.tooltip, button.amazonTooltip);
            continue;
        }
        // No feedback and no ClearSelection here.
        CallThread<callee::kSelectSettlersOfType>(run.thread, static_cast<std::uint32_t>(button.type), button.mode);
    }
}

// The tile at the screen centre (0x52cb62..0x52cbf0; the original repeats
// the computation inline in each button, like CGameData::ScreenCenterTileX/Y
// 0x5158f0/0x515980): unsigned 32-bit arithmetic with signed divisions.
struct TilePoint {
    std::uint32_t x, y;
};

TilePoint ScreenCentreTile(const CGameData* world) {
    const auto rowOfCamera =
        static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::uint32_t>(world->camera_y) + 1600) / 18);
    const std::uint32_t top = 2 * rowOfCamera - 200;
    const auto left = static_cast<std::uint32_t>(
        static_cast<std::int32_t>(static_cast<std::uint32_t>(world->camera_x) - 208) / 16);
    const std::uint32_t column = left - ((world->map_size - top) >> 1);
    const auto rows = static_cast<std::uint32_t>(static_cast<std::int32_t>(g_screenHeight + 255) / 9 + 11);
    const auto columns = static_cast<std::uint32_t>(static_cast<std::int32_t>(g_screenWidth + 23) / 16 + 10);
    return {(rows >> 2) + column + (columns >> 1), top + (rows >> 1)};
}

// 0x52cb2d..0x52d60f: carriers made into specialists (kind 1 geologists,
// 2 thieves, 3 pioneers, 4 pioneers back into carriers), at the screen
// centre, 5 or 1 at a time.
struct ConvertButton {
    Rect rect;
    std::uint8_t kind;
    std::uint8_t count;
    std::uint32_t tooltip, amazonTooltip;
};
constexpr ConvertButton kConvertButtons[] = {
    {{13, 17, 62, 67}, 1, 5, 0x79, 0x177},
    {{13, 17, 68, 73}, 1, 1, 0x7a, 0x178},
    {{13, 17, 76, 81}, 2, 5, 0x7b, 0x179},
    {{13, 17, 82, 87}, 2, 1, 0x7c, 0x17a},
    {{33, 37, 62, 67}, 3, 5, 0x7d, 0x17b},
    {{33, 37, 68, 73}, 3, 1, 0x7e, 0x17c},
    {{33, 37, 76, 81}, 4, 5, 0x7f, 0x17d},
    {{33, 37, 82, 87}, 4, 1, 0x80, 0x17e},
};

void ConvertCarriers(Run& run) {
    for (const ConvertButton& button : kConvertButtons) {
        if (!In(run, button.rect)) {
            continue;
        }
        if (!run.Acting()) {
            SetTooltip(run, button.tooltip, button.amazonTooltip);
            continue;
        }
        const TilePoint centre = ScreenCentreTile(run.world());
        Feedback(run, kFeedbackMore);
        // ConvertCarriers(kind, player, x, y as big-endian words, count).
        std::uint8_t* command = BeginCommand(run, CommandId::ConvertCarriers, kCommandSize12);
        command[4] = button.kind;
        command[5] = static_cast<std::uint8_t>(run.world()->local_player);
        command[6] = static_cast<std::uint8_t>(centre.x >> 8);
        command[7] = static_cast<std::uint8_t>(centre.x);
        command[8] = static_cast<std::uint8_t>(centre.y >> 8);
        command[9] = static_cast<std::uint8_t>(centre.y);
        command[10] = button.count;
        SendCommand(run, 3);
        CallThread<callee::kClearSelection>(run.thread);
    }
}

// ---------------------------------------------------------------- page 3

// 0x52d62e..0x52d889: a promotion of the soldiers of a kind (1 swordsmen,
// 2 bowmen, 3 pikemen), paid from the player's mana.
constexpr Rect kPromotionRects[] = {{2, 13, 43, 50}, {14, 25, 43, 50}, {26, 37, 43, 50}};

void Promotions(Run& run) {
    for (std::uint8_t kind = 1; kind <= 3; ++kind) {
        if (!In(run, kPromotionRects[kind - 1])) {
            continue;
        }
        CGameData* world = run.world();
        if (!run.Acting()) {
            SetTooltip(run, 0xa9u + kind - 1, 0x182u + kind - 1);
            continue;
        }
        const layout::Player& player = world->players[world->local_player];
        if (static_cast<std::uint32_t>(player.mana_total) < static_cast<std::uint32_t>(player.promotion_cost) ||
            player.soldier_levels[kind - 1] == kLastSoldierLevel) {
            continue;
        }
        Feedback(run, kFeedbackMuchMore);
        // PromoteSoldiers(player, kind).
        std::uint8_t* command = BeginCommand(run, CommandId::PromoteSoldiers, kCommandSize8);
        command[4] = static_cast<std::uint8_t>(run.world()->local_player);
        command[5] = kind;
        SendCommand(run, 2);
        CallThread<callee::kClearSelection>(run.thread);
    }
}

// 0x52d889..0x52dfd9: the three percentages of the area up (kinds 4..6)
// or down (7..9) by 5 or 1.
struct PercentButton {
    Rect rect;
    std::uint32_t feedback;
    std::uint8_t kind;
    std::uint8_t value;
    std::uint32_t tooltip;
};
constexpr PercentButton kPercentButtons[] = {
    {{16, 19, 62, 67}, kFeedbackMuchMore, 4, 5, 0x6a}, {{20, 23, 62, 67}, kFeedbackMore, 4, 1, 0x6a},
    {{16, 19, 70, 75}, kFeedbackMuchMore, 5, 5, 0x6b}, {{20, 23, 70, 75}, kFeedbackMore, 5, 1, 0x6b},
    {{16, 19, 78, 83}, kFeedbackMuchMore, 6, 5, 0x6c}, {{20, 23, 78, 83}, kFeedbackMore, 6, 1, 0x6c},
    {{30, 33, 62, 67}, kFeedbackLess, 7, 1, 0x6d},     {{34, 37, 62, 67}, kFeedbackMuchLess, 7, 5, 0x6d},
    {{30, 33, 70, 75}, kFeedbackLess, 8, 1, 0x6e},     {{34, 37, 70, 75}, kFeedbackMuchLess, 8, 5, 0x6e},
    {{30, 33, 78, 83}, kFeedbackLess, 9, 1, 0x6f},     {{34, 37, 78, 83}, kFeedbackMuchLess, 9, 5, 0x6f},
};

void Percentages(Run& run) {
    for (const PercentButton& button : kPercentButtons) {
        if (!In(run, button.rect)) {
            continue;
        }
        if (!run.Acting()) {
            run.thread->tooltip = Tooltip(button.tooltip);
            continue;
        }
        Feedback(run, button.feedback);
        ToolSettingsCommand(run, button.kind, button.value);
        CallThread<callee::kClearSelection>(run.thread);
    }
}

// 0x52dfd9..0x52e0d8: the area's switch (Area +0x241, ChangeToolSettings
// kind 10 with the new value).
constexpr Rect kSwitchRect = {16, 37, 86, 91};
constexpr std::uint8_t kSwitchKind = 10;

std::uint8_t SwitchOfArea(const Run& run) {
    const std::uint32_t area = (static_cast<std::uint32_t>(run.thread->area_high) << 8) +
                               static_cast<std::uint32_t>(run.thread->area_low);
    return run.world()->areas[area].setting_241;
}

void AreaSwitch(Run& run) {
    if (!In(run, kSwitchRect)) {
        return;
    }
    if (!run.Acting()) {
        run.thread->tooltip = Tooltip(0x70);
        return;
    }
    Feedback(run, SwitchOfArea(run) == 0 ? kFeedbackMuchMore : kFeedbackMuchLess);
    ToolSettingsCommand(run, kSwitchKind, static_cast<std::uint8_t>(1 - SwitchOfArea(run)));
    CallThread<callee::kClearSelection>(run.thread);
}

// ---------------------------------------------------------------- page 4

// 0x52e0d8..0x52e1aa: the goods grid, 6 x 6 cells per good from (2, 58);
// a real click only. The grid's last column and row (column 38, row 94)
// give a seventh index (deliberately as the original: it reads on into
// the next row, or past the table).
constexpr Rect kGoodsGrid = {2, 38, 58, 94};
constexpr std::int32_t kGoodsCell = 6;
constexpr std::int32_t kGoodsPerRow = 6;

void GoodsChart(Run& run) {
    CGameData* world = run.world();
    if (world->ui_2d2a0 != kPageGoods || !run.Acting() || !In(run, kGoodsGrid)) {
        return;
    }
    world->chart_selection = (run.column - kGoodsGrid.firstColumn) / kGoodsCell +
                             kGoodsPerRow * ((run.row - kGoodsGrid.firstRow) / kGoodsCell) + 1;
    world = run.world();
    const std::int32_t good = g_chartGoods[world->chart_selection];
    // The race argument: the race's low byte; the original leaves 5 *
    // local_player in the upper bytes (only the low byte is read).
    const auto player = static_cast<std::uint32_t>(world->local_player);
    const std::uint32_t race = ((5 * player) & 0xffffff00u) |
                               (static_cast<std::uint32_t>(world->players[world->local_player].race) & 0xffu);
    const auto allowed = static_cast<std::uint8_t>(CallOn<callee::kBuildingTypeAllowedForRace>(world, race, good));
    if (allowed == 0) {
        run.world()->chart_selection = 0;
    }
    run.world()->ui_2d2a0 = kPageGoods;
    run.world()->refresh_ui = 1;
}

}  // namespace

void SettlerMenusClick(Run& run) {
    if (run.world()->ui_selection_mode != kMenuSettlers) {
        return;
    }
    Tabs(run);
    if (run.world()->ui_2d2a0 == kPageShares && run.thread->area_in_view != 0) {  // 0x52c39c
        Shares(run);
        SelectSpecialists(run);
        ConvertCarriers(run);
    }
    if (run.world()->ui_2d2a0 == kPageSoldiers && run.thread->area_in_view != 0) {  // 0x52d60f
        Promotions(run);
        Percentages(run);
        AreaSwitch(run);
    }
    GoodsChart(run);
}

}  // namespace s3re::game::events
