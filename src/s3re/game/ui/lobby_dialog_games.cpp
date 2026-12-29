// The lobby dialog's lists of games (CLobbyDialog, Dirk\LobbyDialogs.cpp):
// the page with all games of the chosen options and the chat room's list.

#include "game/net/lobby_message_classes.h"
#include "game/ui/lobby_dialog_kit.h"
#include "msvc6/format.h"
#include "registration.h"

#include <algorithm>
#include <cstdint>

namespace s3re::game {

// Our replacement called here.
msvc6::String* CLMGameDescription_GetName(framework::CLMGeneric* self, msvc6::String* result);  // 0x450590

using namespace ui;
using namespace ui::lobby_pages;
using msvc6::String;

namespace {

constexpr std::uint32_t kTextNoGames = 0x9016d;       // raw-ok: text ids
constexpr std::uint32_t kTextNoGamesJoined = 0x9001f;  // raw-ok
constexpr std::uint32_t kTextAmazons = 0x9016b;       // raw-ok; behind the name of an Amazons game
constexpr std::uint32_t kTextNeedsAmazons = 0x9015d;  // raw-ok
constexpr std::uint32_t kTextGameFull = 0x900a6;      // raw-ok (probably)
constexpr std::uint32_t kTextNeedsPlayerId = 0x90139;  // raw-ok
constexpr std::uint32_t kTextBusy = 0x900b3;          // raw-ok
constexpr std::uint32_t kTextWrongVersion = 0x9001a;  // raw-ok

constexpr std::uint32_t kRed = 0xff;
constexpr std::uint32_t kAmazonsGame = 1;  // bit 0 of a game's flags
constexpr std::uint32_t kLeague = 1;       // GroupRecord::league
constexpr std::uint32_t kClanLeague = 2;
constexpr std::uint32_t kCdNormal = 15;  // PromptForCD's kinds
constexpr std::uint32_t kCdAmazons = 16;
constexpr std::uint32_t kCommandJoined = 9;  // PostCommand

constexpr int kOptions = 9;
constexpr std::uint32_t kAllOptions = 0x1ff;

bool SameVersion(const game::lobby::GroupRecord& game) {
    return game.build[0] == g_buildInfo[0] && game.build[1] == g_buildInfo[1];
}

const char* CharsOf(const String& text) { return text.ptr != nullptr ? text.ptr : ""; }

void SetCell(CListView& list, std::uint32_t line, std::uint32_t column, const String& text) {
    list.SetCellText(line, column, &text);
}

void AddGame(CLobbyDialog& dialog, CListView& list, std::uint32_t line, game::lobby::Group& game) {
    game::lobby::CLMGameDescription description(game.user_data.GetData(), game.user_data.Size());
    list.AddLine(kNone, 0);
    char buffer[1024];
    if (!SameVersion(game.entry)) {
        const auto version = static_cast<std::int32_t>(game.entry.version);
        msvc6::Sprintf(buffer, texts::kNameAndVersion.c_str(), CharsOf(game.name), version / 100, version % 100);
    } else if ((game.entry.flags & kAmazonsGame) != 0) {
        msvc6::Sprintf(buffer, texts::kTwoStrings.c_str(), CharsOf(game.name), TextOf(dialog, kTextAmazons));
    } else {
        msvc6::Sprintf(buffer, texts::kPercentS.c_str(), CharsOf(game.name));
    }
    SetCell(list, line, 0, buffer);
    String map;
    CLMGameDescription_GetName(&description, &map);
    SetCell(list, line, 1, map);
    msvc6::Sprintf(buffer, texts::kIntFormat.c_str(), description.FirstDword());  // the number of teams
    SetCell(list, line, 2, buffer);
    msvc6::Sprintf(buffer, texts::kIntSlashInt.c_str(), game.GetPlayerCount(), game.max_players);
    SetCell(list, line, 3, buffer);
    switch (game.entry.league) {
    case 0: SetCell(list, line, 4, texts::kEmpty.c_str()); break;
    case kLeague: SetCell(list, line, 4, texts::kLeague.c_str()); break;
    case kClanLeague: SetCell(list, line, 4, texts::kClanLeague.c_str()); break;
    default: break;
    }
    if ((game.settings80 & 1) != 0) {
        list.SetCellTextColor(line, 3, kRed);
    }
}

// Why the player can't join the game (a text id), 0: they can.
std::uint32_t ReasonNotToJoin(CLobbyDialog& dialog, const game::lobby::Group& game, bool busy) {
    if (!SameVersion(game.entry)) {
        return kTextWrongVersion;
    }
    if ((game.entry.flags & kAmazonsGame) != 0 && (g_config.get().HasAmazons() & 0xff) == 0) {
        return kTextNeedsAmazons;
    }
    if ((game.settings80 & 1) != 0) {
        return kTextGameFull;
    }
    if (game.entry.league == kClanLeague && dialog.shared->lobby_client->GetOwnPlayer().clan == 0) {
        return kTextNeedsPlayerId;
    }
    return busy ? kTextBusy : 0;
}

}  // namespace

S3RE_METHOD(0x004435f0, CLobbyDialog::OnJoinGame);
S3RE_METHOD(0x00444b40, CLobbyDialog::OnOptionBox);
S3RE_METHOD(0x0044aeb0, CLobbyDialog::FillGameList);

// Purpose: Fills a list of games: name, map, teams, players and league;
// keeps the place it is scrolled to.
void CLobbyDialog::FillGameList(ui::CListView* list) {
    const auto oldTop = static_cast<std::int32_t>(list->scroll_bar.GetPosition());
    list->RemoveAllLines();
    if (games.length == 0) {
        const bool joined = shared->lobby_manager->GetStateGroup(0).IsJoined();
        list->AddLine(kNone, 0);
        SetCell(*list, 0, 0, TextOf(*this, joined ? kTextNoGamesJoined : kTextNoGames));
    } else {
        std::uint32_t line = 0;
        for (game::lobby::Group& game : games) {
            AddGame(*this, *list, line++, game);
        }
    }
    const auto lastTop = static_cast<std::int32_t>(list->GetLineCount()) -
                         static_cast<std::int32_t>(list->GetFullyVisibleLineCount());
    list->ScrollTo(static_cast<std::uint32_t>(std::max(std::min(oldTop, lastTop), 0)));
}

// Purpose: A click on a game in one of the lists: joins it, or says why
// not; asks for the CD first.
void CLobbyDialog::OnJoinGame(ui::CScreenElement*, std::uint32_t index) {
    if (index == kNone || games.length == 0) {
        return;
    }
    game::lobby::Group game;
    bool busy;
    {
        const GameLock locked(shared->GetLock());
        game = games.Nearest(static_cast<std::int32_t>(index));
        busy = shared->busy != 0;
    }
    if (const std::uint32_t reason = ReasonNotToJoin(*this, game, busy); reason != 0) {
        ShowMessage(*this, TextOf(*this, reason));
        return;
    }
    String cd;
    menu_thread->PromptForCD(&cd, (game.entry.flags & kAmazonsGame) != 0 ? kCdAmazons : kCdNormal, 1);
    if (cd.CompareText(texts::kEmpty) != 0) {
        const String noPassword;
        shared->RequestJoinLobbyGame(&game, &noPassword);
        Element()->PostCommand(kCommandJoined, 0);
    }
}

// Purpose: The game page's options (which games are listed), with the
// buttons that set all or none.
void CLobbyDialog::OnOptionBox(ui::CScreenElement* element) {
    const auto checkAll = [this](bool checked) {
        option_mask = checked ? kAllOptions : 0;
        for (auto& box : filter_buttons) {
            box.SetChecked(checked ? 1 : 0);
        }
    };
    if (element == none_button.Element()) {
        checkAll(false);
    } else if (element == all_button.Element()) {
        checkAll(true);
    } else {
        for (int k = 0; k < kOptions; ++k) {
            if (element == filter_buttons[k].Element()) {
                const std::uint32_t option = 1u << k;
                option_mask = filter_buttons[k].IsChecked() != 0 ? option_mask | option : option_mask & ~option;
                break;
            }
        }
    }
    const GameLock locked(shared->GetLock());
    shared->lobby_manager->SetOptionMask(option_mask);
    g_config.get().SetLobbyValue68(option_mask);
}

}  // namespace s3re::game
