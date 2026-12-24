// Menus::priv::CGameStatsDialog::CGameStatsDialog (0x00491820;
// Dirk\netdialogs.cpp, r20-part4). thiscall (graphicsData, mostDerived)
// ret 8. EAX = this.
//
//   most derived: vbptrs +4 = 0x658274, +0x3c = 0x65826c, the virtual base
//     CScreenElement() 0x415610 at +0x73c (EH state 0 with the base flag);
//   CDialog({0, 0, 800, 600}, background, 0) 0x427850, the background
//     GuiImagePointer 0x5fac70 (0x2000f) on graphicsData; +0xc0 =
//     graphicsData (state 1);
//   CStaticText +0xc4 (string variant 0x41c3e0; ScaleBy4(0, 6, 200, 14),
//     an empty string, 0x24), the string built as string(string(""))
//     inlined: _Tidy 0x402170, assign(chars) 0x4021c0, assign(substr)
//     0x401d60 and the inlined _Tidy(true)s; then the inlined destructor
//     (erase(0, npos) and _Tidy(true));
//   CListView +0x108 (ScaleBy4(4, 21, 196, 145), 4, line height, 1)
//     0x423540, the line height CScreenElement::GetLineHeight(1) 0x4168d0 on the
//     element + 4, at least 20 (GetLineHeight called a second time when it
//     is); CButton +0x6c4 (rect ScaleBy4(0, 0, 800, 600) by value, 0, 1)
//     0x41a830 (state 10);
//   the vtables (+0 0x658268, +0x38 0x65825c, element 0x6581d8), vtordisp
//     displacement - 0x738;
//   the static text: SetFormat(0x25) 0x41ca50, SetFontType(9) 0x41ca60,
//     SetTextId 0x41c9f0 by g_gameOutcome (1: 0x900cf "won", 0: 0x900d0,
//     otherwise 0x900f0);
//   the list's columns: AddColumn 0x423ab0 (0, 16), (5, 16), (5, 24), then
//     AddColumnWithTextId 0x423d30 0x900c2 (0, 112), 0x900c3 (7, 80),
//     0x900c4..0x900cb (7, 64);
//   the column maxima: for the 20 entries of g_playerInfo that have a row
//     (+4 != 0), the largest of each of the nine statistics (+0x20..+0x40,
//     unsigned, starting from 1);
//   per such entry (row = +4 - 1): lines added (AddLine(line height, 0)
//     0x4240f0) until GetLineCount 0x424580 reaches +4; SetCellText 0x4245c0
//     (row, 0, the row number as "%i" text, built like the empty string
//     above, then destroyed inline); SetCellFrame 0x424ab0 (row, 2,
//     0x2000d, 2 * +0x18, 0); SetCellText (row, 3, the name +8);
//     SetCellProgress 0x424d70 (row, 4..12, maximum, statistic);
//   the list element's slot 6 (+0x18) with 1, +0x708 = 2 (the button's
//     result); AddChild 0x416f10: the static text itself, the list's and
//     the button's elements; SetDefaultButton / SetCancelButton(+0x6c4).
// The local strings' allocator byte is an unwritten byte of the original's
// frame (esp+0x13); ours 0 (docs/reimplementation_notes.md, "Uninitialized
// stack data in general"): never read, also not the title's copy of it.
// The original builds the strings from the constant "" (0x7a7868) and the
// sprintf buffer with a branch for a null text that is never taken.
// Unwinding (funcinfo 0x67a1c8): the local strings, the members in reverse
// order, the CDialog part and (most derived) the element, as the C++ compiler
// does for ours.

#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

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
constexpr std::uint32_t kWonText = 0x900cf;       // raw-ok: a text id
constexpr std::uint32_t kLostText = 0x900d0;      // raw-ok: a text id
constexpr std::uint32_t kOtherText = 0x900f0;     // raw-ok: a text id
constexpr std::uint32_t kFirstStatText = 0x900c4;  // raw-ok: a text id (0x900c4..0x900cb)
constexpr std::uint32_t kCloseResult = 2;
constexpr std::uint32_t kTitleFont = 0x24;
constexpr std::uint32_t kListFlags = 4;
constexpr std::int32_t kStatistics = 9;
constexpr std::int32_t kPlayers = 20;
constexpr std::int32_t kMinLineHeight = 20;
constexpr std::int32_t kLinePadding = 4;
constexpr RECT kScreen{0, 0, 800, 600};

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
    list.AddColumn(0, 16, 0, 0);
    list.AddColumn(5, 16, 0, 0);
    list.AddColumn(5, 24, 0, 0);
    list.AddColumnWithTextId(kFirstStatText - 2, 0, 112, 0, 0);
    list.AddColumnWithTextId(kFirstStatText - 1, 7, 80, 0, 0);
    for (std::uint32_t i = 0; i < 8; ++i) {
        list.AddColumnWithTextId(kFirstStatText + i, 7, 64, 0, 0);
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

CGameStatsDialog::CGameStatsDialog(gfx::CGraphicsData* graphicsData)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCGameStatsDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCGameStatsDialog))),
      CDialog(kScreen, build::GuiImage(graphicsData, kBackgroundImage)),
      graphics(graphicsData),
      title(Place{Scaled(0, 6, 200, 14)}, &kNoCaption, kTitleFont),
      list(Place{Scaled(4, 21, 196, 145)}, kListFlags, LineHeight(Element())),
      close_button(Scaled(0, 0, 800, 600), 0) {
    S3RE_PART_FUNCTION(CGameStatsDialog_ConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCGameStatsDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCGameStatsDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCGameStatsDialog_element);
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

extern "C" CGameStatsDialog* __fastcall CGameStatsDialog_ConstructPart(CGameStatsDialog* self, S3RE_PART_EDX(void* edx)
                                                                       gfx::CGraphicsData* graphicsData,
                                                                       std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the statistics screen shown after a game: a title that
// says whether the game was won, and a table with one row per player (row
// number, colour, name and nine statistics as bars against the best
// player's value).
CGameStatsDialog* __fastcall CGameStatsDialog_Construct(CGameStatsDialog* dialog, void*, gfx::CGraphicsData* graphicsData,
                                                        std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CGameStatsDialog_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphicsData, mostDerived);
    });
}

