// The lobby dialog's private chats (CLobbyDialog, Dirk\LobbyDialogs.cpp):
// up to three beside the chat room, each with a view and an edit line.

#include "game/ui/lobby_dialog_kit.h"
#include "registration.h"

#include <cstdint>
#include <string>

namespace s3re::game {

// Our replacement called here.
[[noreturn]] void Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);

using namespace ui;
using namespace ui::lobby_pages;

namespace {

constexpr int kSlots = 3;
constexpr std::int32_t kInvalidSenderLine = 1625;
constexpr std::int32_t kNoFreeSlotLine = 0x908;

CTextView& View(CLobbyDialog& dialog, int slot) {
    return slot == 0 ? dialog.private_view0 : slot == 1 ? dialog.private_view1 : dialog.private_view2;
}

}  // namespace

S3RE_METHOD(0x00444f50, CLobbyDialog::OnPrivateChatButton);
S3RE_METHOD(0x004453d0, CLobbyDialog::OnPrivateChatInvite);
S3RE_METHOD(0x00445700, CLobbyDialog::OnPrivateChatSend);
S3RE_METHOD(0x0044a590, CLobbyDialog::UpdatePrivateChatSlots);
S3RE_METHOD(0x0044aba0, CLobbyDialog::OpenPrivateChat);

// Purpose: The button for a private chat: invites the player selected in
// the chat room's list.
void CLobbyDialog::OnPrivateChatButton(ui::CScreenElement*) {
    std::uint32_t own;
    {
        const GameLock locked(shared->GetLock());
        own = shared->lobby_client->GetOwnPlayer().id;
    }
    if (selected == kNone) {
        ShowMessage(*this, texts::kLobbyPickChatPartner.c_str());
        return;
    }
    if (selected == own) {
        ShowMessage(*this, texts::kLobbyChatWithYourself.c_str(), kBoxCancel);
        return;
    }
    for (const std::uint32_t partner : slot_ids) {
        if (partner == selected) {
            return;
        }
    }
    // (The original asks whether the last place is taken, not whether it is
    // free: with a free one it doesn't invite.)
    if (slot_ids[kSlots - 1] != kNone) {
        const GameLock locked(shared->GetLock());
        const game::lobby::Player partner(selected);
        const game::lobby::Group room = shared->lobby_manager->GetStateGroup(0);
        shared->lobby_client->OpenPrivateChat(&room, &partner, 0);
        OpenPrivateChat(selected, 0);
    }
}

// Purpose: The blinking button of an invitation to a private chat: asks
// whether to accept it.
void CLobbyDialog::OnPrivateChatInvite(ui::CScreenElement*) {
    if (messages.length == 0) {
        return;
    }
    const std::uint32_t partner = messages[0].id;
    messages.RemoveAt(0);
    const std::string question =
        players.Nearest(PlayerIndex(*this, partner)).name + std::string(texts::kLobbyWantsToChat);
    const bool accepted = ShowMessage(*this, question, kBoxYesNo) == kAnswerYes;
    {
        const GameLock locked(shared->GetLock());
        const game::lobby::PrivateChat chat(partner);
        shared->lobby_client->AnswerPrivateChat(&chat, accepted ? 1 : 0);
    }
    if (accepted) {
        OpenPrivateChat(partner, 1);
    }
}

// Purpose: Shows a new private chat in a free place, with "waiting for the
// answer" when it was accepted (`waiting`).
void CLobbyDialog::OpenPrivateChat(std::uint32_t partner, std::uint32_t waiting) {
    for (int k = 0; k < kSlots; ++k) {
        if (slot_ids[k] == kNone) {
            slot_ids[k] = partner;
            const std::string text = waiting != 0 ? texts::kWaitingForAnswer.c_str() : "";
            View(*this, k).SetText(&text);
            slot_flags[k] = waiting == 0 ? 1 : 0;
            return;
        }
    }
    Win32_ThrowAssertmentFailed(texts::kNoFreePrivateChat, texts::kLobbyDialogsFile, kNoFreeSlotLine);
}

// Purpose: Sends the line typed in one of the private chats.
std::uint32_t CLobbyDialog::OnPrivateChatSend(ui::CScreenElement* sender) {
    int slot = 0;
    while (slot < kSlots && private_send_buttons[slot].Element() != sender) {
        ++slot;
    }
    if (slot == kSlots) {
        Win32_ThrowAssertmentFailed(texts::kInvalidSender, texts::kLobbyDialogsFile, kInvalidSenderLine);
    }
    const std::string text = TextOf(private_edits[slot]);
    const std::string empty;
    private_edits[slot].SetText(&empty);
    if (!text.empty()) {
        const GameLock locked(shared->GetLock());
        const game::lobby::PrivateChat chat(slot_ids[slot]);
        shared->lobby_client->SendPrivateChatMessage(&chat, &text);
    }
    return 0;
}

// Purpose: Closes up the places of the private chats that ended, and
// empties the view of one that was answered.
void CLobbyDialog::UpdatePrivateChatSlots() {
    for (int k = 0; k < kSlots; ++k) {
        const std::int32_t index = IndexIn(private_chats, game::lobby::PrivateChat(slot_ids[k]));
        if (index != -1) {
            if (private_chats[index].flag174 != 0 && slot_flags[k] != 0) {
                slot_flags[k] = 0;
                const std::string empty;
                View(*this, k).SetText(&empty);
            }
        } else if (k + 1 < kSlots) {
            slot_ids[k] = slot_ids[k + 1];
            const std::string text = View(*this, k + 1).GetText();
            View(*this, k).SetText(&text);
            const std::string typed = TextOf(private_edits[k + 1]);
            private_edits[k].SetText(&typed);
            slot_ids[k + 1] = kNone;
        }
    }
}

}  // namespace s3re::game
