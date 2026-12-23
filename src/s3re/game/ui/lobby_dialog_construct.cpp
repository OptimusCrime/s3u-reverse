// Menus::priv::CLobbyDialog::CLobbyDialog (0x0043e800; Dirk\LobbyDialogs.cpp;
// r20-part1): the constructor of the online lobby's main screen. thiscall
// (graphics, owner, shared, mostDerived) ret 0x10; EAX = this. The object
// is 0x60bc bytes before its CScreenElement virtual base; its destructor
// is ~CLobbyDialog 0x441850 (lobby_dialog_destroy.cpp), whose "this" is
// object + 0x60bc.
//
// The screen has seven pages (CScreenGroups at +0xcc..+0x48c, each filled
// with its controls): +0xcc the status page (a background image, a status
// surface, a text view and a 3-column list), +0x16c the side menu (five
// text buttons), +0x20c the room list (two list views and a "join"
// button with three captions), +0x2ac the chat (a list view, a text view,
// an edit line, buttons and "Help" / "Whisper" / "Ignore" with their
// tooltip texts), +0x34c the game list (filters as image buttons whose
// checked states come from the lobby option mask), +0x3ec the private
// chats; +0x48c is constructed but gets no children here. In order:
//
//   1. most derived: vbptrs +4 = 0x6570a4, +0x3c = 0x65709c, the virtual
//      base CScreenElement() 0x415610 at +0x60bc;
//   2. CDialog(rect {0, 0, 800, 600}, background, 0) 0x427850 with the
//      background GuiImagePointer(0x20013) of `graphics` (its result
//      written into the mostDerived argument's slot); +0xc0 = owner,
//      +0xc4 = graphics, +0xc8 = shared (the CMenuSharedData);
//   3. the controls (kControls, each with its rectangle
//      Lobby_ScaleBy4_44c450(local, l, t, r, b)), with three string
//      passes: the captions "Help", "Whisper", "Ignore" (CTextButton
//      0x41b470 with a std::string built from the text the way the
//      inlined string(const char*) does it, freed by an inlined erase and
//      _Tidy(1)) and an empty CStaticText caption (0x41c3e0, freed by an
//      inlined erase and an inlined free);
//   4. the lobby lists (inlined WCValVector constructors: four of
//      CGroup (10 * 0x11c bytes), CPlayer (10 * 0x54), CPrivateChat
//      (10 * 0x17c), CStatusMessage (10 * 0xc)), the string +0x5e38
//      (inlined default constructor: its allocator byte is a copy of the
//      original's spilled vector pointer, the low byte of this + 0x5e18),
//      the fields +0x5e3c..+0x5e50, Lobby::Init_5ebfb0 on +0x5e54, the
//      fields +0x5e6c..+0x5e78, +0x5e9c = GameConfig::LobbyValue68 (the
//      option mask), +0x5ea0 = 0, +0x5ea4 = 0;
//   5. the 22 member functors (+0x5ea8..+0x60a0, 0x18 apart, each
//      {vtable, this, handler, 0, 0}), the object's vtables and vtordisp,
//      +8 = the first functor;
//   6. the pages' children, list columns and lines, cell texts (texts
//      0x900b4..0x900b8 of `graphics`), tooltips, the button actions (the
//      functors) and flags, in the original's order (kept as code below);
//   7. under the shared data's lock CLobbyManager::SetOptionMask(the
//      option mask) on [shared + 0x164];
//   8. GameConfig::GetLobbyPair148(+0x5e54, +0x5e58), Lobby_sub_4489d0.
//
// The original's exception handling (funcinfo 0x63515f, states 0..0x86)
// destroys what was built when a callee throws, as the C++ compiler does
// for ours.
//
// Differences from the original (docs/todo/known-differences.md): the
// labels take their allocator bytes from stack addresses
// (ui_static_text.cpp); those of the local strings (copies of whatever the
// original's argument slot [esp+0x78] holds at that point) are 0 in ours;
// they reach no member (+0x5e38's is mirrored). CButton::SetChecked
// receives a bool in the low byte; the original pushes a whole register
// whose upper bytes are leftovers, ours pushes 0 / 1.

