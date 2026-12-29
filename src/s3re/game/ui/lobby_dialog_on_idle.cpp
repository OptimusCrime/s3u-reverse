// CLobbyDialog::OnIdle (0x4465e0, Dirk\LobbyDialogs.cpp): the lobby dialog's
// work while it is open: takes what the lobby manager collected and shows it
// on the page of the lobby's state.

#include "game/debug_log.h"
#include "game/framework/app_thread.h"
#include "game/net/ftp_thread_layout.h"
#include "game/ui/lobby_dialog_kit.h"
#include "msvc6/format.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

// Our replacement called here.
void CStaticText_SetText(ui::CStaticText* self, msvc6::String text);  // ui/ui_static_text.cpp

using namespace ui;
using namespace ui::lobby_pages;
using msvc6::String;

namespace {

// What GetStateGroup returns.
constexpr std::uint32_t kGroupMain = 0;
constexpr std::uint32_t kGroupFirst = 1;
constexpr std::uint32_t kGroupSecond = 2;

constexpr std::uint32_t kTextNoSubject = 0x90059;  // raw-ok: text ids
constexpr std::uint32_t kTextLoading = 0x9005a;    // raw-ok
constexpr std::uint32_t kTextEmpty = 0x9005b;      // raw-ok
constexpr std::uint32_t kTextPosition1 = 0x9005c;  // raw-ok
constexpr std::uint32_t kTextPosition2 = 0x9005d;  // raw-ok
constexpr std::uint32_t kTextPosition3 = 0x9005e;  // raw-ok
constexpr std::uint32_t kRed = 0xff;

// What the dialog takes from the lobby manager for one refresh.
struct News {
    std::uint32_t error = 0;
    std::uint32_t state = 0;
    game::lobby::ChatMessages messages;
    game::lobby::Group zone;  // the chosen one
    String title;             // the selected text
    game::lobby::TextVector lines;
    bool textReceived = false;
    bool textChanged = false;
    std::uint32_t textIndex = 0;
    std::uint32_t textCount = 0;
    std::uint32_t serverNumbers[6]{};
    game::lobby::ImageDescription banner{};
    bool subjectChosen = false;
};

void TakeText(CLobbyManager& manager, News& news) {
    news.textChanged = manager.TakeSelectionChanged();
    news.textReceived = manager.FindSelectedEntry();
    news.title = manager.GetSelectedText();
    news.lines = manager.GetSelectedStrings();
}

void TakeNews(CLobbyDialog& dialog, News& news) {
    CLobbyManager& manager = *dialog.shared->lobby_manager;
    news.error = manager.suspended;
    news.state = manager.state;
    switch (news.state) {
    case LobbyState::kLobby: {
        TakeText(manager, news);
        game::lobby::Group group = manager.GetStateGroup(kGroupMain);
        group.GetServerNumbers(news.serverNumbers);
        if (group.images.length != 0) {
            news.banner = group.images[group.images.length - 1];
        }
        break;
    }
    case LobbyState::kZones:
        news.zone = manager.GetStateGroup(kGroupSecond);
        dialog.zones = manager.GetStateGroup(kGroupFirst).groups;
        dialog.channels = news.zone.groups;
        break;
    case LobbyState::kChat: {
        news.messages = manager.TakeChatMessages();
        const game::lobby::Group room = manager.GetStateGroup(kGroupMain);
        dialog.players = room.players;
        dialog.games = room.groups;
        dialog.group_name = room.name;
        dialog.private_chats = dialog.shared->lobby_client->GetPrivateChats();
        break;
    }
    case LobbyState::kGameList:
        dialog.games = manager.MergeGroupLists();
        break;
    case LobbyState::kInfo:
        dialog.groups = manager.GetStateGroup(kGroupFirst).groups;
        news.subjectChosen = manager.GetStateGroup(kGroupSecond).IsValid();
        TakeText(manager, news);
        dialog.selection_position = manager.GetSelectionPosition();
        manager.GetSelection(&news.textIndex, &news.textCount);
        break;
    default:
        break;
    }
}

// ---- The welcome page -------------------------------------------------------

const char* CharsOf(const String& text) { return text.ptr != nullptr ? text.ptr : ""; }

void ShowLines(CTextView& view, const game::lobby::TextVector& lines) {
    for (const String& line : lines) {
        view.AppendLine(&line, 1);
    }
    view.ScrollTo(0);
}

void ShowServerNumbers(CLobbyDialog& dialog, const std::uint32_t (&numbers)[6]) {
    struct Cell {
        std::uint32_t line;
        std::uint32_t column;
    };
    constexpr Cell kCells[6] = {{2, 2}, {4, 2}, {5, 2}, {2, 1}, {4, 1}, {5, 1}};
    for (int k = 0; k < 6; ++k) {
        char buffer[32];
        if (numbers[0] != 0) {
            msvc6::Sprintf(buffer, texts::kIntFormat.c_str(), numbers[k]);
        } else {
            msvc6::Sprintf(buffer, texts::kDash.c_str());
        }
        const String text = buffer;
        dialog.server_list.SetCellText(kCells[k].line, kCells[k].column, &text);
    }
}

// Starts fetching the server's banner when it isn't the one shown.
void DownloadBanner(CLobbyDialog& dialog, const game::lobby::ImageDescription& banner) {
    game::lobby::ImageDescription& shown = dialog.banner_image;
    if (banner.id == 0 || (banner.id == shown.id && banner.second == shown.second)) {
        return;
    }
    DebugLog(texts::kLobbyBannerLog, banner.id, banner.second, CharsOf(banner.name), shown.id, shown.second,
             CharsOf(shown.name));
    if (dialog.download == nullptr) {
        dialog.download = new menus::CFTPThread(&banner.name, 0, 1);
        dialog.download->Start(framework::AppThread());
        shown = banner;
    }
}

// The server's numbers, its message of the day and its banner. (0x448d20)
void ShowWelcomePage(CLobbyDialog& dialog, News& news) {
    ShowServerNumbers(dialog, news.serverNumbers);
    CTextView& view = dialog.message_view;
    if (!news.textReceived) {
        view.Clear();
        const String loading = texts::kLoadingMessage.c_str();
        view.AppendLine(&loading, 1);
    } else if (news.textChanged) {
        view.Clear();
        if (news.title.len == 0 && news.lines.length == 0) {
            news.lines.Append(texts::kNoMessageOfTheDay.c_str());
        } else {
            news.lines.InsertAt(0, news.title);
            news.lines.InsertAt(1, String());
        }
        ShowLines(view, news.lines);
    }
    DownloadBanner(dialog, news.banner);
}

// ---- The zones and their chat rooms -------------------------------------------

void ShowZonesPage(CLobbyDialog& dialog, const game::lobby::Group& chosen) {
    CListView& zones = dialog.zone_list;
    zones.RemoveAllLines();
    std::uint32_t line = 0;
    for (const game::lobby::Group& zone : dialog.zones) {
        zones.AddLine(kNone, 0);
        zones.SetCellText(line, 0, &zone.name);
        zones.SetCellText(line, 1, &zone.description);
        ++line;
    }
    zones.SelectLine(static_cast<std::uint32_t>(IndexIn(dialog.zones, chosen)), 1);

    CListView& rooms = dialog.channel_list;
    rooms.RemoveAllLines();
    line = 0;
    for (game::lobby::Group& room : dialog.channels) {
        char buffer[32];
        msvc6::Sprintf(buffer, texts::kIntFormat.c_str(), room.GetPlayerCount());
        const String players = buffer;
        rooms.AddLine(kNone, 0);
        rooms.SetCellText(line, 0, &room.name);
        rooms.SetCellText(line, 1, &players);
        rooms.SetCellText(line, 2, &room.description);
        if ((room.settings80 & 1) != 0) {
            for (std::uint32_t column = 0; column < 3; ++column) {
                rooms.SetCellTextColor(line, column, kRed);
            }
        }
        ++line;
    }
    rooms.SelectLine(kNone, 1);
}

// ---- The info page --------------------------------------------------------------

// The subjects' names; the one selected stays so.
void FillSubjects(CListBox& list, const game::lobby::Groups& subjects) {
    String selected;
    if (list.GetSelection() != kNone) {
        selected = *list.GetItems()->At(list.GetSelection());
    }
    list.Clear();
    std::uint32_t line = 0;
    std::uint32_t selectedLine = kNone;
    for (const game::lobby::Group& subject : subjects) {
        list.AddItem(&subject.name, 0);
        if (selectedLine == kNone && subject.name == selected) {
            selectedLine = line;
        }
        ++line;
    }
    list.SetSelection(selectedLine, 1);
}

void ShowInfoPage(CLobbyDialog& dialog, News& news) {
    FillSubjects(dialog.group_list, dialog.groups);
    CTextView& view = dialog.info_view;
    const auto setCaption = [&dialog](const char* text) { CStaticText_SetText(&dialog.info_caption, String(text)); };
    if (!news.subjectChosen || !news.textReceived) {
        view.Clear();
        setCaption(TextOf(dialog, news.subjectChosen ? kTextLoading : kTextNoSubject));
        return;
    }
    if (!news.textChanged) {
        return;
    }
    view.Clear();
    if (news.title.len == 0 && news.lines.length == 0) {
        setCaption(TextOf(dialog, kTextEmpty));
    } else {
        char caption[1024];
        msvc6::Sprintf(caption, texts::kDownloadProgressFormat.c_str(), TextOf(dialog, kTextPosition1),
                       news.textIndex + 1, TextOf(dialog, kTextPosition2), news.textCount,
                       TextOf(dialog, kTextPosition3));
        setCaption(caption);
        news.lines.InsertAt(0, news.title);
        news.lines.InsertAt(1, String());
    }
    ShowLines(view, news.lines);
}

}  // namespace

