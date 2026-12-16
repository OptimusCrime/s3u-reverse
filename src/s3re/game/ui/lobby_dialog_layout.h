#pragma once

// Menus::priv::CLobbyDialog (Dirk\LobbyDialogs.cpp): the online lobby's main
// screen, up to its CScreenElement virtual base. The pages and controls are
// described in lobby_dialog_construct.cpp.

#include "game/net/lobby_client_layout.h"
#include "game/ui/controls_layout.h"
#include "msvc6/string.h"
#include "watcom/ptr_vector.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {
struct MenuSharedData;
}
namespace s3re::game::gfx {
struct CGraphicsData;
}
namespace s3re::game::menus {
struct CDrawThread;
}

namespace s3re::game {

#pragma pack(push, 1)

// CLobbyDialog (constructor 0x43e800).
struct CLobbyDialog {
    ui::CDialog base;  // 0x0000
    s3re::game::menus::CDrawThread* menu_thread;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    s3re::game::MenuSharedData* shared;  // 0x00c8
    ui::CScreenGroup status_page;  // 0x00cc
    std::uint8_t unk014c[0x20];
    ui::CScreenGroup menu_page;  // 0x016c
    std::uint8_t unk01ec[0x20];
    ui::CScreenGroup room_page;  // 0x020c
    std::uint8_t unk028c[0x20];
    ui::CScreenGroup chat_page;  // 0x02ac
    std::uint8_t unk032c[0x20];
    ui::CScreenGroup game_page;  // 0x034c
    std::uint8_t unk03cc[0x20];
    ui::CScreenGroup private_page;  // 0x03ec
    std::uint8_t unk046c[0x20];
    ui::CScreenGroup spare_page;  // 0x048c gets no children
    std::uint8_t unk050c[0x6c];
    ui::CTextView message_view;  // 0x0578 the message of the day
    std::uint8_t unk09a4[0x2c];
    ui::CListView server_list;  // 0x09d0 the server numbers
    std::uint8_t unk0f44[0x374];
    ui::CListView zone_list;  // 0x12b8
    std::uint8_t unk182c[0x4c];
    ui::CListView channel_list;  // 0x1878
    std::uint8_t unk1dec[0x1cc];
    ui::CListView room_game_list;  // 0x1fb8
    std::uint8_t unk252c[0xdc];
    ui::CTextView chat_view;  // 0x2608
    std::uint8_t unk2a34[0x13c];
    ui::CListView player_list;  // 0x2b70
    std::uint8_t unk30e4[0x148];
    ButtonFields private_button;  // 0x322c
    std::uint8_t unk3278[0x3c];
    ui::CStaticText title;  // 0x32b4
    std::uint8_t unk32f8[0x13e0];
    ui::CListView game_list;  // 0x46d8
    std::uint8_t unk4c4c[0x55c];
    ButtonFields none_button;  // 0x51a8 clears every option
    std::uint8_t unk51f4[0x34];
    ButtonFields all_button;  // 0x5228 sets every option
    std::uint8_t unk5274[0x5c];
    ui::CListBox group_list;  // 0x52d0
    std::uint8_t unk5708[0x30];
    ui::CTextView info_view;  // 0x5738
    std::uint8_t unk5b64[0x1e4];
    ui::CStaticText info_caption;  // 0x5d48
    watcom::PtrVector zones;  // 0x5d8c of lobby::Group
    std::uint8_t unk5da4[0x4];
    watcom::PtrVector channels;  // 0x5da8 of lobby::Group
    std::uint8_t unk5dc0[0x4];
    watcom::PtrVector games;  // 0x5dc4 of lobby::Group
    std::uint8_t unk5ddc[0x4];
    watcom::PtrVector groups;  // 0x5de0 of lobby::Group
    std::uint8_t unk5df8[0x4];
    watcom::PtrVector players;  // 0x5dfc of lobby::Player
    std::uint8_t unk5e14[0x4];
    watcom::PtrVector private_chats;  // 0x5e18 of lobby::PrivateChat
    std::uint8_t unk5e30[0x4];
    std::uint32_t selection_position;  // 0x5e34 CLobbyManager::GetSelectionPosition
    msvc6::String group_name;  // 0x5e38
    std::uint32_t selected;  // 0x5e48
    std::uint32_t first_shown;  // 0x5e4c
    std::uint32_t shown_offset;  // 0x5e50
    std::uint32_t banner_id;  // 0x5e54 the banner: {id, second, name}
    std::uint32_t banner_second;  // 0x5e58
    msvc6::String banner_name;  // 0x5e5c
    std::uint32_t download;  // 0x5e6c CFTPThread*: the banner download
    std::uint32_t slot_ids[3];  // 0x5e70 of the private chats shown
    std::uint8_t slot_flags[4];  // 0x5e7c
    watcom::PtrVector messages;  // 0x5e80 12-byte status messages
    std::uint8_t unk5e98[0x4];
    std::uint32_t option_mask;  // 0x5e9c of the game list
    std::uint32_t default_send_button;  // 0x5ea0 the send button of the active edit line
    std::uint8_t leaving;  // 0x5ea4 the lobby is being left (the exit button, or the connection is lost)
    std::uint8_t unk5ea5[3];
    std::uint8_t functors[22][0x18];  // 0x5ea8 the buttons' and lists' listeners: {vtable, this, handler, 0, 0}
    std::uint8_t unk60b8[0x4];

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t CloseDownloadDialog();
    std::uintptr_t Construct(std::uintptr_t graphics, std::uint32_t owner, std::uint32_t shared, std::uint32_t mostDerived);
    std::uint32_t FillGameList(std::uintptr_t list);
    std::uint32_t FillGroupList(std::uintptr_t listBox, std::uintptr_t groups);
    std::uint32_t LayoutChatZone();
    std::uint32_t LayoutColumns();
    void LoadBanner();
    std::uint32_t OnChatPlayerCell(std::uint32_t a, std::uint32_t index);
    std::uint32_t OnChatPlayerSelected(std::uint32_t arg2, std::uint32_t index);
    std::uint32_t OnClosePrivateChat(std::uint32_t sender);
    std::uint32_t OnEditActivated(std::uint32_t sender);
    std::uint32_t OnExitButton(std::uint32_t arg2);
    std::uint32_t OnGroupListCell(std::uint32_t arg2, std::uint32_t index);
    std::uint32_t OnIdle(std::uint32_t arg2);
    std::uint32_t OnMoveSelectionButton(std::uint32_t sender);
    std::uint32_t OnPrivateChatInvite(std::uint32_t arg2);
    std::uint32_t OnRoomListCell(std::uint32_t arg2, std::uint32_t index);
    std::uint32_t ProcessStatusMessages();
    std::uint32_t Refresh(std::uintptr_t messages);
    std::uint32_t SetZone(std::uint32_t zone);
    void UpdatePrivateChatSlots();
    // </generated methods>
};
static_assert(offsetof(CLobbyDialog, menu_page) == 0x16c);
static_assert(offsetof(CLobbyDialog, room_page) == 0x20c);
static_assert(offsetof(CLobbyDialog, chat_page) == 0x2ac);
static_assert(offsetof(CLobbyDialog, game_page) == 0x34c);
static_assert(offsetof(CLobbyDialog, private_page) == 0x3ec);
static_assert(offsetof(CLobbyDialog, spare_page) == 0x48c);
static_assert(offsetof(CLobbyDialog, message_view) == 0x578);
static_assert(offsetof(CLobbyDialog, server_list) == 0x9d0);
static_assert(offsetof(CLobbyDialog, zone_list) == 0x12b8);
static_assert(offsetof(CLobbyDialog, channel_list) == 0x1878);
static_assert(offsetof(CLobbyDialog, room_game_list) == 0x1fb8);
static_assert(offsetof(CLobbyDialog, chat_view) == 0x2608);
static_assert(offsetof(CLobbyDialog, player_list) == 0x2b70);
static_assert(offsetof(CLobbyDialog, private_button) == 0x322c);
static_assert(offsetof(CLobbyDialog, title) == 0x32b4);
static_assert(offsetof(CLobbyDialog, game_list) == 0x46d8);
static_assert(offsetof(CLobbyDialog, none_button) == 0x51a8);
static_assert(offsetof(CLobbyDialog, all_button) == 0x5228);
static_assert(offsetof(CLobbyDialog, group_list) == 0x52d0);
static_assert(offsetof(CLobbyDialog, info_view) == 0x5738);
static_assert(offsetof(CLobbyDialog, info_caption) == 0x5d48);
static_assert(offsetof(CLobbyDialog, channels) == 0x5da8);
static_assert(offsetof(CLobbyDialog, games) == 0x5dc4);
static_assert(offsetof(CLobbyDialog, groups) == 0x5de0);
static_assert(offsetof(CLobbyDialog, players) == 0x5dfc);
static_assert(offsetof(CLobbyDialog, private_chats) == 0x5e18);
static_assert(offsetof(CLobbyDialog, selection_position) == 0x5e34);
static_assert(offsetof(CLobbyDialog, option_mask) == 0x5e9c);
static_assert(offsetof(CLobbyDialog, leaving) == 0x5ea4);
static_assert(sizeof(CLobbyDialog) == 0x60bc);

#pragma pack(pop)

}  // namespace s3re::game

#include "game/ui/lobby_dialog_methods.h"
