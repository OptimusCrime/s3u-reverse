// Menus::priv::CLobbyManager (Dirk\LobbyManager.cpp): the state of the
// lobby screens. In each state the player is in some of the lobby server's
// groups (LobbyClient::CGroup); entering a state joins them and leaving it
// leaves them. What arrives from the server is taken over by Update
// (lobby_manager_update.cpp), once a poll.

#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/lobby_manager_layout.h"
#include "registration.h"

#include <cstdint>
#include <string>

namespace s3re::game {

// Our replacement called here.
[[noreturn]] void Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);

using ui::LobbyState;

namespace {

// The server's groups with a fixed id. (The options' ids: kFirstOption.)
constexpr std::uint32_t kLobbyGroupId = 1;
constexpr std::uint32_t kZonesGroupId = 2;
constexpr std::uint32_t kGameListGroupId = 3;
constexpr std::uint32_t kInfoGroupId = 4;
constexpr std::uint32_t kPrivateRoomsGroupId = 5;

constexpr std::uint32_t kFirstOption = 30;  // bit k of the option mask: group 30 + k
constexpr int kOptionBits = 9;

constexpr std::uint32_t kGroupFlagLinked = 0x400;  // a game's flags
constexpr std::uint32_t kGroupFlagReady = 0x1000;

constexpr std::uint32_t kPreviousState = 0xffffffffu;  // EnterState: back from the current one

// The connection's timeout (ms) before and in a game.
constexpr std::uint32_t kLobbyTimeout = 60000;
constexpr std::uint32_t kGameTimeout = 600000;

// UpdateGroup: which fields are sent.
constexpr std::uint32_t kUpdateFlags = 12;
constexpr std::uint32_t kUpdateFlagsAndData = 0x50;

// CreateGameGroup's flags.
constexpr std::uint32_t kFlagsOpenRoom = 0x300073;      // raw-ok: flag bits, not an offset
constexpr std::uint32_t kFlagsPasswordRoom = 0x301073;  // raw-ok: flag bits
constexpr std::uint32_t kFlagsGame = 0x840401;          // raw-ok: flag bits
constexpr std::uint32_t kAnyPlayers = 0xffffffffu;

// The lines of the ASSERTs.
constexpr std::int32_t kEnterStateLine = 181;
constexpr std::int32_t kJoinStateGroupLine = 0x161;
constexpr std::int32_t kHostGameLine = 740;
constexpr std::int32_t kInvalidDirectionLine = 0x3b8;

const std::string kNoText;

// A group known by its id only, as the server is asked for it.
lobby::Group GroupWithId(std::uint32_t id) {
    lobby::Group group;
    group.id = id;
    return group;
}

}  // namespace

S3RE_METHOD(0x004506c0, CLobbyManager::CLobbyManager);
S3RE_METHOD(0x00450c10, CLobbyManager::~CLobbyManager);
S3RE_METHOD(0x00450e60, CLobbyManager::Start);
S3RE_METHOD(0x00451110, CLobbyManager::ClearSuspended);
S3RE_METHOD(0x00451120, CLobbyManager::SetGroup);
S3RE_METHOD(0x00451160, CLobbyManager::EnterState);
S3RE_METHOD(0x00451eb0, CLobbyManager::ReleaseGroup);
S3RE_METHOD(0x00451ee0, CLobbyManager::LeaveState);
S3RE_METHOD(0x004520e0, CLobbyManager::ChangeState);
S3RE_METHOD(0x00452120, CLobbyManager::SwitchGroup);
S3RE_METHOD(0x00452160, CLobbyManager::JoinStateGroup);
S3RE_METHOD(0x00452390, CLobbyManager::GetStateGroup);
S3RE_METHOD(0x00454140, CLobbyManager::SendGroupChat);
S3RE_METHOD(0x00454170, CLobbyManager::TakeChatMessages);
S3RE_METHOD(0x004542c0, CLobbyManager::CreateChatGroup);
S3RE_METHOD(0x00454780, CLobbyManager::HostGame);
S3RE_METHOD(0x00454c20, CLobbyManager::UnlinkGameGroups);
S3RE_METHOD(0x00454d80, CLobbyManager::SendGameStatus);
S3RE_METHOD(0x00454db0, CLobbyManager::UpdateGameGroup);
S3RE_METHOD(0x00455280, CLobbyManager::CanToggleGameFlag);
S3RE_METHOD(0x004552c0, CLobbyManager::CanStartGame);
S3RE_METHOD(0x00455340, CLobbyManager::StartGame);
S3RE_METHOD(0x004564a0, CLobbyManager::SetOption);
S3RE_METHOD(0x00457030, CLobbyManager::SetOptionMask);
S3RE_METHOD(0x004570f0, CLobbyManager::MergeGroupLists);
S3RE_METHOD(0x00457330, CLobbyManager::MoveSelection);
S3RE_METHOD(0x00457570, CLobbyManager::GetSelectionPosition);
S3RE_METHOD(0x004575f0, CLobbyManager::GetSelectedText);
S3RE_METHOD(0x00457790, CLobbyManager::GetSelectedStrings);
S3RE_METHOD(0x00457930, CLobbyManager::TakeSelectionChanged);
S3RE_METHOD(0x00457940, CLobbyManager::FindSelectedEntry);
S3RE_METHOD(0x004579f0, CLobbyManager::GetSelection);

