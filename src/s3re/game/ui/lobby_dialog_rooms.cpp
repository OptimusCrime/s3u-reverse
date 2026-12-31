// The lobby dialog's side menu, its page of zones and chat rooms and the
// info page's list and arrows (CLobbyDialog, Dirk\LobbyDialogs.cpp).

#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_dialog_kit.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "registration.h"

#include <cstdint>
#include <memory>
#include <string>

namespace s3re::game {

// Our replacement called here.
[[noreturn]] void Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);

using namespace ui;
using namespace ui::lobby_pages;

namespace {

constexpr std::uint32_t kLeaveState = 0xffffffffu;  // CLobbyManager::ChangeState: back
constexpr std::uint32_t kNoState = 0x400000;        // raw-ok: a state there isn't

constexpr std::uint32_t kGroupFlagPassword = 0x1000;

constexpr std::uint32_t kTextRoomFull = 0x90089;  // raw-ok: text ids
constexpr std::uint32_t kTextPassword = 0x90088;  // raw-ok
constexpr std::uint32_t kTextNoZone = 0x9008a;    // raw-ok
constexpr std::uint32_t kTextCantMove = 0x9008b;  // raw-ok
constexpr std::uint32_t kTextBusy = 0x900b3;      // raw-ok
constexpr std::uint32_t kPasswordBox = 7;         // ShowMessageBox3's buttons
constexpr std::uint32_t kCreateRoom = 2;          // RunModalDialog's result: create
constexpr std::uint32_t kCommandCreateGame = 12;  // PostCommand
constexpr std::int32_t kInvalidSenderLine = 1675;

void ChangeState(CLobbyDialog& dialog, std::uint32_t state) {
    const game::lobby::Group none;
    const std::string noPassword;
    dialog.shared->lobby_manager->ChangeState(state, &none, &noPassword);
}

}  // namespace

S3RE_METHOD(0x004424a0, CLobbyDialog::OnZoneButton);
S3RE_METHOD(0x004427e0, CLobbyDialog::OnLeaveButton);
S3RE_METHOD(0x00442a30, CLobbyDialog::OnRoomListCell);
S3RE_METHOD(0x00442c90, CLobbyDialog::JoinGroupAt);
S3RE_METHOD(0x00442fb0, CLobbyDialog::CreateGroup);
S3RE_METHOD(0x00443340, CLobbyDialog::ShowLobbyMessage);
S3RE_METHOD(0x00445d30, CLobbyDialog::OnGroupListCell);
S3RE_METHOD(0x00445f90, CLobbyDialog::OnMoveSelectionButton);
S3RE_METHOD(0x00447f00, CLobbyDialog::SetZone);

// Purpose: A button of the side menu: goes to its page.
void CLobbyDialog::OnZoneButton(ui::CScreenElement* button) {
    constexpr std::uint32_t kStates[] = {LobbyState::kLobby, LobbyState::kZones, LobbyState::kGameList,
                                         LobbyState::kInfo};
    std::uint32_t state = kNoState;
    for (int k = 0; k < 4; ++k) {
        if (button == zone_buttons[k].Element()) {
            state = kStates[k];
            break;
        }
    }
    const GameLock locked(shared->GetLock());
    ChangeState(*this, state);
    if (state == LobbyState::kGameList) {
        shared->lobby_manager->SetOptionMask(option_mask);
    }
}

// Purpose: The button that leaves the page: back to the one before.
void CLobbyDialog::OnLeaveButton(ui::CScreenElement*) {
    const GameLock locked(shared->GetLock());
    ChangeState(*this, kLeaveState);
}

// Purpose: A click in the list of zones: joins the zone, so that its chat
// rooms are listed.
void CLobbyDialog::OnRoomListCell(ui::CScreenElement*, std::uint32_t index) {
    if (index != kNone) {
        const GameLock locked(shared->GetLock());
        const game::lobby::Group zone = zones.ValueAt(static_cast<std::int32_t>(index));
        const std::string noPassword;
        shared->lobby_manager->JoinStateGroup(&zone, &noPassword);
    }
}

// Purpose: A click in the info page's list: shows that subject's texts.
void CLobbyDialog::OnGroupListCell(ui::CScreenElement*, std::uint32_t index) {
    if (index != kNone) {
        const GameLock locked(shared->GetLock());
        const game::lobby::Group subject = groups.ValueAt(static_cast<std::int32_t>(index));
        const std::string noPassword;
        shared->lobby_manager->JoinStateGroup(&subject, &noPassword);
    }
}