#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/texts.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_dialog_test_kit.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <iterator>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall SetStringMember10_4181f0(ui::CControl* self, void* edx, const msvc6::String* x);  // framework/string_members.cpp
std::uint32_t __fastcall Lobby_Init_5ebfb0(void* self, void* edx);  // framework/framework_helpers.cpp

namespace {

constexpr std::uint32_t kBackground = 0x20013;  // GUI picture
constexpr std::uint32_t kStyle = 0x20003;
constexpr std::uint32_t kMenuStyle = 0x2002b;
constexpr std::uint32_t kButtonGfx = 0x20001;
constexpr std::uint32_t kPageButtonGfx = 0x20002;
constexpr std::uint32_t kSendGfx = 0x20016;
constexpr std::uint32_t kCloseGfx = 0x2001b;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kFont = 0x24;

// ---- step 4: the lobby lists (inlined WCValVector constructors).

constexpr std::uint32_t kListCapacity = 10;
constexpr std::uint32_t kListGrowStep = 5;
constexpr std::uint32_t kStatusMessageBytes = 12;

// WCBareVectorBase<T>(10), then WCValVector<T>'s fields and vtable.
void ConstructList(watcom::VectorBase& list, std::uint32_t elementSize, std::uint32_t bareVtable,
                   std::uint32_t vtable) {
    list.unk04 = 0;
    list.vtable = bareVtable;
    list.capacity = kListCapacity;
    list.filled = 0;
    list.data = msvc6::GameOperatorNew(kListCapacity * elementSize);
    if (list.data == nullptr) {
        list.capacity = 0;
    }
    list.length = 0;
    list.grow = kListGrowStep;
    list.vtable = vtable;
}

// The game list's five columns (0x440eac..0x440f58, 0x4413bf..0x441465).
void AddGameColumns(ui::CListView& list) {
    list.AddColumnWithTextId(0x900dcu, 0u, 0xc8u, 0x20u, 0u);
    list.AddColumnWithTextId(0x900ddu, 0u, 0xc8u, 0x20u, 0u);
    list.AddColumnWithTextId(0x900deu, 0u, 0x28u, 0x21u, 0u);
    list.AddColumnWithTextId(0x900dfu, 0u, 0x50u, 0x21u, 0u);
    list.AddColumn(0u, 0x30u, 0u, 0u);
    for (std::uint32_t column = 0; column < 5; ++column) {
        list.SetColumnTooltip(column, 0x90110u);
    }
}

// Step 6, the status list's texts (0x4404de..0x4408c6).
void FillStatusList(gfx::CGraphicsData* graphics, ui::CListView& list) {
    static constexpr struct {
        std::uint32_t id, row, column;
    } kTitles[] = {{0x900b4, 0, 1}, {0x900b5, 0, 2}, {0x900b6, 2, 0}, {0x900b7, 4, 0}, {0x900b8, 5, 0}};
    for (const auto& title : kTitles) {
        list.SetCellText(title.row, title.column, TextCopy(graphics->TextAddress(title.id, kAll)).get());
    }
    static constexpr std::uint32_t kFormatted[][2] = {{0, 1}, {0, 2}, {2, 1}, {2, 2}, {4, 1}, {4, 2}, {5, 1}, {5, 2}};
    for (const auto& cell : kFormatted) {
        list.GetCellStaticText(cell[0], cell[1])->SetFormat(0x25u);
    }
}

void SetTooltipText(ui::CTextButton& button, const GameText& tip) {
    S3RE_CALL(0x004181f0, SetStringMember10_4181f0)(&button, nullptr, TextCopy(tip.c_str()).get());
}

}  // namespace

LobbyGroups::LobbyGroups() {
    ConstructList(*this, sizeof(lobby::Group), vtables::kWCBareVectorBase_CGroup, vtables::kWCValSortedVector_CGroup);
}
LobbyPlayers::LobbyPlayers() {
    ConstructList(*this, sizeof(lobby::Player), vtables::kWCBareVectorBase_LobbyPlayer,
                  vtables::kWCValSortedVector_LobbyPlayer);
}
LobbyPrivateChats::LobbyPrivateChats() {
    ConstructList(*this, sizeof(lobby::PrivateChat), vtables::kWCBareVectorBase_CPrivateChat,
                  vtables::kWCValOrderedVector_CPrivateChat);
}
LobbyMessages::LobbyMessages() {
    ConstructList(*this, kStatusMessageBytes, vtables::kWCBareVectorBase_CStatusMessage,
                  vtables::kWCValOrderedVector_CStatusMessage);
}
BannerImage::BannerImage() { S3RE_CALL(0x005ebfb0, Lobby_Init_5ebfb0)(this, nullptr); }