// Purpose: Builds the lobby manager, in no state and no group.
CLobbyManager::CLobbyManager(lobby::LobbyClient* client_) : client(client_), lobby_group(GroupWithId(kLobbyGroupId)) {}

// Purpose: Destructor of the lobby manager.
CLobbyManager::~CLobbyManager() noexcept(false) = default;

// ---- States and their groups ----------------------------------------------

// Purpose: Starts the lobby for a player: joins the lobby's own group,
// unless the lobby is only shown again (`offline`).
void CLobbyManager::Start(const std::string* playerName, std::uint32_t value, bool offline) {
    player_name = *playerName;
    language = value;
    if (offline) {
        state = LobbyState::kLobby;
        return;
    }
    const lobby::Group none;
    ChangeState(LobbyState::kLobby, &none, &kNoText);
}

// Purpose: Lets the lobby manager change states again after an error.
void CLobbyManager::ClearSuspended() { suspended = 0; }

// Purpose: Makes a group the manager's (as `group`) and joins it.
void CLobbyManager::SetGroup(lobby::Group* group, const lobby::Group* newGroup, const std::string* password) {
    if (!group->IsSame(newGroup)) {
        *group = *newGroup;
    }
    if (group->IsValid()) {
        client->JoinGroup(group, password);
    }
}

// Purpose: Leaves one of the manager's groups.
void CLobbyManager::ReleaseGroup(lobby::Group* group) {
    if (group->IsValid()) {
        client->LeaveGroup(group);
    }
    group->Clear();
}

// Purpose: Leaves one of the manager's groups for another one.
void CLobbyManager::SwitchGroup(const lobby::Group* newGroup, lobby::Group* group, const std::string* password) {
    if (!group->IsSame(newGroup)) {
        ReleaseGroup(group);
        SetGroup(group, newGroup, password);
    }
}

void CLobbyManager::ResetSelection() {
    selected_index = -1;
    selected_key = -1;
    selection_changed = 1;
}

// Purpose: Goes from the lobby's current state to another one.
void CLobbyManager::ChangeState(std::uint32_t newState, const lobby::Group* group, const std::string* password) {
    if (suspended != 0 || newState == state) {
        return;
    }
    LeaveState(state);
    EnterState(newState, group, password);
}

// Purpose: Enters a state of the lobby: joins its groups. `group` is the
// chat room or game to go to, with its password.
void CLobbyManager::EnterState(std::uint32_t newState, const lobby::Group* group, const std::string* password) {
    if (newState != kPreviousState) {
        state = newState;
    } else {
        switch (state) {
        case LobbyState::kNone:
        case LobbyState::kLobby: state = LobbyState::kNone; break;
        case LobbyState::kZones:
        case LobbyState::kGameList:
        case LobbyState::kInfo: state = LobbyState::kLobby; break;
        case LobbyState::kChat: state = LobbyState::kZones; break;
        case LobbyState::kGame: state = start_mode; break;
        default: Win32_ThrowAssertmentFailed(texts::kInvalidZone, texts::kLobbyManagerFile, kEnterStateLine);
        }
    }
    const auto join = [this](lobby::Group& slot, std::uint32_t id) {
        const lobby::Group wanted = GroupWithId(id);
        SetGroup(&slot, &wanted, &kNoText);
    };
    switch (state) {
    case LobbyState::kLobby:
        join(lobby_group, kLobbyGroupId);
        ResetSelection();
        break;
    case LobbyState::kZones:
        join(group13c, kZonesGroupId);
        SetGroup(&group258, &saved_group_b7c, &kNoText);
        last_chat_group.Clear();
        break;
    case LobbyState::kChat:
        if (group->IsValid()) {
            SetGroup(&chat_group, group, password);
            last_chat_password = *password;
        } else {
            SetGroup(&chat_group, &last_chat_group, &last_chat_password);
        }
        break;
    case LobbyState::kGameList:
        join(group5ac, kGameListGroupId);
        SetOptionMask(option_mask);
        break;
    case LobbyState::kGame:
        SetGroup(&game_group, group, &kNoText);
        if (!group->IsValid()) {
            game_flag820 = 0;
        }
        break;
    case LobbyState::kInfo:
        ResetSelection();
        join(group824, kInfoGroupId);
        break;
    default: break;
    }
}

