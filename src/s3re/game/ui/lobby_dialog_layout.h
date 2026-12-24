#pragma once

// Menus::priv::CLobbyDialog (Dirk\LobbyDialogs.cpp): the online lobby's main
// screen, up to its CScreenElement virtual base. The pages and controls are
// described in lobby_dialog_construct.cpp.

#include "game/framework/string_member.h"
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
struct CFTPThread;
}

namespace s3re::game {

#pragma pack(push, 1)

// The dialog's picture: built and destroyed inline by its constructor and
// destructor.
struct BannerImage : lobby::ImageDescription {
    BannerImage();
    ~BannerImage() noexcept(false);
    BannerImage(const BannerImage&) = delete;
    BannerImage& operator=(const BannerImage&) = delete;
};

// CLobbyDialog: the online lobby's main screen.
struct CLobbyDialog : ui::CDialog {
    CLobbyDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* owner, MenuSharedData* sharedData);  // 0x43e800
    virtual ~CLobbyDialog() noexcept(false);  // 0x441850

    s3re::game::menus::CDrawThread* menu_thread;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    s3re::game::MenuSharedData* shared;  // 0x00c8
    ui::WithElement<ui::CScreenGroup> status_page;  // 0x00cc
    ui::WithElement<ui::CScreenGroup> menu_page;  // 0x016c
    ui::WithElement<ui::CScreenGroup> room_page;  // 0x020c
    ui::WithElement<ui::CScreenGroup> chat_page;  // 0x02ac
    ui::WithElement<ui::CScreenGroup> game_page;  // 0x034c
    ui::WithElement<ui::CScreenGroup> private_page;  // 0x03ec
    ui::WithElement<ui::CScreenGroup> spare_page;  // 0x048c gets no children
    ui::CStaticImage status_image;  // 0x052c
    ui::CStaticSurface banner;  // 0x0550
    std::uint8_t pad0574[0x4];
    ui::WithElement<ui::CTextView> message_view;  // 0x0578 the message of the day
    std::uint8_t pad09cc[0x4];
    ui::WithElement<ui::CListView> server_list;  // 0x09d0 the server numbers
    ui::CStaticImage menu_image;  // 0x0f8c
    ui::WithElement<ui::CTextButton> zone_buttons[4];  // 0x0fb0 the side menu's four zones
    ui::WithElement<ui::CTextButton> exit_button;  // 0x1200
    ui::CStaticImage room_image;  // 0x1294
    ui::WithElement<ui::CListView> zone_list;  // 0x12b8
    std::uint8_t pad1874[0x4];
    ui::WithElement<ui::CListView> channel_list;  // 0x1878
    ui::WithElement<ui::CTextButton> create_group_button;  // 0x1e34
    ui::CStaticText zones_caption;  // 0x1ec8
    ui::CStaticText channels_caption;  // 0x1f0c
    ui::CStaticText channel_caption2;  // 0x1f50 above the channel list's right half
    ui::CStaticImage chat_image;  // 0x1f94
    ui::WithElement<ui::CListView> room_game_list;  // 0x1fb8
    ui::WithElement<ui::CTextButton> room_message_button;  // 0x2574 CLobbyDialog_ShowLobbyMessage
    ui::WithElement<ui::CTextView> chat_view;  // 0x2608
    ui::WithElement<ui::CEditControl> chat_edit;  // 0x2a5c
    ui::WithElement<ui::CImageButton> chat_send_button;  // 0x2aec
    std::uint8_t pad2b6c[0x4];
    ui::WithElement<ui::CListView> player_list;  // 0x2b70
    ui::WithElement<ui::CImageButton> hidden_button;  // 0x312c never shown, no action
    ui::WithElement<ui::CImageButton> private_chat_button;  // 0x31ac OnPrivateChatButton
    ui::WithElement<ui::CAnimatedButton> private_button;  // 0x322c OnPrivateChatInvite
    ui::CStaticText title;  // 0x32b4
    ui::CStaticImage splitter_h;  // 0x32f8 probably a separator line, see LayoutChatZone
    ui::CStaticImage splitter_v;  // 0x331c the same
    ui::WithElement<ui::CTextButton> help_button;  // 0x3340
    ui::WithElement<ui::CTextButton> whisper_button;  // 0x33d4
    ui::WithElement<ui::CTextButton> ignore_button;  // 0x3468
    std::uint8_t pad34fc[0x4];
    ui::WithElement<ui::CTextView> private_view0;  // 0x3500 the private chats shown
    std::uint8_t pad3954[0x4];
    ui::WithElement<ui::CTextView> private_view1;  // 0x3958
    std::uint8_t pad3dac[0x4];
    ui::WithElement<ui::CTextView> private_view2;  // 0x3db0
    ui::WithElement<ui::CEditControl> private_edits[3];  // 0x4204
    ui::WithElement<ui::CImageButton> private_send_buttons[3];  // 0x43b4
    ui::WithElement<ui::CImageButton> private_close_buttons[3];  // 0x4534
    ui::CStaticImage game_image;  // 0x46b4
    ui::WithElement<ui::CListView> game_list;  // 0x46d8
    ui::WithElement<ui::CTextButton> game_message_button;  // 0x4c94 CLobbyDialog_ShowLobbyMessage
    ui::WithElement<ui::CImageButton> filter_buttons[9];  // 0x4d28 the game list's options
    ui::WithElement<ui::CImageButton> none_button;  // 0x51a8 clears every option
    ui::WithElement<ui::CImageButton> all_button;  // 0x5228 sets every option
    ui::CStaticImage private_image;  // 0x52a8
    std::uint8_t pad52cc[0x4];
    ui::WithElement<ui::CListBox> group_list;  // 0x52d0
    std::uint8_t pad5734[0x4];
    ui::WithElement<ui::CTextView> info_view;  // 0x5738
    ui::WithElement<ui::CTextButton> next_button;  // 0x5b8c MoveSelection(2)
    ui::WithElement<ui::CTextButton> previous_button;  // 0x5c20 MoveSelection(1)
    ui::WithElement<ui::CTextButton> last_button;  // 0x5cb4 MoveSelection(4)
    ui::CStaticText info_caption;  // 0x5d48
    watcom::WCValSortedVector<lobby::Group> zones;  // 0x5d8c
    watcom::WCValSortedVector<lobby::Group> channels;  // 0x5da8
    watcom::WCValSortedVector<lobby::Group> games;  // 0x5dc4
    watcom::WCValSortedVector<lobby::Group> groups;  // 0x5de0
    watcom::WCValSortedVector<lobby::Player> players;  // 0x5dfc
    watcom::WCValOrderedVector<lobby::PrivateChat> private_chats;  // 0x5e18
    std::uint32_t selection_position;  // 0x5e34 CLobbyManager::GetSelectionPosition (the constructor
                                       //        leaves it unwritten, like slot_flags: heap contents)
    framework::StringMember group_name;  // 0x5e38
    std::uint32_t selected;  // 0x5e48
    std::uint32_t first_shown;  // 0x5e4c
    std::uint32_t shown_offset;  // 0x5e50
    BannerImage banner_image;  // 0x5e54 the banner shown or being downloaded
    s3re::game::menus::CFTPThread* download;  // 0x5e6c the banner download
    std::uint32_t slot_ids[3];  // 0x5e70 of the private chats shown
    std::uint8_t slot_flags[4];  // 0x5e7c never written by the constructor (nor by the original's): what
                                 //        the heap block held, 0 in a fresh heap (host_crt_heap.cpp)
    watcom::WCValOrderedVector<lobby::StatusMessage> messages;  // 0x5e80 probably the pending private chat invitations
    std::uint32_t option_mask;  // 0x5e9c of the game list
    s3re::game::CButton* default_send_button;  // 0x5ea0 the send button of the active edit line
    std::uint8_t leaving;  // 0x5ea4 the lobby is being left (the exit button, or the connection is lost)
    std::uint8_t unk5ea5[3];
    // The buttons' and lists' actions.
    ui::CDefaultFunctor<CLobbyDialog> idle_functor;  // 0x5ea8
    ui::CDefaultFunctor<CLobbyDialog> zone_functor;  // 0x5ec0
    ui::CDefaultFunctor<CLobbyDialog> exit_functor;  // 0x5ed8
    ui::CDefaultFunctor<CLobbyDialog> leave_functor;  // 0x5ef0
    ui::CDefaultFunctor<CLobbyDialog> create_group_functor;  // 0x5f08
    ui::CDefaultFunctor<CLobbyDialog> show_message_functor;  // 0x5f20
    ui::CDefaultFunctor<CLobbyDialog> send_chat_functor;  // 0x5f38
    ui::CDefaultFunctor<CLobbyDialog> move_selection_functor;  // 0x5f50
    ui::CSelectFunctor<CLobbyDialog> room_cell_functor;  // 0x5f68
    ui::CSelectFunctor<CLobbyDialog> join_group_functor;  // 0x5f80
    ui::CSelectFunctor<CLobbyDialog> join_game_functor;  // 0x5f98
    ui::CScrollFunctor<CLobbyDialog> chat_player_selection_functor;  // 0x5fb0
    ui::CSelectFunctor<CLobbyDialog> chat_player_cell_functor;  // 0x5fc8
    ui::CSelectFunctor<CLobbyDialog> chat_player_selected_functor;  // 0x5fe0
    ui::CSelectFunctor<CLobbyDialog> group_cell_functor;  // 0x5ff8
    ui::CDefaultFunctor<CLobbyDialog> option_functor;  // 0x6010
    ui::CDefaultFunctor<CLobbyDialog> private_chat_functor;  // 0x6028
    ui::CDefaultFunctor<CLobbyDialog> private_chat_send_functor;  // 0x6040
    ui::CDefaultFunctor<CLobbyDialog> edit_activated_functor;  // 0x6058
    ui::CDefaultFunctor<CLobbyDialog> close_private_chat_functor;  // 0x6070
    ui::CDefaultFunctor<CLobbyDialog> private_chat_invite_functor;  // 0x6088
    ui::CDefaultFunctor<CLobbyDialog> chat_command_functor;  // 0x60a0

