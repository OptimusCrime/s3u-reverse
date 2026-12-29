// Menus::priv::CGameLaunchDialog::UpdatePlayerList (0x0048fb30;
// Dirk\netdialogs.cpp, b3-part9). thiscall, no arguments; EAX = the last
// destructor's (~WCBareVectorBase<int> 0x414590; callers ignore it).
//
// The dialog: the menu shared data +0xc4 (its lock), the graphics +0xc8
// (TextAddress 0x5faaa0), flags +0xcc (no local player rows: hides the
// buttons of columns 6..8, shows "Player" instead of names), +0xcd, +0xce
// (toggled at the end: which colour value is shown), the player list view
// +0xd0, two functor objects +0xcc8 / +0xce0 given to the buttons.
//
//   locals: an unused WCValSortedVector<int> (0x437730 (10), grow 5,
//     count 0, vtable 0x655a0c; at the end vtable 0x6559f8 and
//     ~WCBareVectorBase<int>), a Dirk::CPlayer (0x49e8f0 / ~ 0x49ec80), an
//     empty string (_Tidy(false)) and a lock on the shared data (CLock
//     0x60da00 of GetLock 0x4672d0, ~CLock 0x60da20);
//   only when GameSettings::FirstSetupHasParty 0x431900:
//   - rows: when the list's line count (0x424580) differs from TeamCount
//     0x435660 + the setup count 0x49f540 - 1: RemoveAllLines 0x423a70,
//     then per setup (PlayerSetup 0x4351e0 copied into the CPlayer, 0x49edf0)
//     a 4-pixel separator line (AddLine (4, 1)) before each new team
//     (team 0x49f590 not -1 and unlike the counter, which then grows by
//     one) and a row (AddLine (max(16, line height 0x4168d0 (1)), 0));
//   - per setup again (the row skips the separators the same way):
//     column 0 by kind (0x49f350): 1 a player: "Player" 0x900c1 with +0xcc,
//     else its name (CGroup::GetText 0x5db260), "DPlay sync" when empty;
//     2 0x90053, 0 0x90054, 4 0x90055, else "Invalid Playertype";
//     column 2 by race (0x49f510): 0..2 0x9002d..0x9002f, 3 0x90155, else
//     0x90030 (each text through the inlined string(const char*) idiom,
//     SetCellText 0x4245c0, the string erased and freed; kind 0's freed
//     inline); column 3: the colour image (0x2000d, 2c, 2c + 1, -1) of
//     the colour (with +0xce: 0x49dec0 unless -1, else the team 0x49f590;
//     none for -1), both functors on its button; column 4: the frame
//     0x2000e with the ping bars 0x49fb20 when 0x49f4e0 is 0, else 0x2000f
//     with 2 (odd) or 1; column 5: the chat line (0x49f620 wide, narrowed
//     0x60b6a0), its edit shown (element slot 6 (1)), byte +0x48 = 1; for
//     the local player (0x434cb0 == 0x49f4d0): +0x44 = 0, edit slot 0 (1),
//     without +0xcd the cell's slot 3 (0); others: edit slot 0 (0);
//     without +0xcc: column 6 image 0x20011 / 0x20012 (0x49f600), for the
//     host (0x4318a0) column 7 0x20017 (kind 1) / 0x20013, unless a saved
//     game (0x4373c0) column 8 0x20018 (kind 4) / 0x20019, each with both
//     functors on its button;
//   - +0xce = !+0xce. Unwinding (funcinfo 0x679e08, 67 states) mirrored: the vector by
// the twin destructor 0x4143b0 (state 0), ~CPlayer (1), the empty string by
// ~string (2), ~CLock (3); per cell text the text _Tidy_free'd while built,
// its two temporaries while alive, ~string during SetCellText, _Tidy_free
// during its erase; the GetText temporaries likewise; the chat line's wide
// string by 0x409a50 (63) around its narrowed copy (64, 65); the empty
// string _Tidy_free'd during its final erase (66).

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "msvc6/wstring.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/framework/critical_section.h"
#include "registration.h"
#include "msvc6/string.h"
#include "game/ui/menu_dialogs_layout.h"
#include "watcom/value_vectors.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/crt_heap.cpp
std::uint32_t Crt_OperatorDelete(void* block);
// msvc6/string.cpp
// msvc6/wstring.cpp
void WString_Destroy(WString* self);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here.
// watcom/vectors_*.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here.
// framework/framework_helpers.cpp
// framework/framework_small.cpp
// framework/wide_strings.cpp
msvc6::String* WideToNarrowString(msvc6::String* result, const msvc6::WString* source);
// framework/win32_locks.cpp
// graphics/graphics_helpers.cpp
// net/lobby_group.cpp
// net/menu_shared_data.cpp
// net/net_player_setup.cpp
// net/net_player_setup_chat.cpp
// ui/ui_dialog_fonts.cpp
// ui/ui_dialog_setters.cpp
// ui/ui_list_selection.cpp
// ui/ui_list_view_lines.cpp

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uint32_t kNone = 0xffffffffu;
constexpr std::uint32_t kAnyRace = 0xffffffffu;
constexpr std::int32_t kMinLineHeight = 16;
constexpr std::uint32_t kSeparatorHeight = 4;