S3RE_METHOD(0x004465e0, CLobbyDialog::OnIdle);

// Purpose: Keeps the lobby dialog up to date while it is open: takes what
// the lobby manager collected (server info, zones and rooms, chat messages
// and players, games, info texts), reports a lobby error, and refreshes the
// page of the current lobby state.
std::uint32_t CLobbyDialog::OnIdle(ui::CScreenElement*) {
    News news;
    {
        const GameLock locked(shared->GetLock());
        shared->lobby_manager->Update();
        TakeNews(*this, news);
    }
    if (news.error != 0) {
        char buffer[64];
        msvc6::Sprintf(buffer, texts::kLobbyErrorFormat.c_str(), news.error);
        ShowMessage(*this, buffer);
        const GameLock locked(shared->GetLock());
        shared->lobby_manager->ClearSuspended();
    }
    SetZone(news.state);
    if ((ProcessStatusMessages() & 0xff) == 0) {  // the lobby was left
        return 0;
    }
    CloseDownloadDialog();
    switch (news.state) {
    case LobbyState::kLobby: ShowWelcomePage(*this, news); break;
    case LobbyState::kZones: ShowZonesPage(*this, news.zone); break;
    case LobbyState::kChat: Refresh(news.messages); break;
    case LobbyState::kGameList: FillGameList(&game_list); break;
    case LobbyState::kInfo: ShowInfoPage(*this, news); break;
    default: break;
    }
    Element()->Invalidate();
    return 0;
}

}  // namespace s3re::game
