// CLobbyManager's polling (Dirk\LobbyManager.cpp): Update (0x4532f0) takes
// the lobby client's news over, TakeStatusMessage (0x452510) its answers.

#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/ui/lobby_manager_layout.h"
#include "msvc6/string.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

using msvc6::String;
using ui::LobbyState;

namespace {

constexpr std::uint32_t kWelcomeTextId = 0x91;  // the next one for all languages but German
constexpr std::int32_t kLanguages = 7;

// What a status message is about.
constexpr std::uint32_t kGroupAnswered = 1;  // (value 0: refused)
constexpr std::uint32_t kGroupClosed = 2;
constexpr std::uint32_t kDisconnected = 6;

const String kNoText;

lobby::Group GroupWithId(std::uint32_t id) {
    lobby::Group group;
    group.id = id;
    return group;
}

}  // namespace

S3RE_METHOD(0x004524c0, CLobbyManager::RefreshGroupFromVector);
S3RE_METHOD(0x00452510, CLobbyManager::TakeStatusMessage);
S3RE_METHOD(0x004532f0, CLobbyManager::Update);

// Purpose: Brings one of the manager's groups up to date from the lobby
// client's list.
void CLobbyManager::RefreshGroupFromVector(lobby::Groups& groups, lobby::Group& group) {
    std::int32_t index = 0;
    if (group.IsValid() && groups.length != 0 && groups.Find(&group, watcom::FindMode::First, &index) != 0) {
        group = groups[index];
    }
}

// Asks for a text that isn't there yet; true when it arrived just now.
bool CLobbyManager::FetchText(std::uint32_t key) {
    if (texts.contains(key)) {
        return false;
    }
    Entry entry;
    if (!client->GetTextMessage(key, &entry.title, &entry.lines)) {
        return false;
    }
    texts.emplace(key, entry);
    return true;
}

// The lobby's welcome page: the text in the player's language.
void CLobbyManager::UpdateLobbyTexts() {
    if (!lobby_group.IsJoined()) {
        return;
    }
    if (selected_index == -1) {
        entries = lobby_group.text_ids;
        if (entries.length == 0) {
            return;
        }
        const std::int32_t wanted = FindEntry(kWelcomeTextId + (language != 0 ? 1 : 0));
        selected_index = wanted == -1 ? 0 : wanted;
        selection_changed = 1;
    }
    if (FetchText(entries.Nearest(selected_index))) {
        selection_changed = 1;
    }
}

// The info pages: joins the message themes in the player's language (or
// English), then follows the chosen theme's texts.
void CLobbyManager::UpdateMessageThemes(lobby::Groups& groups) {
    const char* const themes[kLanguages] = {
        texts::kMessageThemesGerman, texts::kMessageThemesEnglish, texts::kMessageThemesItalian,
        texts::kMessageThemesFrench, texts::kMessageThemesPolish,  texts::kMessageThemesSpanish,
        texts::kMessageThemesKorean,
    };
    RefreshGroupFromVector(groups, group824);
    RefreshGroupFromVector(groups, group940);
    if (group824.IsValid() && !group940.IsValid() && group824.groups.length != 0) {
        const auto wanted = static_cast<std::int32_t>(language);
        lobby::Group english;
        for (const lobby::Group& theme : group824.groups) {
            if (wanted >= 0 && wanted < kLanguages && theme.name.CompareText(themes[wanted]) == 0) {
                SwitchGroup(&theme, &group940, &kNoText);
            }
            if (theme.name.CompareText(texts::kMessageThemesEnglish) == 0) {
                english = theme;
            }
        }
        if (!group940.IsValid()) {
            SwitchGroup(&english, &group940, &kNoText);
        }
    }
    std::uint32_t key = selected_index != -1 ? entries.Nearest(selected_index) : 0;
    RefreshGroupFromVector(groups, group_a5c);
    entries = group_a5c.text_ids;
    if (selected_index != -1) {
        selected_index = FindEntry(key);
    } else if (entries.length != 0) {
        selected_index = static_cast<std::int32_t>(entries.length - 1);
        key = entries[selected_index];
        selection_changed = 1;
    }
    if (selected_index == -1 || !FetchText(key)) {
        return;
    }
    if (selected_key != -1) {
        selected_index = FindEntry(static_cast<std::uint32_t>(selected_key));
        selected_key = -1;
    }
    selection_changed = 1;
}

// Purpose: Every poll of the lobby: takes over the lobby client's groups
// for the current state, the texts asked for and the chat messages for the
// player's chat room (and the server's).
void CLobbyManager::Update() {
    lobby::Groups groups = client->GetGroups();
    const lobby::ChatMessages messages = client->TakeChatMessages();

    RefreshGroupFromVector(groups, lobby_group);
    switch (state) {
    case LobbyState::kLobby:
        UpdateLobbyTexts();
        break;
    case LobbyState::kZones:
        RefreshGroupFromVector(groups, group13c);
        RefreshGroupFromVector(groups, group258);
        break;
    case LobbyState::kChat:
        RefreshGroupFromVector(groups, chat_group);
        break;
    case LobbyState::kGameList:
        RefreshGroupFromVector(groups, group5ac);
        for (lobby::Group& option : zone_groups) {
            RefreshGroupFromVector(groups, option);
        }
        break;
    case LobbyState::kGame:
        RefreshGroupFromVector(groups, game_group);
        break;
    case LobbyState::kInfo:
        UpdateMessageThemes(groups);
        break;
    default:
        break;
    }

    for (const lobby::ChatMessage& message : messages) {
        const lobby::Group room = GroupWithId(message.unk04);
        if (chat_group.IsSame(&room) || message.unk08 == 0) {
            chat_messages.Append(message);
        }
    }
}

// Purpose: The lobby client's next status message, after the manager has
// followed it: a group that can't be joined is left, a closed chat room
// leads back to the zones, a lost connection out of the lobby.
bool CLobbyManager::TakeStatusMessage(lobby::StatusMessage* message) {
    if (!client->TakeStatusMessage(message)) {
        return false;
    }
    const lobby::Group none;
    const lobby::Group group = GroupWithId(message->GetId());
    if (message->GetKind() == kGroupAnswered && message->GetValue() == 0) {
        lobby::Group* const current = state == LobbyState::kChat   ? &chat_group
                                      : state == LobbyState::kGame ? &game_group
                                                                   : nullptr;
        if (current != nullptr && !current->IsValid()) {
            *current = group;
        } else {
            client->LeaveGroup(&group);
        }
    } else if (message->GetKind() == kGroupClosed && message->GetValue() != 0) {
        if (state == LobbyState::kChat && chat_group.IsSame(&group)) {
            chat_group.Clear();
            ChangeState(LobbyState::kZones, &none, &kNoText);
        }
    } else if (message->GetKind() == kDisconnected && message->GetValue() != 0) {
        ChangeState(LobbyState::kNone, &none, &kNoText);
    }
    return true;
}

}  // namespace s3re::game