enum Column : std::uint32_t { kName = 0, kRaceColumn = 2, kColourColumn = 3, kPing = 4, kChat = 5, kReady = 6, kKick = 7, kSlot = 8 };
enum Kind : std::uint32_t { kFree = 0, kHuman = 1, kComputer = 2, kClosed = 4 };

constexpr std::uint32_t kTextPlayer = 0x900c1;  // raw-ok: text ids
constexpr std::uint32_t kTextComputer = 0x90053;  // raw-ok: a text id
constexpr std::uint32_t kTextFree = 0x90054;  // raw-ok: a text id
constexpr std::uint32_t kTextClosed = 0x90055;  // raw-ok: a text id
constexpr std::uint32_t kRaceTexts[] = {0x9002d, 0x9002e, 0x9002f, 0x90155};
constexpr std::uint32_t kTextRaceOther = 0x90030;  // raw-ok: a text id

constexpr std::uint32_t kColourImages = 0x2000d;
constexpr std::uint32_t kPingFrame = 0x2000e;
constexpr std::uint32_t kStateFrame = 0x2000f;
constexpr std::uint32_t kReadyImage = 0x20011;
constexpr std::uint32_t kNotReadyImage = 0x20012;
constexpr std::uint32_t kHumanImage = 0x20017;
constexpr std::uint32_t kOtherImage = 0x20013;
constexpr std::uint32_t kClosedImage = 0x20018;
constexpr std::uint32_t kOpenImage = 0x20019;

GameSettings& Settings() { return g_gameSettings.get(); }

void SetText(CGameLaunchDialog* self, std::uint32_t row, std::uint32_t column, const char* text) {
    const String cell = text != nullptr ? String(text) : String();
    self->player_list.SetCellText(row, column, &cell);
}

const char* GameText(CGameLaunchDialog* self, std::uint32_t id) {
    return self->graphics->TextAddress(id, kAnyRace);
}

// The original asks for the kind again before each comparison (0x48fd26,
// 0x49006d, 0x49019d, 0x4902f5).
void SetNameCell(CGameLaunchDialog* self, DirkPlayer& player, std::uint32_t row) {
    if (player.Type() == kHuman) {
        if (self->in_lobby != 0) {
            SetText(self, row, kName, GameText(self, kTextPlayer));
            return;
        }
        String name;
        player.Name(&name);
        if (name.len == 0) {
            SetText(self, row, kName, texts::kDPlaySync.c_str());
        } else {
            self->player_list.SetCellText(row, kName, &name);
        }
    } else if (player.Type() == kComputer) {
        SetText(self, row, kName, GameText(self, kTextComputer));
    } else if (player.Type() == kFree) {
        SetText(self, row, kName, GameText(self, kTextFree));
    } else if (player.Type() == kClosed) {
        SetText(self, row, kName, GameText(self, kTextClosed));
    } else {
        SetText(self, row, kName, texts::kInvalidPlayerType.c_str());
    }
}

void SetRaceCell(CGameLaunchDialog* self, DirkPlayer& player, std::uint32_t row) {
    std::uint32_t id = kTextRaceOther;
    for (std::uint32_t race = 0; race < 4; ++race) {
        if (player.Race() == race) {
            id = kRaceTexts[race];
            break;
        }
    }
    SetText(self, row, kRaceColumn, GameText(self, id));
}

void SetFunctors(CGameLaunchDialog* self, std::uint32_t row, std::uint32_t column) {
    self->player_list.GetCellImageButton(row, column)->press_functor = &self->hover_on_functor;
    self->player_list.GetCellImageButton(row, column)->state_functor = &self->hover_off_functor;
}