// Purpose: A click in the list of chat rooms: enters the room, after asking
// for its password if it has one.
std::uint32_t CLobbyDialog::JoinGroupAt(ui::CScreenElement*, std::uint32_t index) {
    if (index == kNone) {
        return 0;
    }
    const game::lobby::Group room = channels.ValueAt(static_cast<std::int32_t>(index));
    if ((room.settings80 & 1) != 0) {
        ShowMessage(*this, TextOf(*this, kTextRoomFull));
        return 0;
    }
    std::string password;
    if ((room.flags & kGroupFlagPassword) != 0) {
        const std::string question = TextOf(*this, kTextPassword);
        if (menu_thread->ShowMessageBox3(&question, &password, kPasswordBox) != kAnswerYes) {
            return 0;
        }
    }
    const GameLock locked(shared->GetLock());
    // (the list may have changed while the password was typed)
    const game::lobby::Group now = channels.ValueAt(static_cast<std::int32_t>(index));
    shared->lobby_manager->ChangeState(LobbyState::kChat, &now, &password);
    return 0;
}

// Purpose: The button for a new chat room: asks for its name, description
// and password, and opens it in the chosen zone.
void CLobbyDialog::CreateGroup(ui::CScreenElement*) {
    bool zoneChosen;
    {
        const GameLock locked(shared->GetLock());
        zoneChosen = shared->lobby_manager->GetStateGroup(2).id != 0;
    }
    if (!zoneChosen) {
        ShowMessage(*this, TextOf(*this, kTextNoZone));
        return;
    }
    const std::unique_ptr<ui::CDialog> owned(new CCreateGroupDialog(graphics, menu_thread));
    auto* const dialog = static_cast<CCreateGroupDialog*>(owned.get());
    if (menu_thread->RunModalDialog(dialog) == kCreateRoom) {
        std::string name;
        std::string description;
        std::string password;
        dialog->GetTexts(&name, &description, &password);
        const GameLock locked(shared->GetLock());
        shared->lobby_manager->CreateChatGroup(&name, &description, &password);
    }
}

// Purpose: The button for a new game: goes to the game setup, unless the
// menu is still busy with another game.
void CLobbyDialog::ShowLobbyMessage(ui::CScreenElement*) {
    const GameLock locked(shared->GetLock());
    CLobbyManager* const manager = shared->lobby_manager;
    if (manager->state == LobbyState::kChat && !manager->GetStateGroup(0).IsJoined()) {
        return;
    }
    if (shared->busy == 0) {
        Element()->PostCommand(kCommandCreateGame, 0);
    } else {
        ShowMessage(*this, TextOf(*this, kTextBusy));
    }
}

// Purpose: The info page's arrows: to the previous, next or last text.
void CLobbyDialog::OnMoveSelectionButton(ui::CScreenElement* sender) {
    const std::uint32_t direction = sender == previous_button.Element() ? 1u
                                    : sender == next_button.Element()   ? 2u
                                    : sender == last_button.Element()   ? 4u
                                                                        : 0u;
    if (direction == 0) {
        Win32_ThrowAssertmentFailed(texts::kInvalidSender, texts::kLobbyDialogsFile, kInvalidSenderLine);
    }
    if ((selection_position & direction) != 0) {
        const GameLock locked(shared->GetLock());
        shared->lobby_manager->MoveSelection(direction);
    } else {
        ShowMessage(*this, TextOf(*this, kTextCantMove));
    }
}

// Purpose: Shows the page of the lobby's state and presses its button in
// the side menu.
void CLobbyDialog::SetZone(std::uint32_t state) {
    const auto chatShown = [this] {
        ui::CScreenElement* const page = chat_page.Element();
        return children.Contains(page);
    };
    const bool wasInChat = chatShown();
    const auto show = [this](ui::CScreenGroup& page, bool shown) { ShowChild(shown ? 1u : 0u, page.Element()); };
    show(menu_page, true);
    show(status_page, state == LobbyState::kLobby);
    show(room_page, state == LobbyState::kZones);
    show(chat_page, state == LobbyState::kChat);
    show(game_page, state == LobbyState::kGameList);
    show(private_page, state == LobbyState::kInfo);
    if (state != LobbyState::kChat) {
        chat_view.Clear();
        const std::string empty;
        chat_edit.SetText(&empty);
    }
    const auto press = [](CImageButton& button, bool pressed) {
        constexpr std::uint32_t kImages = 0x2002b;  // raw-ok: a picture's id
        button.SetImages(kImages, pressed ? 1u : 0u, 1u, 0xffffffffu);
    };
    press(zone_buttons[0], state == LobbyState::kLobby);
    press(zone_buttons[2], state == LobbyState::kGameList);
    press(zone_buttons[3], state == LobbyState::kInfo);
    press(zone_buttons[1], state == LobbyState::kZones || state == LobbyState::kChat);
    if (!wasInChat && chatShown()) {
        chat_edit.Element()->SetFocus(nullptr);
    }
}

}  // namespace s3re::game