    // <generated methods: python tools/class_methods.py gen>
    void CloseDownloadDialog();
    s3re::game::CLobbyDialog* Construct(s3re::game::gfx::CGraphicsData* graphics, s3re::game::menus::CDrawThread* owner, s3re::game::MenuSharedData* shared, std::uint32_t mostDerived);
    void CreateGroup(std::uintptr_t unused);
    void Destroy();
    void FillGameList(s3re::game::ui::CListView* list);
    void FillGroupList(s3re::game::ui::CListBox* listBox, s3re::game::lobby::GroupVector* groups);
    std::uint32_t JoinGroupAt(std::uintptr_t unused, std::uint32_t index);
    void LayoutChatZone();
    void LayoutColumns();
    void LoadBanner();
    std::uint32_t OnChatCommandButton(s3re::game::ui::CScreenElement* sender);
    std::uint32_t OnChatPlayerCell(std::uintptr_t a, std::uint32_t index);
    std::uint32_t OnChatPlayerSelected(std::uintptr_t arg2, std::uint32_t index);
    void OnChatPlayerSelection(std::uintptr_t arg2, std::uint32_t index);
    void OnClosePrivateChat(s3re::game::ui::CScreenElement* sender);
    const void* OnEditActivated(s3re::game::ui::CScreenElement* sender);
    std::uint32_t OnExitButton(std::uintptr_t arg2);
    void OnGroupListCell(std::uintptr_t arg2, std::uint32_t index);
    std::uint32_t OnIdle(std::uintptr_t arg2);
    void OnJoinGame(std::uintptr_t arg2, std::uint32_t index);
    void OnLeaveButton(std::uintptr_t button);
    void OnMoveSelectionButton(s3re::game::ui::CScreenElement* sender);
    void OnOptionBox(s3re::game::ui::CScreenElement* element);
    void OnPrivateChatButton(std::uintptr_t arg2);
    void OnPrivateChatInvite(std::uintptr_t arg2);
    std::uint32_t OnPrivateChatSend(s3re::game::ui::CScreenElement* sender);
    void OnRoomListCell(std::uintptr_t arg2, std::uint32_t index);
    void OnSendChat(s3re::game::ui::CScreenElement* arg2);
    void OnZoneButton(s3re::game::ui::CScreenElement* button);
    void OpenPrivateChat(std::uint32_t player, std::uint32_t waiting);
    std::uint32_t ProcessStatusMessages();
    void Refresh(s3re::game::lobby::ChatMessageVector* messages);
    void SetZone(std::uint32_t zone);
    void ShowLobbyMessage(std::uintptr_t unused);
    void UpdatePrivateChatSlots();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, menu_page) == 0x16c);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, room_page) == 0x20c);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, chat_page) == 0x2ac);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, game_page) == 0x34c);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, private_page) == 0x3ec);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, spare_page) == 0x48c);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, message_view) == 0x578);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, server_list) == 0x9d0);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, zone_list) == 0x12b8);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, channel_list) == 0x1878);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, room_game_list) == 0x1fb8);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, chat_view) == 0x2608);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, player_list) == 0x2b70);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, private_button) == 0x322c);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, title) == 0x32b4);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, game_list) == 0x46d8);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, none_button) == 0x51a8);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, all_button) == 0x5228);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, group_list) == 0x52d0);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, info_view) == 0x5738);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, info_caption) == 0x5d48);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, channels) == 0x5da8);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, games) == 0x5dc4);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, groups) == 0x5de0);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, players) == 0x5dfc);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, private_chats) == 0x5e18);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, selection_position) == 0x5e34);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, group_name) == 0x5e38);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, banner_image) == 0x5e54);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, messages) == 0x5e80);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, idle_functor) == 0x5ea8);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, chat_command_functor) == 0x60a0);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, option_mask) == 0x5e9c);
static_assert(sizeof(void*) != 4 || offsetof(CLobbyDialog, leaving) == 0x5ea4);
static_assert(sizeof(void*) != 4 || sizeof(CLobbyDialog) == 0x60dc);

#pragma pack(pop)

}  // namespace s3re::game

#include "game/ui/lobby_dialog_methods.h"