// Purpose: Leaves a state of the lobby: leaves its groups.
void CLobbyManager::LeaveState(std::uint32_t oldState) {
    switch (oldState) {
    case LobbyState::kLobby:
        ResetSelection();
        ReleaseGroup(&lobby_group);
        break;
    case LobbyState::kZones:
        saved_group_b7c = group258;
        ReleaseGroup(&group258);
        ReleaseGroup(&group13c);
        break;
    case LobbyState::kChat:
        last_chat_group = chat_group;
        ReleaseGroup(&chat_group);
        start_mode = oldState;
        break;
    case LobbyState::kGameList:
        for (lobby::Group& option : zone_groups) {
            ReleaseGroup(&option);
        }
        zone_groups.Clear();
        ReleaseGroup(&group5ac);
        start_mode = oldState;
        break;
    case LobbyState::kGame:
        ReleaseGroup(&game_group);
        game_groups.Clear();
        client->Forward_5cba60(kLobbyTimeout);
        break;
    case LobbyState::kInfo:
        ResetSelection();
        ReleaseGroup(&group_a5c);
        ReleaseGroup(&group940);
        ReleaseGroup(&group824);
        break;
    default: break;
    }
}

// Purpose: Joins a zone (in the list of zones) or a subject (in the info
// pages) the player chose.
void CLobbyManager::JoinStateGroup(const lobby::Group* group, const std::string* password) {
    if (suspended != 0) {
        return;
    }
    switch (state) {
    case LobbyState::kZones: SwitchGroup(group, &group258, password); break;
    case LobbyState::kInfo:
        SwitchGroup(group, &group_a5c, &kNoText);
        entries.Clear();
        ResetSelection();
        break;
    default: Win32_ThrowAssertmentFailed(texts::kInvalidZone, texts::kLobbyManagerFile, kJoinStateGroupLine);
    }
}

// Purpose: A copy of one of the current state's groups: the main one (0),
// the first (1) or the second (2) of the inner ones.
lobby::Group CLobbyManager::GetStateGroup(std::uint32_t which) {
    switch (state) {
    case LobbyState::kLobby: return lobby_group;
    case LobbyState::kZones: return which == 1 ? group13c : which == 2 ? group258 : chat_group;
    case LobbyState::kChat: return chat_group;
    case LobbyState::kGameList: return group5ac;
    case LobbyState::kGame: return game_group;
    case LobbyState::kInfo: return which == 1 ? group940 : which == 2 ? group_a5c : group5ac;
    default: return lobby::Group();
    }
}

// ---- Chat -------------------------------------------------------------------

// Purpose: Sends a line to the chat room the player is in.
void CLobbyManager::SendGroupChat(const std::string* text) {
    if (suspended == 0 && chat_group.IsJoined()) {
        client->SendChatMessage(&chat_group, text);
    }
}

// Purpose: Hands the chat messages received since the last call to the
// lobby screen.
lobby::ChatMessages CLobbyManager::TakeChatMessages() {
    lobby::ChatMessages taken = chat_messages;
    chat_messages.Clear();
    return taken;
}

// Purpose: Opens a chat room of the player's own and goes to it; one with a
// password belongs to the private rooms and has the player's name in front
// of its description.
void CLobbyManager::CreateChatGroup(const std::string* name, const std::string* description,
                                    const std::string* password) {
    const bool open = *password == texts::kEmpty.c_str();
    std::string title = *description;
    if (!open) {
        const lobby::Group rooms = GroupWithId(kPrivateRoomsGroupId);
        SwitchGroup(&rooms, &group258, &kNoText);
        title = std::string(texts::kOpenParenthesisOnly) + player_name + std::string(texts::kCloseParenthesisSpace) +
                *description;
    }
    client->CreateGameGroup(&group258, name, &title, open ? kFlagsOpenRoom : kFlagsPasswordRoom, password, kAnyPlayers,
                            &g_guidNull.get(), 0, 0, 0, 0, 0, nullptr, 0);
    const lobby::Group none;  // (the server puts the player into the new room)
    ChangeState(LobbyState::kChat, &none, &kNoText);
}

