#pragma once

// Menus::priv::CLobbyManager (Dirk\LobbyManager.cpp): what the lobby screens
// keep of the lobby's state: the groups the player is in (lobby, zone, room,
// game), the chat lines and the game's option texts. Constructor 0x4506c0;
// field notes in re/ui_classes.md.

#include "game/net/lobby_client_layout.h"
#include "msvc6/string.h"
#include "watcom/value_vector.h"

#include <cstdint>
#include <map>

namespace s3re::game {

namespace ui {

// The lobby screens (CLobbyManager::state).
struct LobbyState {
    static constexpr std::uint32_t kNone = 0;
    static constexpr std::uint32_t kLobby = 1;     // the welcome page
    static constexpr std::uint32_t kZones = 2;     // the zones and their chat rooms
    static constexpr std::uint32_t kChat = 3;      // in a chat room
    static constexpr std::uint32_t kGameList = 4;  // the games of the chosen options
    static constexpr std::uint32_t kGame = 5;      // in a game's setup
    static constexpr std::uint32_t kInfo = 6;      // the message themes
};

}  // namespace ui

struct CLobbyManager {
    // A text of the server's: its title and its lines.
    struct Entry {
        msvc6::String title;
        lobby::TextVector lines;
    };

    explicit CLobbyManager(lobby::LobbyClient* client);  // 0x4506c0
    CLobbyManager(const CLobbyManager&) = delete;
    CLobbyManager& operator=(const CLobbyManager&) = delete;
    virtual ~CLobbyManager() noexcept(false);  // 0x450c10
    S3RE_GAME_HEAP_OPERATORS

    lobby::LobbyClient* client;
    std::uint32_t suspended = 0;  // nonzero: no state changes
    std::uint32_t state = 0;      // LobbyState
    msvc6::String player_name;
    lobby::Group lobby_group;         // state 1
    lobby::Group group13c;            // state 2: the group of the zones
    lobby::Group group258;            // state 2: the chosen zone
    lobby::Group chat_group;          // state 3
    lobby::Group group5ac;            // state 4: the group of the game lists
    lobby::Groups zone_groups;        // state 4: the chosen options' groups
    std::uint32_t option_mask = 0;
    lobby::Group game_group;          // state 5: the game
    lobby::Groups game_groups;        // the lists the hosted game is in
    std::uint8_t game_flag820 = 0;    // the player hosts the game
    std::uint8_t game_flag821 = 0;    // it was announced to everybody
    lobby::Group group824;            // state 6: the group of the message themes
    lobby::Group group940;            // state 6: the themes in the player's language
    lobby::Group group_a5c;           // state 6: the chosen theme
    std::uint32_t start_mode = 0;     // the state (chat or game list) the game was entered from
    lobby::Group saved_group_b7c;     // the zone chosen last
    lobby::Group last_chat_group;
    msvc6::String last_chat_password;  // the password last_chat_group was joined with
    lobby::ChatMessages chat_messages;
    std::uint32_t language = 0;       // 0..6: picks the message themes' names (Update)
    watcom::WCValSortedVector<std::uint32_t> entries;  // the ids of the page's texts
    std::int32_t selected_index = -1;     // -1 = none
    std::map<std::uint32_t, Entry> texts;  // the texts received, by their ids
    std::int32_t selected_key = -1;       // the text to select once it arrives; -1 = none
    std::uint8_t selection_changed = 0;

    bool CanStartGame();
    bool CanToggleGameFlag();
    void ChangeState(std::uint32_t state, const lobby::Group* group, const msvc6::String* password);
    void ClearSuspended();
    void CreateChatGroup(const msvc6::String* name, const msvc6::String* description, const msvc6::String* password);
    void EnterState(std::uint32_t state, const lobby::Group* group, const msvc6::String* password);
    std::int32_t FindEntry(std::uint32_t key);
    bool FindSelectedEntry();
    bool FetchText(std::uint32_t key);
    lobby::TextVector GetSelectedStrings();
    msvc6::String GetSelectedText();
    void GetSelection(std::uint32_t* index, std::uint32_t* count);
    std::uint32_t GetSelectionPosition();
    lobby::Group GetStateGroup(std::uint32_t which);
    void HostGame(std::uint32_t optionMask, const msvc6::String* name, const framework::Guid* guid,
                  const msvc6::String* map, std::uint32_t humans, std::uint32_t computers, std::uint32_t teams,
                  std::uint32_t mode, bool amazons);
    void JoinStateGroup(const lobby::Group* group, const msvc6::String* password);
    void LeaveState(std::uint32_t state);
    lobby::Groups MergeGroupLists();
    void MoveSelection(std::uint32_t direction);
    static void RefreshGroupFromVector(lobby::Groups& groups, lobby::Group& group);
    void ReleaseGroup(lobby::Group* group);
    void ResetSelection();
    const Entry* SelectedEntry();
    void SendGameStatus(const msvc6::String* map, watcom::VectorBase* players, std::uint32_t flags,
                        std::uint32_t winner, std::uint32_t tick);
    void SendGroupChat(const msvc6::String* text);
    void SetGroup(lobby::Group* group, const lobby::Group* newGroup, const msvc6::String* password);
    void SetOption(bool on, std::uint32_t id);
    void SetOptionMask(std::uint32_t mask);
    void Start(const msvc6::String* playerName, std::uint32_t value, bool offline);
    void StartGame(std::uint32_t mask);
    void SwitchGroup(const lobby::Group* newGroup, lobby::Group* group, const msvc6::String* password);
    lobby::ChatMessages TakeChatMessages();
    bool TakeSelectionChanged();
    bool TakeStatusMessage(lobby::StatusMessage* message);
    void UnlinkGameGroups();
    void Update();
    void UpdateGameGroup(const msvc6::String* map, std::uint32_t humans, std::uint32_t computers,
                         std::uint32_t teams, std::uint32_t ladder);
    void UpdateLobbyTexts();
    void UpdateMessageThemes(lobby::Groups& groups);
    std::uint32_t GetState() const { return state; }
};

}  // namespace s3re::game

#include "msvc6/virtual_class.h"
