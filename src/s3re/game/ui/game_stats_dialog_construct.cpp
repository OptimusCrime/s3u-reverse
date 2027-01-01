#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/screen_dialogs_layout.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace s3re::game {

namespace {

namespace build = ui::build;

constexpr std::uint32_t kBackgroundImage = 0x2000f;
constexpr std::uint32_t kFrameImage = 0x2000d;
constexpr std::uint32_t kWonText = 0x900cf;        // raw-ok: a text id
constexpr std::uint32_t kLostText = 0x900d0;       // raw-ok: a text id
constexpr std::uint32_t kOtherText = 0x900f0;      // raw-ok: a text id
constexpr std::uint32_t kFirstStatText = 0x900c4;  // raw-ok: a text id (0x900c4..0x900cb)
constexpr std::uint32_t kCloseResult = 2;
constexpr std::uint32_t kTitleFont = 0x24;
constexpr std::uint32_t kListFlags = 4;
constexpr std::int32_t kStatistics = 9;
constexpr std::int32_t kPlayers = 20;
constexpr std::int32_t kMinLineHeight = 20;
constexpr std::int32_t kLinePadding = 4;
constexpr PixelRect kScreen{0, 0, 800, 600};

using Statistics = std::array<std::uint32_t, kStatistics>;

// The nine statistics shown: +0x20..+0x40 of the player's record.
std::uint32_t Statistic(PlayerInfo& info, std::int32_t k) {
    return static_cast<std::uint32_t>(info.stats.words()[2 + k]);
}

// The list's line height: GetLineHeight(1) + 4, at least 20 (the original
// calls GetLineHeight again when it is above the minimum).
std::uint32_t LineHeight(ui::CScreenElement* element) {
    if (element->GetLineHeight(1) + kLinePadding < kMinLineHeight) {
        return kMinLineHeight;
    }
    return static_cast<std::uint32_t>(element->GetLineHeight(1) + kLinePadding);
}

std::uint32_t OutcomeText(std::int32_t outcome) {
    return outcome == 1 ? kWonText : outcome == 0 ? kLostText : kOtherText;
}

void AddColumns(ui::CListView& list) {
    list.AddColumn(0, 16, 0, nullptr);
    list.AddColumn(5, 16, 0, nullptr);
    list.AddColumn(5, 24, 0, nullptr);
    list.AddColumnWithTextId(kFirstStatText - 2, 0, 112, 0, nullptr);
    list.AddColumnWithTextId(kFirstStatText - 1, 7, 80, 0, nullptr);
    for (std::uint32_t i = 0; i < 8; ++i) {
        list.AddColumnWithTextId(kFirstStatText + i, 7, 64, 0, nullptr);
    }
}

// 0x491d39: the largest value of each statistic over the players with a row
// (unsigned, at least 1).
Statistics Maxima() {
    Statistics maxima;
    maxima.fill(1);
    for (std::int32_t p = 0; p < kPlayers; ++p) {
        PlayerInfo& info = g_playerInfo[p];
        if (info.rank == 0) {
            continue;
        }
        for (std::int32_t k = 0; k < kStatistics; ++k) {
            maxima[k] = std::max(maxima[k], Statistic(info, k));
        }
    }
    return maxima;
}

// 0x491dd1: one player's row.
void AddPlayer(CGameStatsDialog* dialog, PlayerInfo& info, const Statistics& maxima) {
    ui::CListView& list = dialog->list;
    const std::int32_t rows = info.rank;
    const std::int32_t row = rows - 1;
    while (static_cast<std::int32_t>(list.GetLineCount()) < rows) {
        list.AddLine(LineHeight(dialog->Element()), 0);
    }
    char number[1024];
    std::sprintf(number, texts::kIntFormat.c_str(), rows);  // the original's sprintf 0x61f27e
    list.SetCellText(row, 0, TextCopy(number).get());
    list.SetCellFrame(row, 2, kFrameImage, static_cast<std::uint32_t>(info.stats.team) * 2, 0);
    list.SetCellText(row, 3, &info.name);
    for (std::int32_t k = 0; k < kStatistics; ++k) {
        list.SetCellProgress(row, 4 + k, maxima[k], Statistic(info, k));
    }
}

}  // namespace

// Builds the statistics screen shown after a game: a title that says whether the game was won, and a table with one row
// per player (row number, colour, name and nine statistics as bars against the best player's value).
CGameStatsDialog::CGameStatsDialog(gfx::CGraphicsData* graphicsData)
    : CDialog(kScreen, build::GuiImage(graphicsData, kBackgroundImage)),
      graphics(graphicsData),
      title(Place{Scaled(0, 6, 200, 14)}, &kNoCaption, kTitleFont),
      list(Place{Scaled(4, 21, 196, 145)}, kListFlags, LineHeight(Element())),
      close_button(Scaled(0, 0, 800, 600), 0) {
    title.SetFormat(0x25);
    title.SetFontType(9);
    title.SetTextId(OutcomeText(g_gameOutcome));
    AddColumns(list);
    const Statistics maxima = Maxima();
    for (std::int32_t p = 0; p < kPlayers; ++p) {
        if (PlayerInfo& info = g_playerInfo[p]; info.rank != 0) {
            AddPlayer(this, info, maxima);
        }
    }
    list.Element()->SetFlag1F(1);
    close_button.command_id = kCloseResult;
    CScreenGroup::AddChild(&title);
    CScreenGroup::AddChild(list.Element());
    CScreenGroup::AddChild(close_button.Element());
    SetDefaultButton(&close_button);
    SetCancelButton(&close_button);
}

S3RE_METHOD(0x00491820, CGameStatsDialog::CGameStatsDialog);

}  // namespace s3re::game