void SetOtherCells(CGameLaunchDialog* self, DirkPlayer& player, std::uint32_t row) {
    auto* list = &self->player_list;
    std::uint32_t colour = kNone;
    if (self->show_colour != 0) {
        colour = player.RequestedParty();
    }
    if (colour == kNone) {
        colour = player.Party();
    }
    if (colour != kNone) {
        list->GetCellImageButton(row, kColourColumn)->SetImages(kColourImages, colour * 2, colour * 2 + 1, kNone);
    }
    SetFunctors(self, row, kColourColumn);

    std::uint32_t frame;
    std::uint32_t value;
    if (player.Value58() == 0) {
        value = player.PingBars();
        frame = kPingFrame;
    } else {
        value = (player.Value58() & 1) != 0 ? 2u : 1u;
        frame = kStateFrame;
    }
    list->GetCellStaticFrame(row, static_cast<std::uint32_t>(kPing))->SetFrame(frame, value);

    msvc6::WString line;
    player.ChatLine(&line);
    String narrow;
    WideToNarrowString(&narrow, &line);
    list->SetCellText(row, static_cast<std::uint32_t>(kChat), &narrow);
    const auto chat = static_cast<std::uint32_t>(kChat);
    list->GetCellEdit(row, chat)->Element()->SetFlag1F(1);
    list->GetCellEdit(row, chat)->clear_on_delete = 1;
    const std::uint32_t local = Settings().LocalPlayerId();
    if (player.PlayerId() == local) {
        list->GetCellEdit(row, chat)->cursor_keys = 0;
        list->GetCellEdit(row, chat)->SetEnabled(1);
        if (self->hover == 0) {
            list->GetCell(row, chat)->SetFocus(nullptr);
        }
    } else {
        list->GetCellEdit(row, chat)->SetEnabled(0);
    }

    if (self->in_lobby != 0) {
        return;
    }
    list->SetCellImage(row, static_cast<std::uint32_t>(kReady),
                       (player.Flag54() & 0xff) != 0 ? kReadyImage : kNotReadyImage);
    SetFunctors(self, row, kReady);
    if ((Settings().IsHost() & 0xff) == 0) {
        return;
    }
    list->SetCellImage(row, static_cast<std::uint32_t>(kKick), player.Type() == kHuman ? kHumanImage : kOtherImage);
    SetFunctors(self, row, kKick);
    if (Settings().IsSavegame() != 0) {
        return;
    }
    list->SetCellImage(row, static_cast<std::uint32_t>(kSlot), player.Type() == kClosed ? kClosedImage : kOpenImage);
    SetFunctors(self, row, kSlot);
}

void RebuildRows(CGameLaunchDialog* self) {
    auto* list = &self->player_list;
    const std::int32_t wanted =
        static_cast<std::int32_t>(Settings().TeamCount() +
                                  Settings().PlayerCount() - 1);
    if (static_cast<std::int32_t>(list->GetLineCount()) == wanted) {
        return;
    }
    list->RemoveAllLines();
    std::uint32_t team = 0;
    for (std::int32_t i = 0;
         i < static_cast<std::int32_t>(Settings().PlayerCount()); ++i) {
        const DirkPlayer& player = *Settings().PlayerSetup(i);
        if (player.Party() != kNone && player.Party() != team) {
            list->AddLine(kSeparatorHeight, 1u);
            ++team;
        }
        std::int32_t height = self->Element()->GetLineHeight(1);
        if (height < kMinLineHeight) {
            height = kMinLineHeight;
        } else {
            height = self->Element()->GetLineHeight(1);
        }
        list->AddLine(height, 0u);
    }
}

void Fill(CGameLaunchDialog* self) {
    RebuildRows(self);
    std::uint32_t row = 0;
    std::uint32_t team = 0;
    for (std::int32_t slot = 0;
         slot < static_cast<std::int32_t>(Settings().PlayerCount());
         ++slot) {
        DirkPlayer player(*Settings().PlayerSetup(slot));
        if (player.Party() != kNone && player.Party() != team) {
            ++team;
            ++row;
        }
        SetNameCell(self, player, row);
        SetRaceCell(self, player, row);
        SetOtherCells(self, player, row);
        ++row;
    }
    self->show_colour = self->show_colour == 0 ? 1 : 0;
}

}  // namespace

S3RE_METHOD(0x0048fb30, CGameLaunchDialog::UpdatePlayerList);

// Purpose: Refreshes the game launch screen's player list: one row per
// player slot (grouped by team) with name or slot state, race, colour,
// connection quality, chat line and the host's buttons.
void CGameLaunchDialog::UpdatePlayerList() {
    const GameLock locked(shared->GetLock());
    if ((Settings().FirstSetupHasParty() & 0xff) != 0) {
        Fill(this);
    }
}

}  // namespace s3re::game
