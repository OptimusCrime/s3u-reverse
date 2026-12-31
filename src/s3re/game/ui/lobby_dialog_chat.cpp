// The lobby dialog's chat room (CLobbyDialog, Dirk\LobbyDialogs.cpp).

#include "game/ui/lobby_dialog_kit.h"
#include "game/ui/upper_case.h"
#include "registration.h"

#include <cstdint>
#include <string>

namespace s3re::game {

// Our replacement called here.
void CStaticText_SetText(ui::CStaticText* self, std::string text);  // ui/ui_static_text.cpp

using namespace ui;
using namespace ui::lobby_pages;

namespace {

constexpr std::uint32_t kTextChatRoom = 0x900f4;   // raw-ok: a text id
constexpr std::uint32_t kGreen = 0xff00;           // raw-ok: colours
constexpr std::uint32_t kBlueByteBlue = 0xff3300;  // raw-ok

// The chat commands that a player's name follows.
bool IsCommandForPlayer(const std::string& typed) {
    const auto startsWith = [&typed](const char* command, std::uint32_t length) {
        return UpperCase(typed.substr(0, length)) == command;
    };
    return startsWith(texts::kWhisperCommandSpace, 9) || startsWith(texts::kWCommand, 3) ||
           startsWith(texts::kMsgCommand, 5);
}

void FillPlayers(CLobbyDialog& dialog) {
    CListView& list = dialog.player_list;
    list.RemoveAllLines();
    std::uint32_t line = 0;
    for (const game::lobby::Player& player : dialog.players) {
        list.AddLine(kNone, 0);
        list.SetCellText(line, 0, &player.name);
        list.SetCellText(line, 1, &player.text1c);
        if ((player.unk50 & 1) != 0) {
            const std::uint32_t colour = player.text1c == texts::kBb.c_str() ? kBlueByteBlue : kGreen;
            list.SetCellTextColor(line, 0, colour);
            list.SetCellTextColor(line, 1, colour);
        }
        ++line;
    }
}

// Selects the player selected before and shows them at the same height.
void PlacePlayerSelection(CLobbyDialog& dialog, std::uint32_t selected, std::uint32_t firstShown,
                          std::uint32_t shownOffset) {
    CListView& list = dialog.player_list;
    const std::int32_t line = PlayerIndex(dialog, selected);
    const auto count = static_cast<std::int32_t>(dialog.players.length);
    const auto visible = static_cast<std::int32_t>(list.GetFullyVisibleLineCount());
    std::int32_t top = 0;
    if (count >= visible) {
        top = PlayerIndex(dialog, firstShown);
        if (top == -1) {
            top = std::max(line - static_cast<std::int32_t>(shownOffset), 0);
        }
        top = std::min(top, count - visible);
    }
    list.ScrollTo(static_cast<std::uint32_t>(top));
    list.SelectLine(static_cast<std::uint32_t>(line), 1);
}

void AppendMessage(CLobbyDialog& dialog, const game::lobby::ChatMessage& message) {
    std::string line;
    if (message.unk08 == 0) {  // from the server
        line = std::string(texts::kServerPrefix) + message.text;
    } else {
        const std::int32_t sender = PlayerIndex(dialog, message.unk08);
        if (sender < 0) {
            return;
        }
        const bool whispered = (message.unk1c & 1) != 0;
        line = dialog.players[sender].name + std::string(whispered ? texts::kWhispered : texts::kColonSpace) +
               message.text;
    }
    dialog.chat_view.AppendLine(&line, 1);
}

}  // namespace

S3RE_METHOD(0x00443de0, CLobbyDialog::OnSendChat);
S3RE_METHOD(0x004440d0, CLobbyDialog::OnChatPlayerCell);
S3RE_METHOD(0x004447a0, CLobbyDialog::OnChatPlayerSelected);
S3RE_METHOD(0x004449a0, CLobbyDialog::OnChatPlayerSelection);
S3RE_METHOD(0x00446270, CLobbyDialog::OnChatCommandButton);
S3RE_METHOD(0x00449b40, CLobbyDialog::Refresh);

// Purpose: Sends the typed line to the chat room.
void CLobbyDialog::OnSendChat(ui::CScreenElement*) {
    const GameLock locked(shared->GetLock());
    if (!shared->lobby_manager->GetStateGroup(0).IsJoined()) {
        return;
    }
    const std::string text = TextOf(chat_edit);
    if (!text.empty()) {
        shared->lobby_manager->SendGroupChat(&text);
    }
    const std::string empty;
    chat_edit.SetText(&empty);
}

// Purpose: A click on a player in the chat room's list: the name is
// appended to the chat line, after a whisper command ("/whisper ", "/w ",
// "/msg ") with a colon behind it.
std::uint32_t CLobbyDialog::OnChatPlayerCell(ui::CScreenElement*, std::uint32_t index) {
    if (index == kNone) {
        return index;
    }
    std::string text =
        TextOf(chat_edit) + std::string(texts::kSpace) + players.Nearest(static_cast<std::int32_t>(index)).name;
    if (IsCommandForPlayer(text)) {
        text = text + std::string(texts::kColonSpace);
    }
    chat_edit.SetText(&text);
    player_list.SelectLine(kNone, 1);
    return chat_edit.Element()->SetFocus(nullptr);
}

// Purpose: A double click on a player in the chat room's list: starts a
// whisper to them.
std::uint32_t CLobbyDialog::OnChatPlayerSelected(ui::CScreenElement*, std::uint32_t index) {
    if (index == kNone) {
        return index;
    }
    const std::string text = std::string(texts::kChatWhisper) + players.Nearest(static_cast<std::int32_t>(index)).name +
                             std::string(texts::kColon);
    chat_edit.SetText(&text);
    player_list.SelectLine(kNone, 1);
    return chat_edit.Element()->SetFocus(nullptr);
}

// Purpose: The chat room's player list was scrolled: keeps which player is
// at the top and how far below the selected one is, for Refresh.
void CLobbyDialog::OnChatPlayerSelection(ui::CScreenElement*, std::uint32_t top) {
    if (players.length == 0) {
        shown_offset = 0;
        first_shown = kNone;
        selected = kNone;
        return;
    }
    first_shown = players.Nearest(static_cast<std::int32_t>(top)).id;
    if (selected != kNone) {
        const std::int32_t line = PlayerIndex(*this, selected);
        shown_offset = line == -1 ? 0 : static_cast<std::uint32_t>(line) - top;
    }
}

// Purpose: The chat page's buttons for help, whisper and ignore: put the
// command into the chat line; help is sent at once.
std::uint32_t CLobbyDialog::OnChatCommandButton(ui::CScreenElement* sender) {
    std::string text;
    if (sender == help_button.Element()) {
        text = texts::kChatHelp;
    } else if (sender == whisper_button.Element()) {
        text = texts::kChatWhisper;
    } else if (sender == ignore_button.Element()) {
        text = texts::kChatIgnore;
    }
    chat_edit.SetText(&text);
    player_list.SelectLine(kNone, 1);
    chat_edit.Element()->SetFocus(nullptr);
    if (sender == help_button.Element()) {
        OnSendChat(Element());
    }
    return 0;
}

// Purpose: Shows what is new in the chat room: its title, players, games,
// private chats and messages.
void CLobbyDialog::Refresh(const game::lobby::ChatMessages& received) {
    // (Filling the list changes them.)
    const std::uint32_t oldSelected = selected;
    const std::uint32_t oldFirstShown = first_shown;
    const std::uint32_t oldShownOffset = shown_offset;
    LayoutChatZone();
    CStaticText_SetText(&title, std::string(TextOf(*this, kTextChatRoom)) + std::string(texts::kSpace) + group_name);
    FillPlayers(*this);
    PlacePlayerSelection(*this, oldSelected, oldFirstShown, oldShownOffset);
    FillGameList(&room_game_list);
    UpdatePrivateChatSlots();
    private_button.SetChecked(messages.length != 0 ? 1 : 0);
    for (const game::lobby::ChatMessage& message : received) {
        AppendMessage(*this, message);
    }
}

}  // namespace s3re::game
