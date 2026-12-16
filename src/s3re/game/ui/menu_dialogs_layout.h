#pragma once

// The menus' large dialogs (Dirk\netdialogs.cpp), each up to its
// CScreenElement virtual base; the constructors are described in
// *_dialog_construct.cpp.

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/fileformats/map_file.h"
#include "msvc6/string.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::menus {
struct CDrawThread;
}

namespace s3re::game {
struct MenuSharedData;
}
namespace s3re::game::fileformats {
struct CMapFile;
}
namespace s3re::game::gfx {
struct CGraphicsData;
}
namespace s3re::game::menus {
struct CDrawThread;
}
namespace s3re::game::ui {
struct CEditControl;
struct CListBox;
struct CStaticText;
struct CTextButton;
}

namespace s3re::game {

#pragma pack(push, 1)

// CGameSetupDialog: a new game's map, teams and rules.
struct CGameSetupDialog {
    ui::CDialog base;  // 0x0000
    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c0
    s3re::game::MenuSharedData* shared;  // 0x00c4
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c8
    ui::CStaticText title;  // 0x00cc
    ui::CStaticText name_label;  // 0x0110
    ui::CEditControl name_edit;  // 0x0154
    std::uint8_t unk01c0[0x24];
    ui::CStaticText map_label;  // 0x01e4
    ui::CImageButton choose_map_button;  // 0x0228
    std::uint8_t unk0284[0x24];
    ui::CStaticText folder_label;  // 0x02a8
    ui::CStaticText map_folder_text;  // 0x02ec
    ui::CStaticText map_name_label;  // 0x0330
    ui::CStaticText map_name_text;  // 0x0374
    ui::CStaticText goods_label;  // 0x03b8
    std::uint8_t unk03fc[0x4];
    CDropdown goods_dropdown;  // 0x0400
    std::uint8_t unk0a68[0x24];
    ui::CStaticText timeout_label;  // 0x0a8c
    CDropdown timeout_dropdown;  // 0x0ad0
    std::uint8_t unk1138[0x24];
    ui::CTextButton fixed_setup_button;  // 0x115c team setup 2, variant 4
    std::uint8_t unk11cc[0x24];
    ui::CTextButton duel_button;  // 0x11f0 probably one player against one: team setup 1, variant 0
    std::uint8_t unk1260[0x24];
    ui::CTextButton clan_button;  // 0x1284 two teams picked by clan
    std::uint8_t unk12f4[0x24];
    ui::CTextButton amazons_button;  // 0x1318
    std::uint8_t unk1388[0x24];
    ui::CTextButton goods_objective_button;  // 0x13ac the goods objective ("NGO")
    std::uint8_t unk141c[0x24];
    ui::CStaticText teams_label;  // 0x1440
    ui::CStaticText setup_label;  // 0x1484
    CDropdown team_setup_dropdown;  // 0x14c8
    std::uint8_t unk1b30[0x28];
    CDropdown team_variant_dropdown;  // 0x1b58
    std::uint8_t unk21c0[0x24];
    ui::CStaticText players_label;  // 0x21e4
    ui::CStaticText team_count_label;  // 0x2228
    std::uint8_t unk226c[0x4];
    CUpDown team_count_updown;  // 0x2270
    std::uint8_t unk2478[0x3c];
    ui::CStaticText per_team_label;  // 0x24b4
    CUpDown humans_updown;  // 0x24f8 players per team
    std::uint8_t unk2700[0x3c];
    ui::CStaticText computers_label;  // 0x273c
    CUpDown computers_updown;  // 0x2780 computer players per team
    std::uint8_t unk2988[0x3c];
    ui::CStaticText team_list_label;  // 0x29c4
    ui::CListView team_list;  // 0x2a08
    std::uint8_t unk2f7c[0x48];
    ui::CTextButton cancel_button;  // 0x2fc4
    std::uint8_t unk3034[0x24];
    ui::CTextButton ok_button;  // 0x3058
    std::uint8_t unk30c8[0x28];
    std::uint8_t team_setup_functor[0x18];  // 0x30f0
    std::uint8_t choose_map_functor[0x18];  // 0x3108
    std::uint8_t team_count_functor[0x18];  // 0x3120
    std::uint8_t team_list_functor[0x18];  // 0x3138
    std::uint8_t ok_functor[0x18];  // 0x3150
    std::uint8_t cancel_functor[0x18];  // 0x3168
    std::uint8_t per_team_functor[0x18];  // 0x3180
    std::uint8_t game_type_functor[0x18];  // 0x3198
    s3re::game::fileformats::CMapFile* map_file;  // 0x31b0 of the chosen map
    std::uint8_t teams_locked;  // 0x31b4 settings fixed by the map or the host
    std::uint8_t humans_locked;  // 0x31b5 the players-per-team up-down disabled
    std::uint8_t computers_locked;  // 0x31b6 the computers-per-team up-down disabled
    std::uint8_t single_player;  // 0x31b7 not a multiplayer game (GameSettings::NewGame gets the opposite)
    std::uint32_t team_setup;  // 0x31b8 the team setup kind
    std::uint32_t team_variant;  // 0x31bc
    std::uint32_t max_players;  // 0x31c0 the map's player limit
    std::uint8_t ladder;  // 0x31c4 a ladder game (GameSettings +0x2a): the duel or the clan button is checked
    std::uint8_t by_clan;  // 0x31c5 GameSettings +0x2b
    std::uint8_t unk31c6[0x2];
    std::int32_t team_count;  // 0x31c8
    std::int32_t shown_team_count;  // 0x31cc the rows of team_list
    std::uint32_t humans_default;  // 0x31d0 humans per team for all teams
    std::uint32_t computers_default;  // 0x31d4
    std::uint32_t goods_choice;  // 0x31d8
    std::uint32_t timeout_choice;  // 0x31dc
    std::uint8_t random_amazons;  // 0x31e0 random races include the Amazons
    std::uint8_t map_needs_s3;  // 0x31e1
    std::uint8_t goods_objective;  // 0x31e2 GameSettings +0xcd
    std::uint8_t unk31e3[0x1];
    std::uint32_t ngo_minutes;  // 0x31e4 the goods objective's time-out
    watcom::PtrVector humans_per_team;  // 0x31e8 a vector of int
    std::uint32_t humans_grow;  // 0x3200 its growth step
    watcom::PtrVector computers_per_team;  // 0x3204 a vector of int
    std::uint32_t computers_grow;  // 0x321c its growth step
    msvc6::String map_folder;  // 0x3220
    msvc6::String map_name;  // 0x3230
    msvc6::String game_name;  // 0x3240
    std::uint8_t updating;  // 0x3250 UpdateControls runs: ignore the controls' messages
    std::uint8_t unk3251[0x3];
    std::uint8_t team_setups[0x74];  // 0x3254 WCValSkipListDict<int, String>: the map's own setups
    std::uint32_t team_setup_count;  // 0x32c8 its entry count
    std::uint32_t team_setups_key;  // 0x32cc
    msvc6::String team_setups_value;  // 0x32d0
    std::uint8_t unk32e0[0x4];

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t ApplyTeamSetup();
    std::uintptr_t Construct(std::uint32_t graphicsData, std::uint32_t drawThread, std::uint32_t sharedData, std::uint32_t singlePlayer, std::uint32_t mostDerived);
    std::uint32_t OnCancel(std::uint32_t arg2);
    std::uint32_t OnChooseMap(std::uintptr_t sender);
    std::uint32_t OnGameTypeButton(std::uint32_t sender);
    std::uint32_t OnOk(std::uint32_t arg2);
    std::uint32_t OnParentChanged(std::uint32_t shown);
    std::uint32_t OnPlayersPerTeamChanged(std::uint32_t sender);
    std::uint32_t OnTeamCountChanged(std::uint32_t arg2);
    std::uint32_t OnTeamListChanged(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4);
    std::uint32_t OnTeamSetupSelected(std::uint32_t element, std::uint32_t arg3);
    std::uint32_t ReadControls();
    std::uint32_t TeamRow(std::uint32_t team);
    std::uint32_t UpdateControls();
    std::uint32_t UpdateGameTypeOptions();
    std::uint32_t Validate();
    // </generated methods>
};
static_assert(offsetof(CGameSetupDialog, map_label) == 0x1e4);
static_assert(offsetof(CGameSetupDialog, folder_label) == 0x2a8);
static_assert(offsetof(CGameSetupDialog, goods_dropdown) == 0x400);
static_assert(offsetof(CGameSetupDialog, timeout_label) == 0xa8c);
static_assert(offsetof(CGameSetupDialog, fixed_setup_button) == 0x115c);
static_assert(offsetof(CGameSetupDialog, duel_button) == 0x11f0);
static_assert(offsetof(CGameSetupDialog, clan_button) == 0x1284);
static_assert(offsetof(CGameSetupDialog, amazons_button) == 0x1318);
static_assert(offsetof(CGameSetupDialog, goods_objective_button) == 0x13ac);
static_assert(offsetof(CGameSetupDialog, teams_label) == 0x1440);
static_assert(offsetof(CGameSetupDialog, team_variant_dropdown) == 0x1b58);
static_assert(offsetof(CGameSetupDialog, players_label) == 0x21e4);
static_assert(offsetof(CGameSetupDialog, team_count_updown) == 0x2270);
static_assert(offsetof(CGameSetupDialog, per_team_label) == 0x24b4);
static_assert(offsetof(CGameSetupDialog, computers_label) == 0x273c);
static_assert(offsetof(CGameSetupDialog, team_list_label) == 0x29c4);
static_assert(offsetof(CGameSetupDialog, cancel_button) == 0x2fc4);
static_assert(offsetof(CGameSetupDialog, ok_button) == 0x3058);
static_assert(offsetof(CGameSetupDialog, team_setup_functor) == 0x30f0);
static_assert(offsetof(CGameSetupDialog, team_count) == 0x31c8);
static_assert(offsetof(CGameSetupDialog, ngo_minutes) == 0x31e4);
static_assert(offsetof(CGameSetupDialog, team_setups) == 0x3254);
static_assert(sizeof(CGameSetupDialog) == 0x32e4);

// CMapSelectDialog: the "other maps" dialog of the game setup.
struct CMapSelectDialog {
    ui::CDialog base;  // 0x0000
    s3re::game::menus::CDrawThread* owner;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    ui::CTextButton tab_random;  // 0x00c8
    std::uint8_t unk0138[0x24];
    ui::CTextButton tab_single;  // 0x015c
    std::uint8_t unk01cc[0x24];
    ui::CTextButton tab_multi;  // 0x01f0
    std::uint8_t unk0260[0x24];
    ui::CTextButton tab_user;  // 0x0284
    std::uint8_t unk02f4[0x24];
    ui::CTextButton tab_saved;  // 0x0318
    std::uint8_t unk0388[0x24];
    ui::CTextButton cancel_button;  // 0x03ac
    std::uint8_t unk041c[0x24];
    ui::CTextButton ok_button;  // 0x0440
    std::uint8_t unk04b0[0x28];
    ui::CListBox map_list;  // 0x04d8
    std::uint8_t unk0910[0x2c];
    ui::CScreenGroup random_page;  // 0x093c
    std::uint8_t unk09bc[0x20];
    ui::CStaticText size_caption;  // 0x09dc
    CDropdown size_dropdown;  // 0x0a20
    std::uint8_t unk1088[0x24];
    ui::CStaticText detail_caption;  // 0x10ac
    CDropdown detail_dropdown;  // 0x10f0
    std::uint8_t unk1758[0x24];
    ui::CStaticText symmetry_caption;  // 0x177c
    CDropdown symmetry_dropdown;  // 0x17c0
    std::uint8_t unk1e28[0x24];
    ui::CStaticText seed_caption;  // 0x1e4c
    ui::CEditControl seed_edit;  // 0x1e90
    std::uint8_t unk1efc[0x24];
    ui::CScreenGroup saved_page;  // 0x1f20 the saved game's details
    std::uint8_t unk1fa0[0x20];
    ui::CStaticText saved_caption1;  // 0x1fc0
    ui::CStaticText saved_text1;  // 0x2004
    ui::CStaticText saved_caption2;  // 0x2048
    ui::CStaticText saved_text2;  // 0x208c
    ui::CStaticText saved_caption3;  // 0x20d0
    std::uint8_t unk2114[0x4];
    ui::CListBox player_list;  // 0x2118
    std::uint8_t unk2550[0x2c];
    watcom::VectorBase file_names;  // 0x257c of msvc6::String
    watcom::VectorBase shown_names;  // 0x2598 of msvc6::String
    std::uint8_t unk25b4[0x4];
    std::uint8_t tab_functor[0x18];  // 0x25b8
    std::uint8_t ok_functor[0x18];  // 0x25d0
    std::uint8_t cancel_functor[0x18];  // 0x25e8
    std::uint8_t select_functor[0x18];  // 0x2600
    std::int32_t map_type;  // 0x2618 the tab shown: 0 random, 1 single, 2 multi, 3 user, 4 saved multi
    msvc6::String directory;  // 0x261c
    msvc6::String map_name;  // 0x262c
    std::uint8_t unk263c;  // 0x263c
    std::uint8_t unk263d[0x3];
    msvc6::String unk2640;  // 0x2640
    s3re::game::fileformats::CMapFile* map_file;  // 0x2650
    std::uint32_t map2654;  // 0x2654
    std::uint8_t setup_chunk[8];  // 0x2658 the map file's chunk 1
    std::uint32_t chunk_map_type;  // 0x2660
    std::uint32_t unk2664;  // 0x2664
    std::uint8_t unk2668[0x10];
    fileformats::RandomMapChunk random_chunk;  // 0x2678 the settings of the random-map page
    std::uint8_t use_map2654;  // 0x2690 set by Cancel: hand back map2654, the map before
    std::uint8_t unk2691[0xb];

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(std::uintptr_t graphics, std::uint32_t owner, std::uint32_t showSavedTab, std::uint32_t mostDerived);
    std::uint32_t Draw(std::uint32_t surface, std::uint32_t a, std::uint32_t b);
    std::uint32_t FillMapList();
    std::uint32_t GetSelectedMap(s3re::msvc6::String* directory, s3re::msvc6::String* name, std::uint8_t* isType1, std::uintptr_t* map);
    std::uint32_t OnCancel(std::uint32_t arg2);
    std::uint32_t OnMapSelected(std::uint32_t arg2, std::uint32_t index);
    std::uint32_t OnOk(std::uint32_t arg2);
    std::uint32_t OnTabButton(std::uint32_t sender);
    std::uint32_t OpenSelectedMap();
    std::uint32_t SetCurrentMap(const s3re::msvc6::String* directory, const s3re::msvc6::String* name, std::uintptr_t map);
    std::uint32_t UpdateMapTypeTabs();
    // </generated methods>
};
static_assert(offsetof(CMapSelectDialog, tab_single) == 0x15c);
static_assert(offsetof(CMapSelectDialog, tab_multi) == 0x1f0);
static_assert(offsetof(CMapSelectDialog, tab_user) == 0x284);
static_assert(offsetof(CMapSelectDialog, tab_saved) == 0x318);
static_assert(offsetof(CMapSelectDialog, cancel_button) == 0x3ac);
static_assert(offsetof(CMapSelectDialog, ok_button) == 0x440);
static_assert(offsetof(CMapSelectDialog, map_list) == 0x4d8);
static_assert(offsetof(CMapSelectDialog, random_page) == 0x93c);
static_assert(offsetof(CMapSelectDialog, size_caption) == 0x9dc);
static_assert(offsetof(CMapSelectDialog, detail_caption) == 0x10ac);
static_assert(offsetof(CMapSelectDialog, symmetry_caption) == 0x177c);
static_assert(offsetof(CMapSelectDialog, seed_caption) == 0x1e4c);
static_assert(offsetof(CMapSelectDialog, saved_page) == 0x1f20);
static_assert(offsetof(CMapSelectDialog, saved_caption1) == 0x1fc0);
static_assert(offsetof(CMapSelectDialog, player_list) == 0x2118);
static_assert(offsetof(CMapSelectDialog, file_names) == 0x257c);
static_assert(offsetof(CMapSelectDialog, tab_functor) == 0x25b8);
static_assert(offsetof(CMapSelectDialog, unk2640) == 0x2640);
static_assert(offsetof(CMapSelectDialog, random_chunk) == 0x2678);
static_assert(sizeof(CMapSelectDialog) == 0x269c);

// CGameLaunchDialog: the waiting room before a multiplayer game.
struct CGameLaunchDialog {
    ui::CDialog base;  // 0x0000
    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c0
    s3re::game::MenuSharedData* shared;  // 0x00c4
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c8
    std::uint8_t in_lobby;  // 0x00cc a lobby game
    std::uint8_t hover;  // 0x00cd
    std::uint8_t show_colour;  // 0x00ce
    std::uint8_t unk00cf[0x1];
    ui::CListView player_list;  // 0x00d0
    std::uint8_t unk0644[0x48];
    ui::CImageButton race_button0;  // 0x068c
    std::uint8_t unk06e8[0x24];
    ui::CImageButton race_button1;  // 0x070c
    std::uint8_t unk0768[0x24];
    ui::CImageButton race_button2;  // 0x078c
    std::uint8_t unk07e8[0x24];
    ui::CImageButton race_button3;  // 0x080c
    std::uint8_t unk0868[0x24];
    ui::CImageButton race_button4;  // 0x088c
    std::uint8_t unk08e8[0x24];
    ui::CTextButton cancel_button;  // 0x090c
    std::uint8_t unk097c[0x24];
    ui::CTextButton warp_button;  // 0x09a0
    std::uint8_t unk0a10[0x24];
    ui::CTextButton start_button;  // 0x0a34
    std::uint8_t unk0aa4[0x24];
    ui::CStaticText status_text;  // 0x0ac8
    ui::CStaticText map_text;  // 0x0b0c
    ui::CStaticText goods_text;  // 0x0b50
    ui::CStaticText objective_text;  // 0x0b94
    std::uint8_t cancel_functor[0x18];  // 0x0bd8
    std::uint8_t start_functor[0x18];  // 0x0bf0
    std::uint8_t warp_functor[0x18];  // 0x0c08
    std::uint8_t idle_functor[0x18];  // 0x0c20
    std::uint8_t ready_functor[0x18];  // 0x0c38
    std::uint8_t chat_functor[0x18];  // 0x0c50
    std::uint8_t remove_functor[0x18];  // 0x0c68
    std::uint8_t close_slot_functor[0x18];  // 0x0c80
    std::uint8_t team_functor[0x18];  // 0x0c98
    std::uint8_t race_functor[0x18];  // 0x0cb0
    std::uint8_t hover_on_functor[0x18];  // 0x0cc8
    std::uint8_t hover_off_functor[0x18];  // 0x0ce0
    std::uint8_t unk0cf8[0x4];

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t CanStartGame();
    std::uint32_t CheckLobbyConnection();
    std::uintptr_t Construct(std::uint32_t graphicsData, std::uint32_t drawThread, std::uint32_t sharedData, std::uint32_t inLobby, std::uint32_t mostDerived);
    std::uint32_t OnCancel(std::uint32_t arg2);
    std::uint32_t OnChatCell(std::uint32_t arg2, std::uint32_t row, std::uint32_t cell);
    std::uint32_t OnCloseSlotCell(std::uint32_t arg2, std::uint32_t row, std::uint32_t arg4);
    std::uint32_t OnHoverOff(std::uint32_t arg2);
    std::uint32_t OnHoverOn(std::uint32_t arg2);
    std::uint32_t OnIdle(std::uint32_t arg2);
    std::uint32_t OnRaceButton(std::uint32_t sender);
    std::uint32_t OnReadyCell(std::uint32_t arg2, std::uint32_t row, std::uint32_t arg4);
    std::uint32_t OnRemovePlayerCell(std::uint32_t arg2, std::uint32_t row, std::uint32_t arg4);
    std::uint32_t OnStartGame(std::uint32_t arg2);
    std::uint32_t OnTeamCell(std::uint32_t column, std::uint32_t row, std::uint32_t c);
    std::uint32_t OnWarp(std::uint32_t arg2);
    std::int32_t PlayerIdForRow(std::uint32_t row);
    std::uint32_t UpdatePlayerList();
    // </generated methods>
};
static_assert(offsetof(CGameLaunchDialog, player_list) == 0xd0);
static_assert(offsetof(CGameLaunchDialog, race_button0) == 0x68c);
static_assert(offsetof(CGameLaunchDialog, race_button1) == 0x70c);
static_assert(offsetof(CGameLaunchDialog, race_button2) == 0x78c);
static_assert(offsetof(CGameLaunchDialog, race_button3) == 0x80c);
static_assert(offsetof(CGameLaunchDialog, race_button4) == 0x88c);
static_assert(offsetof(CGameLaunchDialog, cancel_button) == 0x90c);
static_assert(offsetof(CGameLaunchDialog, warp_button) == 0x9a0);
static_assert(offsetof(CGameLaunchDialog, start_button) == 0xa34);
static_assert(offsetof(CGameLaunchDialog, status_text) == 0xac8);
static_assert(sizeof(CGameLaunchDialog) == 0xcfc);

// CConnectionDialog: connection types, running games and their players.
struct CConnectionDialog {
    ui::CDialog base;  // 0x0000
    s3re::game::MenuSharedData* shared;  // 0x00c0
    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c4 constructor argument 2
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c8
    std::uint8_t background[0x24];  // 0x00cc a CStaticImage
    ui::CStaticText title;  // 0x00f0
    s3re::game::ui::CTextButton* search_button;  // 0x0134
    s3re::game::ui::CTextButton* new_game_button;  // 0x0138
    s3re::game::ui::CTextButton* join_button;  // 0x013c
    s3re::game::ui::CTextButton* cancel_button;  // 0x0140
    s3re::game::ui::CListBox* provider_list;  // 0x0144
    s3re::game::ui::CListBox* game_list;  // 0x0148
    s3re::game::ui::CListBox* player_list;  // 0x014c
    s3re::game::ui::CEditControl* name_edit;  // 0x0150
    s3re::game::ui::CEditControl* address_edit;  // 0x0154
    std::uint32_t captions[4];  // 0x0158 CStaticText*
    s3re::game::ui::CStaticText* address_label;  // 0x0168
    s3re::game::ui::CStaticText* status_text;  // 0x016c
    std::uint8_t provider_functor[0x18];  // 0x0170
    std::uint8_t game_functor[0x18];  // 0x0188
    std::uint8_t idle_functor[0x18];  // 0x01a0
    std::uint8_t search_functor[0x18];  // 0x01b8
    std::uint8_t new_game_functor[0x18];  // 0x01d0
    std::uint8_t join_functor[0x18];  // 0x01e8
    watcom::VectorBase sessions;  // 0x0200 the running sessions, 0x60 bytes each
    std::uint8_t unk021c[0x8];

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(std::uint32_t graphicsData, std::uint32_t arg2, std::uint32_t sharedData, std::uint32_t mostDerived);
    std::uint32_t OnGameSelected(std::uint32_t arg2, std::uint32_t index);
    std::uint32_t OnIdle(std::uint32_t arg2);
    std::uint32_t OnJoinGame(std::uint32_t sender);
    std::uint32_t OnNewGame(std::uint32_t arg2);
    std::uint32_t OnProviderSelected(std::uint32_t sender, std::int32_t index);
    std::uint32_t OnSearchGames(std::uint32_t arg2);
    // </generated methods>
};
static_assert(sizeof(CConnectionDialog) == 0x224);

// CLoadGameDialog: saved games and campaigns.
struct CLoadGameDialog {
    ui::CDialog base;  // 0x0000
    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    watcom::VectorBase names;  // 0x00c8 of msvc6::String
    watcom::VectorBase chunks;  // 0x00e4 of GameChunkDescription (0x120 bytes)
    watcom::VectorBase indices;  // 0x0100 of int: the campaign numbers
    std::uint8_t campaign_tab;  // 0x011c the campaigns are shown
    std::uint8_t unk011d[0x3];
    ui::CListView list;  // 0x0120
    std::uint8_t unk0694[0x48];
    ui::CTextButton load_button;  // 0x06dc
    std::uint8_t unk074c[0x24];
    ui::CStaticText title;  // 0x0770
    ui::CTextButton saved_games_button;  // 0x07b4
    std::uint8_t unk0824[0x24];
    ui::CTextButton campaigns_button;  // 0x0848
    std::uint8_t unk08b8[0x28];
    std::uint8_t select_functor[0x18];  // 0x08e0
    std::uint8_t tab_functor[0x18];  // 0x08f8
    std::uint8_t unk0910[0x4];

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(std::uint32_t graphicsData, std::uint32_t drawThread, std::uint32_t mostDerived);
    std::uint32_t FillCampaignList();
    std::uint32_t FillList();
    std::uint32_t FillSaveGameList();
    std::uint32_t OnEntryChosen(std::uint32_t arg2, std::int32_t index);
    std::uint32_t OnTabButton(std::uintptr_t sender);
    // </generated methods>
};
static_assert(offsetof(CLoadGameDialog, list) == 0x120);
static_assert(offsetof(CLoadGameDialog, load_button) == 0x6dc);
static_assert(offsetof(CLoadGameDialog, title) == 0x770);
static_assert(offsetof(CLoadGameDialog, campaigns_button) == 0x848);
static_assert(offsetof(CLoadGameDialog, select_functor) == 0x8e0);
static_assert(sizeof(CLoadGameDialog) == 0x914);

#pragma pack(pop)

}  // namespace s3re::game

#include "game/ui/game_setup_dialog_methods.h"
#include "game/ui/map_select_dialog_methods.h"
#include "game/ui/game_launch_dialog_methods.h"
#include "game/ui/connection_dialog_methods.h"
#include "game/ui/load_game_dialog_methods.h"
