#pragma once

// Menus::priv::CLobbyManager (Dirk\LobbyManager.cpp): what the lobby screens
// keep of the lobby's state: the groups the player is in (lobby, zone, room,
// game), the chat lines and the game's option texts. Constructor 0x4506c0;
// field notes in re/ui_classes.md.

#include "game/net/lobby_client_layout.h"
#include "msvc6/string.h"
#include "watcom/ptr_vector.h"
#include "watcom/skip_list.h"
#include "watcom/skip_list_nodes.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

#pragma pack(push, 1)

// WCValSkipListDict<unsigned, String>: the texts by their id.
struct TextDictionary : watcom::SkipNonTempBase {
    std::uint32_t lookup_key;    // 0x78 the key a lookup is made with
    msvc6::String lookup_value;  // 0x7c
};
static_assert(sizeof(void*) != 4 || sizeof(TextDictionary) == 0x8c);

// WCValSkipListDict<unsigned, WCValOrderedVector<String>>: their arguments.
// (the key a lookup is made with at 0x78, its value at 0x7c)
using TextListDictionary = watcom::SkipListDict<watcom::VectorBase>;
static_assert(sizeof(void*) != 4 || sizeof(TextListDictionary) == 0x98);

struct CLobbyManager {
    explicit CLobbyManager(lobby::LobbyClient* client);  // 0x4506c0
    CLobbyManager(const CLobbyManager&) = delete;
    CLobbyManager& operator=(const CLobbyManager&) = delete;
    virtual ~CLobbyManager() noexcept(false);            // slot 0 (0x450bf0); 0x450c10
    S3RE_GAME_HEAP_OPERATORS
    // (the vptr)                       // 0x000
    lobby::LobbyClient* client;         // 0x004
    std::uint32_t suspended;            // 0x008 nonzero: no state changes
    std::uint32_t state;                // 0x00c 1..6
    msvc6::String player_name;          // 0x010
    msvc6::ObjectBytes<lobby::Group> lobby_group;           // 0x020 state 1
    msvc6::ObjectBytes<lobby::Group> group13c;              // 0x13c state 2
    msvc6::ObjectBytes<lobby::Group> group258;              // 0x258 state 2
    msvc6::ObjectBytes<lobby::Group> group374;              // 0x374
    msvc6::ObjectBytes<lobby::Group> chat_group;            // 0x490 states 2 and 3
    msvc6::ObjectBytes<lobby::Group> group5ac;              // 0x5ac states 4 and 6
    lobby::GroupVector zone_groups;     // 0x6c8 the chosen options' groups, state 4
    std::uint32_t option_mask;          // 0x6e4
    msvc6::ObjectBytes<lobby::Group> game_group;            // 0x6e8 the game, state 5
    lobby::GroupVector game_groups;     // 0x804
    std::uint8_t game_flag820;          // 0x820
    std::uint8_t game_flag821;          // 0x821
    std::uint8_t pad822[2];
    msvc6::ObjectBytes<lobby::Group> group824;              // 0x824 state 6
    msvc6::ObjectBytes<lobby::Group> group940;              // 0x940 state 6
    msvc6::ObjectBytes<lobby::Group> group_a5c;             // 0xa5c state 6
    std::uint32_t start_mode;           // 0xb78
    msvc6::ObjectBytes<lobby::Group> saved_group_b7c;       // 0xb7c
    msvc6::ObjectBytes<lobby::Group> last_chat_group;       // 0xc98
    msvc6::String last_chat_password;   // 0xdb4 the password last_chat_group was joined with
    lobby::ChatMessageVector chat_messages;  // 0xdc4
    std::uint32_t language;             // 0xde0 0..6: picks the message themes' names (Update)
    watcom::PtrVector entries;          // 0xde4 of std::uint32_t: the keys of `texts`
    std::uint32_t entries_grow;         // 0xdfc
    std::int32_t selected_index;        // 0xe00 -1 = none
    TextDictionary texts;               // 0xe04
    TextListDictionary text_lists;      // 0xe90
    std::int32_t selected_key;          // 0xf28 -1 = none
    std::uint8_t selection_changed;     // 0xf2c

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t CanStartGame();
    std::uint32_t CanToggleGameFlag();
    void ChangeState(std::uint32_t state, const s3re::game::lobby::Group* group, const s3re::msvc6::String* password);
    void ClearSuspended();
    s3re::game::CLobbyManager* Construct(s3re::game::lobby::LobbyClient* client);
    void CreateChatGroup(const s3re::msvc6::String* name, const s3re::msvc6::String* description, const s3re::msvc6::String* password);
    void Destroy();
    std::uint32_t EnterState(std::uint32_t state, const s3re::game::lobby::Group* group, const s3re::msvc6::String* password);
    std::uint32_t FindSelectedEntry();
    s3re::watcom::VectorBase* GetSelectedStrings(s3re::watcom::VectorBase* result);
    s3re::msvc6::String* GetSelectedText(s3re::msvc6::String* result);
    std::uint32_t GetSelection(std::uint32_t* index, std::uint32_t* count);
    std::uint32_t GetSelectionPosition();
    s3re::game::lobby::Group* GetStateGroup(s3re::game::lobby::Group* result, std::uint32_t which);
    void HostGame(std::uint32_t optionMask, const s3re::msvc6::String* name, const s3re::game::framework::Guid* guid, const s3re::msvc6::String* map, std::uint32_t humans, std::uint32_t computers, std::uint32_t teams, std::uint32_t mode, std::uint32_t amazons);
    void JoinStateGroup(std::uint32_t unused, const s3re::game::lobby::Group* group, const s3re::msvc6::String* password);
    void LeaveState(std::uint32_t state);
    s3re::game::lobby::GroupVector* MergeGroupLists(s3re::game::lobby::GroupVector* result);
    void MoveSelection(std::uint32_t direction);
    std::uint32_t RefreshGroupFromVector(s3re::game::lobby::GroupVector* groups, s3re::game::lobby::Group* group);
    void ReleaseGroup(s3re::game::lobby::Group* group);
    void SendGameStatus(const s3re::msvc6::String* a, s3re::watcom::VectorBase* b, std::uint32_t c, std::uint32_t d, std::uint32_t e);
    void SendGroupChat(const s3re::msvc6::String* text);
    std::uint32_t SetGroup(s3re::game::lobby::Group* group, const s3re::game::lobby::Group* newGroup, const s3re::msvc6::String* password);
    std::uint32_t SetOption(std::uint32_t on, std::uint32_t type);
    void SetOptionMask(std::uint32_t mask);
    s3re::game::CLobbyManager* Start(const s3re::msvc6::String* playerName, std::uint32_t value, std::uint32_t offline);
    void StartGame(std::uint32_t mask);
    void SwitchGroup(const s3re::game::lobby::Group* newGroup, s3re::game::lobby::Group* group, const s3re::msvc6::String* password);
    s3re::game::lobby::ChatMessageVector* TakeChatMessages(s3re::game::lobby::ChatMessageVector* result);
    std::uint32_t TakeSelectionChanged();
    std::uint32_t TakeStatusMessage(s3re::game::lobby::StatusMessage* message);
    void UnlinkGameGroups(std::uint32_t unused);
    std::uint32_t Update(std::uint32_t arg2);
    void UpdateGameGroup(const s3re::msvc6::String* name, std::uint32_t value, std::uint32_t b, std::uint32_t a, std::uint32_t c);
    std::uint32_t GetState() const;
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CLobbyManager, chat_group) == 0x490);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyManager, zone_groups) == 0x6c8);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyManager, game_group) == 0x6e8);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyManager, game_groups) == 0x804);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyManager, group_a5c) == 0xa5c);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyManager, last_chat_password) == 0xdb4);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyManager, entries) == 0xde4);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyManager, selected_index) == 0xe00);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyManager, text_lists) == 0xe90);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyManager, selected_key) == 0xf28);

#pragma pack(pop)

}  // namespace s3re::game

#include "game/ui/lobby_manager_methods.h"
#include "msvc6/virtual_class.h"