// ---- Games ------------------------------------------------------------------

// Purpose: Announces a game the player opens, in the chat room or the first
// chosen option's list, and goes to it.
void CLobbyManager::HostGame(std::uint32_t optionMask, const std::string* name, const framework::Guid* guid,
                             const std::string* map, std::uint32_t humans, std::uint32_t computers, std::uint32_t teams,
                             std::uint32_t mode, bool amazons) {
    lobby::CLMGameDescription description(map, teams, computers, mode != 0 ? 1u : 0u);
    lobby::Group parent;
    switch (state) {
    case LobbyState::kChat: parent = chat_group; break;
    case LobbyState::kGameList:
        SetOptionMask(optionMask);
        parent = zone_groups.Nearest(0);
        break;
    default: Win32_ThrowAssertmentFailed(texts::kInvalidZoneCapital, texts::kLobbyManagerFile, kHostGameLine);
    }
    framework::CMemoryBlock* const data = description.GetData();
    client->CreateGameGroup(&parent, name, &kNoText, kFlagsGame, &kNoText, humans, guid, mode, g_buildInfo[0],
                            g_buildInfo[1], static_cast<std::uint32_t>(g_versionNumber.get()), amazons ? 1u : 0u,
                            data->GetData(), data->Size());
    game_groups.Clear();
    game_groups.Insert(parent);
    const lobby::Group none;
    ChangeState(LobbyState::kGame, &none, &kNoText);
    game_flag821 = 0;
    game_flag820 = 1;
}

// Purpose: Tells the lobby server the hosted game's new settings.
void CLobbyManager::UpdateGameGroup(const std::string* map, std::uint32_t humans, std::uint32_t computers,
                                    std::uint32_t teams, std::uint32_t ladder) {
    lobby::CLMGameDescription description(map, teams, computers, ladder);
    const lobby::GroupRecord unchanged;
    framework::CMemoryBlock* const data = description.GetData();
    client->UpdateGroup(&game_group, kUpdateFlagsAndData, &kNoText, &kNoText, &kNoText, 0, humans, &unchanged,
                        data->GetData(), data->Size());
}

// Purpose: Announces that the hosted game may be joined by everybody: it is
// linked to the first chosen option's group too.
void CLobbyManager::StartGame(std::uint32_t mask) {
    lobby::Group option;
    for (int bit = 0; bit < kOptionBits; ++bit) {
        if ((mask & (1u << bit)) != 0) {
            option = GroupWithId(kFirstOption + bit);
            break;
        }
    }
    client->CreateGroup(&option, &game_group);
    const lobby::GroupRecord unchanged;
    client->UpdateGroup(&game_group, kUpdateFlags, &kNoText, &kNoText, &kNoText,
                        game_group.GetFlags() & ~kGroupFlagReady, 0, &unchanged, nullptr, 0);
    game_groups.Insert(option);
    game_flag821 = 1;
}

// Purpose: The hosted game starts: takes it off the lists it is in.
void CLobbyManager::UnlinkGameGroups() {
    for (lobby::Group& list : game_groups) {
        DebugLog(texts::kLobUnlink, list.GetId(), game_group.GetId());
        client->RemoveGroup(&list, &game_group);
    }
    client->Forward_5cba60(kGameTimeout);
}

// Purpose: Sends the game's status (players, map...) to the lobby server
// for the game group.
void CLobbyManager::SendGameStatus(const std::string* map, watcom::VectorBase* players, std::uint32_t flags,
                                   std::uint32_t winner, std::uint32_t tick) {
    client->SendGameStatus(&game_group, map, players, flags, winner, tick);
}

// Purpose: Whether the player hosts a game that is in the lobby.
bool CLobbyManager::CanToggleGameFlag() {
    return state == LobbyState::kGame && game_flag820 != 0 && (game_group.GetFlags() & kGroupFlagLinked) != 0 &&
           game_group.IsValid();
}

// Purpose: Whether the hosted game can still be announced to everybody.
bool CLobbyManager::CanStartGame() {
    return CanToggleGameFlag() && game_flag821 == 0 &&
           ((game_group.GetFlags() & kGroupFlagReady) != 0 || start_mode == LobbyState::kChat);
}

// ---- The game list's options ------------------------------------------------

// Purpose: Chooses which games the list shows (one bit per option).
void CLobbyManager::SetOptionMask(std::uint32_t mask) {
    if (state == LobbyState::kGameList) {
        for (int bit = 0; bit < kOptionBits; ++bit) {
            SetOption((mask & (1u << bit)) != 0, kFirstOption + bit);
        }
    }
    option_mask = mask;
}