CLobbyDialog::CLobbyDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* owner, MenuSharedData* sharedData)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCLobbyDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCLobbyDialog))),
      CDialog(RECT{0, 0, 800, 600}, ui::build::GuiImage(graphicsData, kBackground)),
      menu_thread(owner),
      graphics(graphicsData),
      shared(sharedData),
      status_page(Place{Scaled(25, 0, 200, 150)}),
      menu_page(Place{Scaled(0, 0, 25, 150)}),
      room_page(Place{Scaled(25, 0, 200, 150)}),
      chat_page(Place{Scaled(25, 0, 200, 150)}),
      game_page(Place{Scaled(25, 0, 200, 150)}),
      private_page(Place{Scaled(25, 0, 200, 150)}),
      spare_page(Place{Scaled(25, 75, 200, 150)}),
      status_image(Place{Scaled(25, 0, 200, 150)}, 0x20015),
      banner(Place{Scaled(30, 5, 195, 30)}),
      message_view(Place{Scaled(30, 35, 115, 135)}, 0),
      server_list(Place{Scaled(125, 110, 195, 135)}, 0, 0x10),
      menu_image(Place{Scaled(0, 0, 25, 150)}, 0x20014),
      zone_buttons{{Place{Scaled(0, 0, 25, 12)}, 0x90097, 0, kMenuStyle},
        {Place{Scaled(0, 12, 25, 24)}, 0x90098, 0, kMenuStyle},
        {Place{Scaled(0, 24, 25, 36)}, 0x90099, 0, kMenuStyle},
        {Place{Scaled(0, 36, 25, 48)}, 0x9009a, 0, kMenuStyle}},
      exit_button(Place{Scaled(0, 138, 25, 150)}, 0x9009b, 0, 0x2002c),
      room_image(Place{Scaled(25, 0, 200, 150)}, 0x20016),
      zone_list(Place{Scaled(30, 11, 195, 37)}, 0, kAll),
      channel_list(Place{Scaled(30, 50, 195, 135)}, 0, kAll),
      create_group_button(Place{Scaled(165, 139, 195, 145)}, 0x90049, 0, kStyle),
      zones_caption(Place{Scaled(30, 5, 80, 11)}, 0x9004a, kFont),
      channels_caption(Place{Scaled(30, 44, 80, 50)}, 0x9004b, kFont),
      channel_caption2(Place{Scaled(86, 44, 195, 50)}, 0x9004c, kFont),
      chat_image(Place{Scaled(25, 0, 200, 150)}, 0x20017),
      room_game_list(Place{Scaled(30, 0, 195, 24)}, 4, kAll),
      room_message_button(Place{Scaled(5, 139, 30, 145)}, 0x90056, 0, kStyle),
      chat_view(Place{Scaled(30, 15, 145, 129)}, 0),
      chat_edit(Scaled(30, 129, 129, 135), &kNoCaption),
      chat_send_button(Place{Scaled(129, 129, 135, 135)}, 0, kSendGfx, 0, 1, kAll),
      player_list(Place{Scaled(145, 15, 195, 129)}, 0, kAll),
      hidden_button(Place{Scaled(189, 139, 195, 145)}, 0, kAll, 0, 1, kAll),
      private_chat_button(Place{Scaled(169, 139, 175, 145)}, 0, 0x2001a, 0, 1, kAll),
      private_button(Place{Scaled(179, 139, 185, 145)}, 1, 0x20000, 0x20001, kAll, kAll),
      title(Place{Scaled(5, 5, 195, 11)}, 0x90087, kFont),
      splitter_h(Place{Scaled(1, 2, 3, 4)}, 0x20001),
      splitter_v(Place{Scaled(1, 2, 3, 4)}, 0x20000),
      help_button(Place{Scaled(145, 129, 161, 135)}, TextCopy(texts::kLobbyHelp.c_str()).get(), 0, kButtonGfx),
      whisper_button(Place{Scaled(162, 129, 178, 135)}, TextCopy(texts::kLobbyWhisper.c_str()).get(), 0, kButtonGfx),
      ignore_button(Place{Scaled(179, 129, 195, 135)}, TextCopy(texts::kLobbyIgnore.c_str()).get(), 0, kButtonGfx),
      private_view0(Place{Scaled(30, 80, 80, 134)}, 0),
      private_view1(Place{Scaled(87, 80, 137, 134)}, 0),
      private_view2(Place{Scaled(145, 80, 195, 134)}, 0),
      private_edits{{Scaled(30, 134, 74, 140), &kNoCaption},
        {Scaled(87, 134, 131, 140), &kNoCaption},
        {Scaled(145, 134, 189, 140), &kNoCaption}},
      private_send_buttons{{Place{Scaled(74, 134, 80, 140)}, 0, kSendGfx, 0, 1, kAll},
        {Place{Scaled(131, 134, 137, 140)}, 0, kSendGfx, 0, 1, kAll},
        {Place{Scaled(189, 134, 195, 140)}, 0, kSendGfx, 0, 1, kAll}},
      private_close_buttons{{Place{Scaled(25, 75, 31, 81)}, 0, kCloseGfx, 0, 1, kAll},
        {Place{Scaled(25, 75, 31, 81)}, 0, kCloseGfx, 0, 1, kAll},
        {Place{Scaled(25, 75, 31, 81)}, 0, kCloseGfx, 0, 1, kAll}},
      game_image(Place{Scaled(25, 0, 200, 150)}, 0x20018),
      game_list(Place{Scaled(30, 22, 195, 135)}, 4, kAll),
      game_message_button(Place{Scaled(165, 139, 195, 145)}, 0x90056, 0, kStyle),
      filter_buttons{{Place{Scaled(30, 5, 42, 17)}, 1, 0x20020, 0, 1, kAll},
        {Place{Scaled(42, 5, 54, 17)}, 1, 0x20021, 0, 1, kAll},
        {Place{Scaled(54, 5, 66, 17)}, 1, 0x20022, 0, 1, kAll},
        {Place{Scaled(66, 5, 78, 17)}, 1, 0x20023, 0, 1, kAll},
        {Place{Scaled(78, 5, 90, 17)}, 1, 0x20024, 0, 1, kAll},
        {Place{Scaled(90, 5, 102, 17)}, 1, 0x20025, 0, 1, kAll},
        {Place{Scaled(102, 5, 114, 17)}, 1, 0x20026, 0, 1, kAll},
        {Place{Scaled(114, 5, 126, 17)}, 1, 0x20027, 0, 1, kAll},
        {Place{Scaled(126, 5, 138, 17)}, 1, 0x20028, 0, 1, kAll}},
      none_button(Place{Scaled(183, 5, 195, 17)}, 0, 0x2002a, 0, 1, kAll),
      all_button(Place{Scaled(171, 5, 183, 17)}, 0, 0x20029, 0, 1, kAll),
      private_image(Place{Scaled(25, 0, 200, 150)}, 0x20019),
      group_list(Scaled(30, 5, 80, 35), 0),
      info_view(Place{Scaled(30, 40, 195, 135)}, 0),
      next_button(Place{Scaled(140, 15, 165, 25)}, 0x9004e, 0, kPageButtonGfx),
      previous_button(Place{Scaled(110, 15, 135, 25)}, 0x9004d, 0, kPageButtonGfx),
      last_button(Place{Scaled(170, 15, 195, 25)}, 0x9004f, 0, kPageButtonGfx),
      info_caption(Place{Scaled(110, 29, 195, 35)}, TextCopy(texts::kEmpty.c_str()).get(), kFont),
      group_name(msvc6::AllocatorByteFrom(&private_chats)),
      selected(kAll),
      first_shown(kAll),
      shown_offset(0),
      download(nullptr),
      slot_ids{kAll, kAll, kAll},
      option_mask(g_config.get().LobbyValue68()),
      default_send_button(nullptr),
      leaving(0),
      idle_functor(this, S3RE_CALL(0x004465e0, ui::CLobbyDialog_OnIdle)),
      zone_functor(this, S3RE_CALL(0x004424a0, ui::CLobbyDialog_OnZoneButton)),
      exit_functor(this, S3RE_CALL(0x004427c0, CLobbyDialog_OnExitButton)),
      leave_functor(this, S3RE_CALL(0x004427e0, ui::CLobbyDialog_OnLeaveButton)),
      create_group_functor(this, S3RE_CALL(0x00442fb0, ui::CLobbyDialog_CreateGroup)),
      show_message_functor(this, S3RE_CALL(0x00443340, ui::CLobbyDialog_ShowLobbyMessage)),
      send_chat_functor(this, S3RE_CALL(0x00443de0, ui::CLobbyDialog_OnSendChat)),
      move_selection_functor(this, S3RE_CALL(0x00445f90, CLobbyDialog_OnMoveSelectionButton)),
      room_cell_functor(this, S3RE_CALL(0x00442a30, CLobbyDialog_OnRoomListCell)),
      join_group_functor(this, S3RE_CALL(0x00442c90, ui::CLobbyDialog_JoinGroupAt)),
      join_game_functor(this, S3RE_CALL(0x004435f0, ui::CLobbyDialog_OnJoinGame)),
      chat_player_selection_functor(this, S3RE_CALL(0x004449a0, ui::CLobbyDialog_OnChatPlayerSelection)),
      chat_player_cell_functor(this, S3RE_CALL(0x004440d0, CLobbyDialog_OnChatPlayerCell)),
      chat_player_selected_functor(this, S3RE_CALL(0x004447a0, CLobbyDialog_OnChatPlayerSelected)),
      group_cell_functor(this, S3RE_CALL(0x00445d30, CLobbyDialog_OnGroupListCell)),
      option_functor(this, S3RE_CALL(0x00444b40, ui::CLobbyDialog_OnOptionBox)),
      private_chat_functor(this, S3RE_CALL(0x00444f50, ui::CLobbyDialog_OnPrivateChatButton)),
      private_chat_send_functor(this, S3RE_CALL(0x00445700, ui::CLobbyDialog_OnPrivateChatSend)),
      edit_activated_functor(this, S3RE_CALL(0x00443d10, CLobbyDialog_OnEditActivated)),
      close_private_chat_functor(this, S3RE_CALL(0x00445bf0, CLobbyDialog_OnClosePrivateChat)),
      private_chat_invite_functor(this, S3RE_CALL(0x004453d0, CLobbyDialog_OnPrivateChatInvite)),
      chat_command_functor(this, S3RE_CALL(0x00446270, ui::CLobbyDialog_OnChatCommandButton)) {
    S3RE_PART_FUNCTION("@CLobbyDialog_ConstructPart@24");
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCLobbyDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCLobbyDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCLobbyDialog_element);
    timer_functor = &idle_functor;

    // Step 6: the status page (0x440443..0x4409cd).
    message_view.Element()->SetFlag1F(1);
    server_list.Element()->SetFlag1F(1);
    server_list.AddColumn(0u, 0x78u, 0x20u, 0u);
    server_list.AddColumn(0u, 0x50u, 0x20u, 0u);
    server_list.AddColumn(0u, 0x50u, 0x20u, 0u);
    for (int k = 0; k < 2; ++k) {
        server_list.AddLine(0x10u, 0u);
        server_list.AddLine(8u, 1u);
    }
    server_list.AddLine(0x10u, 0u);
    server_list.AddLine(0x10u, 0u);
    FillStatusList(graphics, server_list);
    status_page.AddChild(&status_image);
    status_page.AddChild(&banner);
    status_page.AddChild(message_view.Element());
    status_page.AddChild(server_list.Element());

    // The side menu (0x4409cf..0x440a89).
    menu_page.AddChild(&menu_image);
    menu_page.AddChild(zone_buttons[0].Element());
    menu_page.AddChild(zone_buttons[1].Element());
    menu_page.AddChild(zone_buttons[2].Element());
    menu_page.AddChild(zone_buttons[3].Element());
    menu_page.AddChild(exit_button.Element());
    for (auto& button : zone_buttons) {
        button.click_functor = &zone_functor;
    }
    exit_button.click_functor = &exit_functor;

    // The room page (0x440abd..0x440bfe).
    room_page.AddChild(&room_image);
    room_page.AddChild(zone_list.Element());
    room_page.AddChild(channel_list.Element());
    room_page.AddChild(create_group_button.Element());
    room_page.AddChild(&zones_caption);
    room_page.AddChild(&channels_caption);
    room_page.AddChild(&channel_caption2);
    zone_list.AddColumn(0u, 0xc8u, 0x20u, 0u);
    zone_list.AddColumn(0u, 0x1ccu, 0x20u, 0u);
    zone_list.SetTooltipTextId(0x90113u);
    channel_list.AddColumn(0u, 0xc8u, 0x20u, 0u);
    channel_list.AddColumn(0u, 0x18u, 0x20u, 0u);
    channel_list.AddColumn(0u, 0x1b4u, 0x20u, 0u);
    channel_list.SetTooltipTextId(0x90114u);
    zone_list.Element()->SetFlag1F(1);
    channel_list.Element()->SetFlag1F(1);
    zone_list.selection_listener = &room_cell_functor;
    channel_list.selection_listener = &join_group_functor;
    create_group_button.click_functor = &create_group_functor;

    // The chat page (0x440c2b..0x440f87).
    chat_page.AddChild(&chat_image);
    chat_page.AddChild(room_message_button.Element());
    chat_page.AddChild(chat_view.Element());
    chat_page.AddChild(chat_edit.Element());
    chat_page.AddChild(chat_send_button.Element());
    chat_page.AddChild(player_list.Element());
    chat_page.AddChild(help_button.Element());
    chat_page.AddChild(whisper_button.Element());
    chat_page.AddChild(ignore_button.Element());
    chat_page.AddChild(&title);
    chat_view.Element()->SetFlag1F(1);
    chat_edit.Element()->SetFlag1F(1);
    player_list.Element()->SetFlag1F(1);
    room_game_list.Element()->SetFlag1F(1);
    title.SetFormat(0x25u);
    title.SetFontType(7u);
    chat_view.SetMaxLines(100u);
    chat_edit.clear_on_delete = 1;
    chat_edit.SetMaxLength(255u);
    SetTooltipText(help_button, texts::kLobbyHelpTip);
    SetTooltipText(whisper_button, texts::kLobbyWhisperTip);
    SetTooltipText(ignore_button, texts::kLobbyIgnoreTip);
    room_game_list.Element()->SetFlag1F(1);
    AddGameColumns(room_game_list);
    player_list.AddColumn(0u, 0x8cu, 0x20u, 0u);
    player_list.AddColumn(0u, 0x3cu, 0x20u, 0u);
    player_list.SetColumnTooltip(0u, 0x90111u);
    room_message_button.click_functor = &show_message_functor;
    room_game_list.selection_listener = &join_game_functor;
    chat_edit.change_functor = &edit_activated_functor;
    chat_send_button.click_functor = &send_chat_functor;
    chat_send_button.SetTooltipTextId(0x90112u);
    player_list.selection_listener = &chat_player_cell_functor;
    player_list.activate_listener = &chat_player_selected_functor;
    player_list.scroll_listener = &chat_player_selection_functor;
    private_chat_button.click_functor = &private_chat_functor;
    private_button.click_functor = &private_chat_invite_functor;
    help_button.click_functor = &chat_command_functor;
    whisper_button.click_functor = &chat_command_functor;
    ignore_button.click_functor = &chat_command_functor;
    for (auto& edit : private_edits) {
        edit.SetMaxLength(255u);
    }

    // The game page (0x441050..0x4414e0).
    for (auto& control : private_send_buttons) {
        control.click_functor = &private_chat_send_functor;
    }
    for (auto& control : private_edits) {
        control.change_functor = &edit_activated_functor;
    }
    game_page.AddChild(&game_image);
    game_page.AddChild(game_list.Element());
    game_page.AddChild(game_message_button.Element());
    for (auto& filter : filter_buttons) {
        game_page.AddChild(filter.Element());
    }
    game_page.AddChild(all_button.Element());
    game_page.AddChild(none_button.Element());
    // The filters' checked states: bits 0, 0 (sic: the second filter also
    // reads bit 0), 2, 3, .., 8 of the option mask.
    static constexpr std::uint32_t kFilterBits[] = {0, 0, 2, 3, 4, 5, 6, 7, 8};
    for (std::size_t k = 0; k < std::size(kFilterBits); ++k) {
        const bool checked = ((option_mask >> kFilterBits[k]) & 1) != 0;
        filter_buttons[k].SetChecked(static_cast<std::uint32_t>(checked));
    }
    for (std::size_t k = 0; k < std::size(kFilterBits); ++k) {
        filter_buttons[k].SetTooltipTextId(static_cast<std::uint32_t>(0x90102 + k));
    }
    all_button.SetTooltipTextId(0x9010bu);
    none_button.SetTooltipTextId(0x9010cu);
    AddGameColumns(game_list);
    game_list.Element()->SetFlag1F(1);
    game_message_button.click_functor = &show_message_functor;
    game_list.selection_listener = &join_game_functor;
    for (auto& filter : filter_buttons) {
        filter.click_functor = &option_functor;
    }
    all_button.click_functor = &option_functor;
    none_button.click_functor = &option_functor;

    // Step 7 (0x4414e6..0x44151b).
    WithSharedLock(shared, [this] { shared->lobby_manager->SetOptionMask(option_mask); });

    // The private chat page (0x441520..0x44162e).
    private_page.AddChild(&private_image);
    private_page.AddChild(group_list.Element());
    private_page.AddChild(info_view.Element());
    private_page.AddChild(previous_button.Element());
    private_page.AddChild(next_button.Element());
    private_page.AddChild(last_button.Element());
    private_page.AddChild(&info_caption);
    group_list.Element()->SetFlag1F(1);
    group_list.SetTooltipTextId(0x9010fu);
    info_view.Element()->SetFlag1F(1);
    previous_button.click_functor = &move_selection_functor;
    next_button.click_functor = &move_selection_functor;
    last_button.click_functor = &move_selection_functor;
    group_list.listener = &group_cell_functor;

    // Step 8.
    g_config.get().GetLobbyPair148(&banner_image.id, &banner_image.second);
    LoadBanner();
}

}  // namespace s3re::game

