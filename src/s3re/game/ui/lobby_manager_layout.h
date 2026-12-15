#pragma once

// Menus::priv::CLobbyManager (Dirk\LobbyManager.cpp): what the lobby screens
// keep of the lobby's state: the groups the player is in (lobby, zone, room,
// game), the chat lines and the game's option texts. Constructor 0x4506c0;
// field notes in re/ui_classes.md.

#include "game/net/lobby_client_layout.h"
#include "msvc6/string.h"
#include "watcom/ptr_vector.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

#pragma pack(push, 1)

struct CLobbyManager {
    std::uint32_t vtable;               // 0x000
    std::uint32_t client;               // 0x004 LobbyClient::CLobbyClient*
    std::uint32_t suspended;            // 0x008 nonzero: no state changes
    std::uint32_t state;                // 0x00c 1..6
    msvc6::String player_name;          // 0x010
    lobby::Group lobby_group;           // 0x020 state 1
    lobby::Group group13c;              // 0x13c state 2
    lobby::Group group258;              // 0x258 state 2
    lobby::Group group374;              // 0x374
    lobby::Group chat_group;            // 0x490 states 2 and 3
    lobby::Group group5ac;              // 0x5ac states 4 and 6
    watcom::PtrVector zone_groups;      // 0x6c8 of lobby::Group, state 4
    std::uint32_t zone_groups_grow;     // 0x6e0
    std::uint32_t option_mask;          // 0x6e4
    lobby::Group game_group;            // 0x6e8 the game, state 5
    watcom::PtrVector game_groups;      // 0x804 of lobby::Group
    std::uint32_t game_groups_grow;     // 0x81c
    std::uint8_t game_flag820;          // 0x820
    std::uint8_t game_flag821;          // 0x821
    std::uint8_t pad822[2];
    lobby::Group group824;              // 0x824 state 6
    lobby::Group group940;              // 0x940 state 6
    lobby::Group group_a5c;             // 0xa5c state 6
    std::uint32_t start_mode;           // 0xb78
    lobby::Group saved_group_b7c;       // 0xb7c
    lobby::Group last_chat_group;       // 0xc98
    msvc6::String last_chat_name;       // 0xdb4
    watcom::PtrVector chat_messages;    // 0xdc4 of CChatMessage
    std::uint32_t chat_messages_grow;   // 0xddc
    std::uint32_t chat_count;           // 0xde0
    watcom::PtrVector entries;          // 0xde4 of std::uint32_t: the keys of `texts`
    std::uint32_t entries_grow;         // 0xdfc
    std::int32_t selected_index;        // 0xe00 -1 = none
    std::uint8_t texts[0x8c];           // 0xe04 WCValSkipListDict<unsigned, String>
    std::uint8_t text_lists[0x98];      // 0xe90 WCValSkipListDict<unsigned, WCValOrderedVector<String>>
    std::int32_t selected_key;          // 0xf28 -1 = none
    std::uint8_t selection_changed;     // 0xf2c

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t CanStartGame();
    std::uint32_t CanToggleGameFlag();
    std::uint32_t ChangeState(std::uint32_t state, std::uint32_t a, std::uint32_t b);
    std::uint32_t ClearSuspended();
    std::uintptr_t Construct(std::uint32_t client);
    std::uint32_t Destroy();
    std::uint32_t FindSelectedEntry();
    s3re::watcom::VectorBase* GetSelectedStrings(s3re::watcom::VectorBase* result);
    s3re::msvc6::String* GetSelectedText(s3re::msvc6::String* result);
    std::uint32_t GetSelection(std::uint32_t* index, std::uint32_t* count);
    std::uint32_t GetSelectionPosition();
    std::uintptr_t GetStateGroup(std::uintptr_t result, std::uint32_t which);
    std::uint32_t JoinStateGroup(std::uint32_t unused, std::uintptr_t group, std::uint32_t flag);
    std::uint32_t LeaveState(std::uint32_t state);
    s3re::watcom::VectorBase* MergeGroupLists(s3re::watcom::VectorBase* result);
    std::uint32_t MoveSelection(std::uint32_t direction);
    std::uint32_t ReleaseGroup(std::uintptr_t group);
    std::uint32_t SendGameStatus(std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d, std::uint32_t e);
    std::uint32_t SendGroupChat(std::uint32_t text);
    std::uint32_t SetGroup(std::uintptr_t group, std::uintptr_t newGroup, std::uint32_t flag);
    std::uint32_t SetOptionMask(std::uint32_t mask);
    std::uint32_t Start(const s3re::msvc6::String* playerName, std::uint32_t value, std::uint32_t offline);
    std::uint32_t SwitchGroup(std::uintptr_t newGroup, std::uintptr_t group, std::uint32_t flag);
    std::uintptr_t TakeChatMessages(std::uintptr_t result);
    std::uint32_t TakeSelectionChanged();
    std::uint32_t UnlinkGameGroups(std::uint32_t unused);
    std::uint32_t UpdateGameGroup(std::uint32_t name, std::uint32_t value, std::uint32_t b, std::uint32_t a, std::uint32_t c);
    // </generated methods>
};
static_assert(offsetof(CLobbyManager, chat_group) == 0x490);
static_assert(offsetof(CLobbyManager, zone_groups) == 0x6c8);
static_assert(offsetof(CLobbyManager, game_group) == 0x6e8);
static_assert(offsetof(CLobbyManager, game_groups) == 0x804);
static_assert(offsetof(CLobbyManager, group_a5c) == 0xa5c);
static_assert(offsetof(CLobbyManager, last_chat_name) == 0xdb4);
static_assert(offsetof(CLobbyManager, entries) == 0xde4);
static_assert(offsetof(CLobbyManager, selected_index) == 0xe00);
static_assert(offsetof(CLobbyManager, text_lists) == 0xe90);
static_assert(offsetof(CLobbyManager, selected_key) == 0xf28);

#pragma pack(pop)

}  // namespace s3re::game

#include "game/ui/lobby_manager_methods.h"