// Purpose: Joins or leaves the group of one of the game list's options.
void CLobbyManager::SetOption(bool on, std::uint32_t id) {
    const lobby::Group option = GroupWithId(id);
    std::int32_t index = 0;
    const auto find = [&] {
        index = 0;
        return zone_groups.length != 0 && zone_groups.Find(&option, watcom::FindMode::Any, &index) != 0;
    };
    if (find() == on) {
        return;
    }
    if (on) {
        zone_groups.Insert(option);
        find();
        SetGroup(&zone_groups[index], &option, &kNoText);
    } else {
        ReleaseGroup(&zone_groups[index]);
        zone_groups.RemoveAt(index);
    }
}

// Purpose: One sorted list of the games of all chosen options.
lobby::Groups CLobbyManager::MergeGroupLists() {
    lobby::Groups merged;
    for (const lobby::Group& option : zone_groups) {
        for (const lobby::Group& game : option.groups) {
            merged.Insert(game);
        }
    }
    return merged;
}

// ---- The selected text (lobby and info pages) ---------------------------------

// The position of a text's id in `entries`, -1: not there.
std::int32_t CLobbyManager::FindEntry(std::uint32_t key) {
    std::int32_t index = 0;
    return entries.length != 0 && entries.Find(&key, watcom::FindMode::Any, &index) != 0 ? index : -1;
}

// The selected text, or null: none selected or not received yet.
const CLobbyManager::Entry* CLobbyManager::SelectedEntry() {
    if (selected_index == -1) {
        return nullptr;
    }
    const auto found = texts.find(entries.Nearest(selected_index));
    return found != texts.end() ? &found->second : nullptr;
}

// Purpose: Goes to the text before or after the selected one or to the
// last; one that isn't received yet is selected when it arrives.
void CLobbyManager::MoveSelection(std::uint32_t direction) {
    enum Direction : std::uint32_t { kUp = 1, kDown = 2, kToLast = 4 };
    const std::int32_t current =
        selected_key != -1 ? FindEntry(static_cast<std::uint32_t>(selected_key)) : selected_index;
    std::uint32_t key = 0;  // (the original leaves it unset at either end)
    switch (direction) {
    case kDown:
        if (static_cast<std::uint32_t>(current + 1) < entries.length) {
            key = entries.Nearest(current + 1);
        }
        break;
    case kUp:
        if (current > 0) {
            key = entries.Nearest(current - 1);
        }
        break;
    case kToLast: key = entries.Nearest(static_cast<std::int32_t>(entries.length - 1)); break;
    default: Win32_ThrowAssertmentFailed(texts::kInvalidDirection, texts::kLobbyManagerFile, kInvalidDirectionLine);
    }
    // (The original looks for the text selected until now, not for the new one.)
    if (!texts.contains(entries.Nearest(selected_index))) {
        selected_key = static_cast<std::int32_t>(key);
        return;
    }
    selected_index = FindEntry(key);
    selection_changed = 1;
}

// Purpose: Which ways the selection can move (MoveSelection's directions).
std::uint32_t CLobbyManager::GetSelectionPosition() {
    const std::int32_t index =
        selected_key != -1 ? FindEntry(static_cast<std::uint32_t>(selected_key)) : selected_index;
    if (index == -1) {
        return 0;
    }
    const auto count = static_cast<std::int32_t>(entries.length);
    return (index > 0 ? 1u : 0u) | (index + 1 < count ? 2u : 0u) | (index + 1 != count ? 4u : 0u);
}

// Purpose: Whether the selection changed since the last call.
bool CLobbyManager::TakeSelectionChanged() {
    const bool changed = selection_changed != 0;
    selection_changed = 0;
    return changed;
}

// Purpose: Whether the selected text is there (also: none is selected).
bool CLobbyManager::FindSelectedEntry() { return selected_index == -1 || SelectedEntry() != nullptr; }

// Purpose: The selection's position and the number of texts.
void CLobbyManager::GetSelection(std::uint32_t* index, std::uint32_t* count) {
    *index = static_cast<std::uint32_t>(selected_index);
    *count = entries.length;
}

// Purpose: The selected text's title.
std::string CLobbyManager::GetSelectedText() {
    const Entry* const entry = SelectedEntry();
    return entry != nullptr ? entry->title : std::string();
}

// Purpose: The selected text's lines.
lobby::TextVector CLobbyManager::GetSelectedStrings() {
    const Entry* const entry = SelectedEntry();
    return entry != nullptr ? entry->lines : lobby::TextVector();
}

}  // namespace s3re::game