namespace s3re::game::ui {

extern "C" CLobbyDialog* __fastcall CLobbyDialog_ConstructPart(CLobbyDialog* self, void* edx,
                                                               gfx::CGraphicsData* graphics, menus::CDrawThread* owner,
                                                               MenuSharedData* shared,
                                                               std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the online lobby's main screen: its seven pages (status,
// side menu, rooms, chat, games with their filters, private chats) with
// all their controls, the lobby's lists and the button handlers, then
// passes the stored lobby options on to the lobby manager.
s3re::game::CLobbyDialog* __fastcall CLobbyDialog_Construct(CLobbyDialog* dialog, void*, gfx::CGraphicsData* graphics,
                                                            menus::CDrawThread* owner, MenuSharedData* shared,
                                                            std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CLobbyDialog_ConstructPart(dialog, nullptr, graphics, owner, shared, mostDerived);
    });
}

S3RE_HOOK(0x0043e800, CLobbyDialog_Construct, decltype(&CLobbyDialog_Construct), Original_CLobbyDialog_Construct,
          CLobbyDialog_Construct);

#if S3RE_WITH_TESTS
namespace {

namespace kit = ui::kit;

constexpr int kRecordedCalls = 480;  // about as many as a construction makes

std::uint32_t __fastcall CellTextStub(std::uint32_t self, void*, std::uint32_t row, std::uint32_t column,
                                      const msvc6::String* text) {
    const std::uint32_t cell[] = {row, column};
    kit::Record(0x004245c0, self, cell, 2, false);
    return kit::RecordText(0x004245c0, self, *text);
}
// The banner's description: its name is destroyed when the dialog's constructor throws.
std::uint32_t __fastcall BannerStub(game::lobby::ImageDescription* self, void*) {
    msvc6::detail::Clear(&self->name);
    return kit::Record(0x005ebfb0, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self)), nullptr, 0);
}
// The cells' labels: not built, only passed on to CStaticText::SetFormat.
std::uint32_t __fastcall CellStub(std::uint32_t self, void*, std::uint32_t row, std::uint32_t column) {
    const std::uint32_t cell[] = {row, column};
    kit::Record(0x00424f10, self, cell, 2, false);
    return static_cast<std::uint32_t>(kit::Current().base + kit::kLobbyLabel);
}