S3RE_HOOK(0x00491820, CGameStatsDialog_Construct, decltype(&CGameStatsDialog_Construct), Original_CGameStatsDialog_Construct,
          CGameStatsDialog_Construct);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/built_dialog_test_kit.h): the bases and members are built
// for real; the list's columns, lines and cells are recording stubs
// (GetLineCount counts the lines the stub AddLine added, the cells' texts by
// contents). g_playerInfo and g_gameOutcome are set per case.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;

constexpr std::size_t kNames = 0x0100;     // the players' names, 0x40 bytes each
constexpr std::size_t kGraphics = 0x0800;  // the graphics data (only passed on)

std::uint32_t g_lines = 0;

std::uint32_t __fastcall LineCountStub(std::uint32_t self, void*) {
    kit::Record(0x00424580, self, nullptr, 0);
    return g_lines;
}
std::uint32_t __fastcall AddLineStub(std::uint32_t self, void*, std::uint32_t height, std::uint32_t b) {
    ++g_lines;
    const std::uint32_t values[2] = {height, b};
    return kit::Record(0x004240f0, self, values, 2);
}
std::uint32_t __fastcall CellTextStub(std::uint32_t self, void*, std::uint32_t line, std::uint32_t column,
                                      const msvc6::String* text) {
    const std::uint32_t values[2] = {line, column};
    kit::Record(0x004245c0, self, values, 2);
    return kit::RecordText(0x004245c0, self, *text);
}

// The players of one case: names in the test's buffer or none.
void MakePlayers(test::Rng& r, PlayerInfo* players) {
    std::uint8_t* const names = reinterpret_cast<std::uint8_t*>(kit::Current().base + kNames);
    for (std::int32_t p = 0; p < kPlayers; ++p) {
        PlayerInfo& info = players[p];
        std::memset(&info, 0, sizeof(info));
        info.rank = r.Chance(1, 3) ? 0 : static_cast<std::int32_t>(1 + r.Below(r.Chance(1, 8) ? 30 : 8));
        if (r.Chance(1, 2)) {
            std::uint8_t* const block = names + 0x40 * p;
            block[0] = 0;  // the reference count
            info.name.ptr = reinterpret_cast<char*>(block + 1);
            info.name.len = 1 + r.Below(20);
            info.name.res = info.name.len;
        }
        for (std::int32_t* field = info.stats.words(); field != info.stats.words() + 11; ++field) {
            *field = static_cast<std::int32_t>(r.Chance(1, 4) ? r.Next32() : r.Below(50));
        }
    }
}

void Compare(test::Context& ctx, decltype(&CGameStatsDialog_Construct) ours, int cases) {
    kit::Stubs stubs;
    stubs.This<0x00423ab0, 4>()   // CListView::AddColumn
        .This<0x00423d30, 5>()    // CListView::AddColumnWithTextId
        .This<0x00424ab0, 5>()    // CListView::SetCellFrame
        .This<0x00424d70, 4>();   // CListView::SetCellProgress
    const test::ScopedJump lineCount(0x00424580, reinterpret_cast<const void*>(&LineCountStub));
    const test::ScopedJump addLine(0x004240f0, reinterpret_cast<const void*>(&AddLineStub));
    const test::ScopedJump cellText(0x004245c0, reinterpret_cast<const void*>(&CellTextStub));
    PlayerInfo saved[kPlayers];
    std::memcpy(saved, &g_playerInfo.get(), sizeof(saved));
    const std::int32_t savedOutcome = g_gameOutcome;
    const auto with = [](decltype(&CGameStatsDialog_Construct) fn) {
        return [fn](CGameStatsDialog* dialog, test::Rng& r, std::uint32_t mostDerived) {
            static constexpr std::int32_t kOutcomes[] = {0, 1, 2, -1};
            g_gameOutcome = kOutcomes[r.Below(4)];
            MakePlayers(r, &g_playerInfo[0]);
            g_lines = r.Below(4);
            kit::g_dialogRun.extraLineHeight = r.Below(20);  // (the minimum is 16 + the padding)
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(kit::Current().base + kGraphics),
                      mostDerived);
        };
    };
    kit::CompareDialogConstructors<CGameStatsDialog>(
        ctx, "CGameStatsDialog", cases, 150, vbtables::kCGameStatsDialog, vbtables::kCGameStatsDialog_group,
        with(Original_CGameStatsDialog_Construct), with(ours),
        [](CGameStatsDialog* dialog) { dialog->title.text.allocator = 0; });
    std::memcpy(&g_playerInfo.get(), saved, sizeof(saved));
    g_gameOutcome = savedOutcome;
}

// Wrong: the button's result 1.
CGameStatsDialog* __fastcall WrongConstruct(CGameStatsDialog* self, void* edx, gfx::CGraphicsData* graphicsData,
                                            std::uint32_t mostDerived) {
    CGameStatsDialog* const result = CGameStatsDialog_Construct(self, edx, graphicsData, mostDerived);
    self->close_button.command_id = 1;
    return result;
}

}  // namespace

S3RE_TEST(GameStatsDialogConstruct_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CGameStatsDialog_Construct, 1000);
    S3RE_EXPECT(kit::g_dialogsThrown > 100);
}

S3RE_TEST(GameStatsDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