void Compare(test::Context& ctx, decltype(&CLobbyDialog_Construct) ours, int cases) {
    const kit::LobbyStubs lobbyStubs;
    kit::Stubs stubs;
    stubs.This<0x00423ab0, 4>()    // CListView::AddColumn
        .This<0x00423d30, 5>()     // CListView::AddColumnWithTextId
        .This<0x00423fe0, 2>()     // CListView::SetColumnTooltip
        .This<0x004240f0, 2>()     // CListView::AddLine
        .This<0x00413b60, 0>()     // GameConfig::LobbyValue68
        .This<0x00413b80, 2>()     // GameConfig::GetLobbyPair148
        .This<0x00457030, 1>()     // CLobbyManager::SetOptionMask
        .This<0x004489d0, 0>();    // CLobbyDialog::LoadBanner
    const test::ScopedJump cellText(0x004245c0, reinterpret_cast<const void*>(&CellTextStub));
    const test::ScopedJump banner(0x005ebfb0, reinterpret_cast<const void*>(&BannerStub));
    const test::ScopedJump cell(0x00424f10, reinterpret_cast<const void*>(&CellStub));
    const auto with = [](decltype(&CLobbyDialog_Construct) fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            auto* const dialog = reinterpret_cast<CLobbyDialog*>(base + kit::kLobbyThis);
            kit::g_dialogRun.salt = r.Next32();
            const std::uint32_t mostDerived = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
            if (r.Chance(1, 4)) {
                static constexpr std::uint32_t kSizes[] = {
                    10 * sizeof(game::lobby::Group), 10 * sizeof(game::lobby::Player),
                    10 * sizeof(game::lobby::PrivateChat), 120};
                kit::g_dialogRun.failingSize = kSizes[r.Below(4)];
            } else if (r.Chance(1, 2)) {  // (one exception per run)
                kit::g_dialogRun.throwAt = static_cast<int>(r.Below(kRecordedCalls));
            }
            std::uint32_t result = 0;
            const std::uint32_t threw = kit::CatchingDialog([&] {
                result = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                    fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(base + kit::kLobbyShared - 0x20),
                       reinterpret_cast<menus::CDrawThread*>(base + kit::kLobbyShared - 0x10),
                       reinterpret_cast<MenuSharedData*>(base + kit::kLobbyShared), mostDerived)));
            });
            for (CStaticText* const label : {&dialog->zones_caption, &dialog->channels_caption,
                                             &dialog->channel_caption2, &dialog->title, &dialog->info_caption}) {
                label->text.allocator = 0;  // a stack byte, see above
            }
            return threw != 0 ? threw : result;
        };
    };
    kit::CompareLobbyDialog(
        ctx, "CLobbyDialog", cases,
        [](test::Rng&, std::uint8_t* b) {  // (when not most derived: the caller's vbtables)
            kit::Put(b, kit::kLobbyThis + kVbptrOffset, vbtables::kCLobbyDialog);
            kit::Put(b, kit::kLobbyThis + kit::kGroupVbptr, vbtables::kCLobbyDialog_group);
        },
        with(Original_CLobbyDialog_Construct), with(ours), &kit::DialogEffect);
}

// Wrong: the second filter reads bit 1 (the "obvious" order).
CLobbyDialog* __fastcall WrongConstruct(CLobbyDialog* self, void* edx, gfx::CGraphicsData* graphics,
                                        menus::CDrawThread* owner, MenuSharedData* shared, std::uint32_t mostDerived) {
    CLobbyDialog_Construct(self, edx, graphics, owner, shared, mostDerived);
    self->filter_buttons[1].checked = static_cast<std::uint8_t>((self->option_mask >> 1) & 1);
    return self;
}

}  // namespace

S3RE_TEST(LobbyDialogConstruct_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CLobbyDialog_Construct, 600);
    S3RE_EXPECT(kit::g_dialogsThrown > 150);
}

S3RE_TEST(LobbyDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 60);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
