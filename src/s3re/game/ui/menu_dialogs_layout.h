#pragma once

// The menus' large dialogs (Dirk\netdialogs.cpp), each up to its
// CScreenElement virtual base; the constructors are described in
// *_dialog_construct.cpp.

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/fileformats/map_file.h"
#include "game/framework/running_session.h"
#include "game/fileformats/savegame_chunks.h"
#include "msvc6/string.h"
#include "watcom/ptr_vector.h"
#include "watcom/skip_list.h"
#include "watcom/value_skip_list.h"
#include "watcom/value_vectors.h"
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
}  // namespace s3re::game::ui

namespace s3re::game {

// CGameSetupDialog: a new game's map, teams and rules.
struct CGameSetupDialog : ui::CDialog {
    CGameSetupDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                     std::uint32_t singlePlayer);                    // 0x484410
    virtual ~CGameSetupDialog() noexcept(false);                     // 0x486950
    std::uint32_t OnParentChanged(std::uint32_t attached) override;  // slot 26: 0x486e60

    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c0
    s3re::game::MenuSharedData* shared;           // 0x00c4
    s3re::game::gfx::CGraphicsData* graphics;     // 0x00c8
    ui::CStaticText title;                        // 0x00cc
    ui::CStaticText name_label;                   // 0x0110
    ui::CEditControl name_edit;                   // 0x0154
    ui::CStaticText map_label;                    // 0x01e4
    ui::CImageButton choose_map_button;           // 0x0228
    ui::CStaticText folder_label;                 // 0x02a8
    ui::CStaticText map_folder_text;              // 0x02ec
    ui::CStaticText map_name_label;               // 0x0330
    ui::CStaticText map_name_text;                // 0x0374
    ui::CStaticText goods_label;                  // 0x03b8
    std::uint8_t unk03fc[0x4];
    CDropdown goods_dropdown;                // 0x0400
    ui::CStaticText timeout_label;           // 0x0a8c
    CDropdown timeout_dropdown;              // 0x0ad0
    ui::CTextButton fixed_setup_button;      // 0x115c team setup 2, variant 4
    ui::CTextButton duel_button;             // 0x11f0 probably one player against one: team setup 1, variant 0
    ui::CTextButton clan_button;             // 0x1284 two teams picked by clan
    ui::CTextButton amazons_button;          // 0x1318
    ui::CTextButton goods_objective_button;  // 0x13ac the goods objective ("NGO")
    ui::CStaticText teams_label;             // 0x1440
    ui::CStaticText setup_label;             // 0x1484
    CDropdown team_setup_dropdown;           // 0x14c8
    std::uint8_t unk1b54[0x4];
    CDropdown team_variant_dropdown;   // 0x1b58
    ui::CStaticText players_label;     // 0x21e4
    ui::CStaticText team_count_label;  // 0x2228
    std::uint8_t unk226c[0x4];
    CUpDown team_count_updown;        // 0x2270
    ui::CStaticText per_team_label;   // 0x24b4
    CUpDown humans_updown;            // 0x24f8 players per team
    ui::CStaticText computers_label;  // 0x273c
    CUpDown computers_updown;         // 0x2780 computer players per team
    ui::CStaticText team_list_label;  // 0x29c4
    ui::CListView team_list;          // 0x2a08
    ui::CTextButton cancel_button;    // 0x2fc4
    ui::CTextButton ok_button;        // 0x3058
    std::uint8_t unk30ec[0x4];
    ui::CSelectFunctor<CGameSetupDialog> team_setup_functor;   // 0x30f0
    ui::CDefaultFunctor<CGameSetupDialog> choose_map_functor;  // 0x3108
    ui::CDefaultFunctor<CGameSetupDialog> team_count_functor;  // 0x3120
    ui::CListViewFunctor<CGameSetupDialog> team_list_functor;  // 0x3138
    ui::CDefaultFunctor<CGameSetupDialog> ok_functor;          // 0x3150
    ui::CDefaultFunctor<CGameSetupDialog> cancel_functor;      // 0x3168
    ui::CDefaultFunctor<CGameSetupDialog> per_team_functor;    // 0x3180
    ui::CDefaultFunctor<CGameSetupDialog> game_type_functor;   // 0x3198
    s3re::game::fileformats::CMapFile* map_file;               // 0x31b0 of the chosen map
    std::uint8_t teams_locked;                                 // 0x31b4 settings fixed by the map or the host
    std::uint8_t humans_locked;                                // 0x31b5 the players-per-team up-down disabled
    std::uint8_t computers_locked;                             // 0x31b6 the computers-per-team up-down disabled
    std::uint8_t single_player;  // 0x31b7 not a multiplayer game (GameSettings::NewGame gets the opposite)
    std::uint32_t team_setup;    // 0x31b8 the team setup kind
    std::uint32_t team_variant;  // 0x31bc
    std::uint32_t max_players;   // 0x31c0 the map's player limit
    std::uint8_t ladder;         // 0x31c4 a ladder game (GameSettings +0x2a): the duel or the clan button is checked
    std::uint8_t by_clan;        // 0x31c5 GameSettings +0x2b
    std::uint8_t unk31c6[0x2];
    std::int32_t team_count;          // 0x31c8
    std::int32_t shown_team_count;    // 0x31cc the rows of team_list
    std::uint32_t humans_default;     // 0x31d0 humans per team for all teams
    std::uint32_t computers_default;  // 0x31d4
    std::uint32_t goods_choice;       // 0x31d8
    std::uint32_t timeout_choice;     // 0x31dc
    std::uint8_t random_amazons;      // 0x31e0 random races include the Amazons
    std::uint8_t map_needs_s3;        // 0x31e1
    std::uint8_t goods_objective;     // 0x31e2 GameSettings +0xcd
    std::uint8_t unk31e3[0x1];
    std::uint32_t ngo_minutes;                           // 0x31e4 the goods objective's time-out
    watcom::WCValOrderedVector<int> humans_per_team;     // 0x31e8 (its growth step at 0x3200)
    watcom::WCValOrderedVector<int> computers_per_team;  // 0x3204 (its growth step at 0x321c)
    msvc6::String map_folder;                            // 0x3220
    msvc6::String map_name;                              // 0x3230
    msvc6::String game_name;                             // 0x3240
    std::uint8_t updating;                               // 0x3250 UpdateControls runs: ignore the controls' messages
    std::uint8_t unk3251[0x3];
    watcom::WCValSkipListDict<int, msvc6::String> team_setups;  // 0x3254 the map's own setups

    void ApplyTeamSetup();
    void ReadControls();
    std::uint32_t TeamRow(std::uint32_t team);
    std::uint32_t UpdateControls();
    void UpdateGameTypeOptions();
    std::uint32_t Validate();

    void OnCancel(ui::CScreenElement* arg1);
    std::uint32_t OnChooseMap(const ui::CScreenElement* sender);
    std::uint32_t OnGameTypeButton(ui::CScreenElement* sender);
    void OnOk(ui::CScreenElement* arg1);
    std::uint32_t OnPlayersPerTeamChanged(ui::CScreenElement* sender);
    std::uint32_t OnTeamCountChanged(ui::CScreenElement* arg1);
    std::uint32_t OnTeamListChanged(ui::CScreenElement* arg1, std::uint32_t arg2, std::uint32_t arg3);
    std::uint32_t OnTeamSetupSelected(ui::CScreenElement* element, std::uint32_t arg2);

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, map_label) == 0x1e4);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, folder_label) == 0x2a8);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, goods_dropdown) == 0x400);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, timeout_label) == 0xa8c);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, fixed_setup_button) == 0x115c);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, duel_button) == 0x11f0);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, clan_button) == 0x1284);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, amazons_button) == 0x1318);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, goods_objective_button) == 0x13ac);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, teams_label) == 0x1440);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, team_variant_dropdown) == 0x1b58);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, players_label) == 0x21e4);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, team_count_updown) == 0x2270);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, per_team_label) == 0x24b4);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, computers_label) == 0x273c);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, team_list_label) == 0x29c4);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, cancel_button) == 0x2fc4);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, ok_button) == 0x3058);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, team_setup_functor) == 0x30f0);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, team_count) == 0x31c8);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, ngo_minutes) == 0x31e4);
static_assert(sizeof(void*) != 4 || offsetof(CGameSetupDialog, team_setups) == 0x3254);
static_assert(sizeof(void*) != 4 || sizeof(CGameSetupDialog) == 0x3304);

// CMapSelectDialog: the "other maps" dialog of the game setup.
struct CMapSelectDialog : ui::CDialog {
    // 0x47fea0
    CMapSelectDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread, std::uint32_t showSavedTab);
    virtual ~CMapSelectDialog() noexcept(false);  // 0x4816f0
    // slot 10: 0x484260
    std::uint32_t Draw(framework::CSurface* surface, const PixelRect* clip, const PixelRect* b) override;

    s3re::game::menus::CDrawThread* owner;     // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    ui::CTextButton tab_random;                // 0x00c8
    ui::CTextButton tab_single;                // 0x015c
    ui::CTextButton tab_multi;                 // 0x01f0
    ui::CTextButton tab_user;                  // 0x0284
    ui::CTextButton tab_saved;                 // 0x0318
    ui::CTextButton cancel_button;             // 0x03ac
    ui::CTextButton ok_button;                 // 0x0440
    std::uint8_t unk04d4[0x4];
    ui::CListBox map_list;             // 0x04d8
    ui::CScreenGroup random_page;      // 0x093c
    ui::CStaticText size_caption;      // 0x09dc
    CDropdown size_dropdown;           // 0x0a20
    ui::CStaticText detail_caption;    // 0x10ac
    CDropdown detail_dropdown;         // 0x10f0
    ui::CStaticText symmetry_caption;  // 0x177c
    CDropdown symmetry_dropdown;       // 0x17c0
    ui::CStaticText seed_caption;      // 0x1e4c
    ui::CEditControl seed_edit;        // 0x1e90
    ui::CScreenGroup saved_page;       // 0x1f20 the saved game's details
    ui::CStaticText saved_caption1;    // 0x1fc0
    ui::CStaticText saved_text1;       // 0x2004
    ui::CStaticText saved_caption2;    // 0x2048
    ui::CStaticText saved_text2;       // 0x208c
    ui::CStaticText saved_caption3;    // 0x20d0
    std::uint8_t unk2114[0x4];
    ui::CListBox player_list;                               // 0x2118
    watcom::WCValOrderedVector<msvc6::String> file_names;   // 0x257c
    watcom::WCValOrderedVector<msvc6::String> shown_names;  // 0x2598
    std::uint8_t unk25b4[0x4];
    ui::CDefaultFunctor<CMapSelectDialog> tab_functor;     // 0x25b8
    ui::CDefaultFunctor<CMapSelectDialog> ok_functor;      // 0x25d0
    ui::CDefaultFunctor<CMapSelectDialog> cancel_functor;  // 0x25e8
    ui::CSelectFunctor<CMapSelectDialog> select_functor;   // 0x2600
    std::int32_t map_type;    // 0x2618 the tab shown: 0 random, 1 single, 2 multi, 3 user, 4 saved multi
    msvc6::String directory;  // 0x261c
    msvc6::String map_name;   // 0x262c
    std::uint8_t unk263c;     // 0x263c
    std::uint8_t unk263d[0x3];
    msvc6::String opened_name;                    // 0x2640 the map_name map_file was opened for
    s3re::game::fileformats::CMapFile* map_file;  // 0x2650
    // 0x2654 the map the dialog was opened on (SetCurrentMap), handed back on Cancel
    s3re::game::fileformats::CMapFile* map2654;
    fileformats::MapInfoChunk map_info;        // 0x2658 the map's chunk 1
    fileformats::RandomMapChunk random_chunk;  // 0x2678 the settings of the random-map page
    std::uint8_t use_map2654;                  // 0x2690 set by Cancel: hand back map2654, the map before
    std::uint8_t unk2691[0x7];

    void FillMapList();
    void GetSelectedMap(msvc6::String* directory, msvc6::String* name, std::uint8_t* isType1,
                        fileformats::CMapFile** map);
    std::uint32_t OpenSelectedMap();
    void SetCurrentMap(const msvc6::String* directory, const msvc6::String* name, fileformats::CMapFile* map);
    void UpdateMapTypeTabs();

    void OnCancel(ui::CScreenElement* arg1);
    void OnMapSelected(ui::CScreenElement* arg1, std::uint32_t index);
    void OnOk(ui::CScreenElement* arg1);
    std::uint32_t OnTabButton(ui::CScreenElement* sender);

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, tab_single) == 0x15c);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, tab_multi) == 0x1f0);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, tab_user) == 0x284);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, tab_saved) == 0x318);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, cancel_button) == 0x3ac);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, ok_button) == 0x440);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, map_list) == 0x4d8);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, random_page) == 0x93c);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, size_caption) == 0x9dc);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, detail_caption) == 0x10ac);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, symmetry_caption) == 0x177c);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, seed_caption) == 0x1e4c);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, saved_page) == 0x1f20);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, saved_caption1) == 0x1fc0);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, player_list) == 0x2118);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, file_names) == 0x257c);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, tab_functor) == 0x25b8);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, opened_name) == 0x2640);
static_assert(sizeof(void*) != 4 || offsetof(CMapSelectDialog, random_chunk) == 0x2678);
static_assert(sizeof(void*) != 4 || sizeof(CMapSelectDialog) == 0x26bc);

// CGameLaunchDialog: the waiting room before a multiplayer game.
struct CGameLaunchDialog : ui::CDialog {
    CGameLaunchDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                      std::uint32_t inLobby);      // 0x48b8d0
    virtual ~CGameLaunchDialog() noexcept(false);  // 0x49bcf0

    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c0
    s3re::game::MenuSharedData* shared;           // 0x00c4
    s3re::game::gfx::CGraphicsData* graphics;     // 0x00c8
    std::uint8_t in_lobby;                        // 0x00cc a lobby game
    std::uint8_t hover;                           // 0x00cd
    std::uint8_t show_colour;                     // 0x00ce
    std::uint8_t unk00cf[0x1];
    ui::CListView player_list;                                   // 0x00d0
    ui::CImageButton race_button0;                               // 0x068c
    ui::CImageButton race_button1;                               // 0x070c
    ui::CImageButton race_button2;                               // 0x078c
    ui::CImageButton race_button3;                               // 0x080c
    ui::CImageButton race_button4;                               // 0x088c
    ui::CTextButton cancel_button;                               // 0x090c
    ui::CTextButton warp_button;                                 // 0x09a0
    ui::CTextButton start_button;                                // 0x0a34
    ui::CStaticText status_text;                                 // 0x0ac8
    ui::CStaticText map_text;                                    // 0x0b0c
    ui::CStaticText goods_text;                                  // 0x0b50
    ui::CStaticText objective_text;                              // 0x0b94
    ui::CDefaultFunctor<CGameLaunchDialog> cancel_functor;       // 0x0bd8
    ui::CDefaultFunctor<CGameLaunchDialog> start_functor;        // 0x0bf0
    ui::CDefaultFunctor<CGameLaunchDialog> warp_functor;         // 0x0c08
    ui::CDefaultFunctor<CGameLaunchDialog> idle_functor;         // 0x0c20
    ui::CListViewFunctor<CGameLaunchDialog> ready_functor;       // 0x0c38
    ui::CListViewFunctor<CGameLaunchDialog> chat_functor;        // 0x0c50
    ui::CListViewFunctor<CGameLaunchDialog> remove_functor;      // 0x0c68
    ui::CListViewFunctor<CGameLaunchDialog> close_slot_functor;  // 0x0c80
    ui::CListViewFunctor<CGameLaunchDialog> team_functor;        // 0x0c98
    ui::CDefaultFunctor<CGameLaunchDialog> race_functor;         // 0x0cb0
    ui::CDefaultFunctor<CGameLaunchDialog> hover_on_functor;     // 0x0cc8
    ui::CDefaultFunctor<CGameLaunchDialog> hover_off_functor;    // 0x0ce0

    std::uint32_t CanStartGame();
    void CheckLobbyConnection();
    std::int32_t PlayerIdForRow(std::uint32_t row);
    void UpdatePlayerList();

    void OnCancel(ui::CScreenElement* arg1);
    std::uint32_t OnChatCell(ui::CScreenElement* arg1, std::uint32_t row, std::uint32_t cell);
    std::uint32_t OnCloseSlotCell(ui::CScreenElement* arg1, std::uint32_t row, std::uint32_t arg3);
    CGameLaunchDialog* OnHoverOff(ui::CScreenElement* arg1);
    CGameLaunchDialog* OnHoverOn(ui::CScreenElement* arg1);
    void OnIdle(ui::CScreenElement* arg1);
    void OnRaceButton(ui::CScreenElement* sender);
    void OnReadyCell(ui::CScreenElement* arg1, std::uint32_t row, std::uint32_t arg3);
    std::uint32_t OnRemovePlayerCell(ui::CScreenElement* arg1, std::uint32_t row, std::uint32_t arg3);
    void OnStartGame(ui::CScreenElement* arg1);
    void OnTeamCell(ui::CScreenElement* column, std::uint32_t row, std::uint32_t c);
    void OnWarp(ui::CScreenElement* arg1);

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CGameLaunchDialog, player_list) == 0xd0);
static_assert(sizeof(void*) != 4 || offsetof(CGameLaunchDialog, race_button0) == 0x68c);
static_assert(sizeof(void*) != 4 || offsetof(CGameLaunchDialog, race_button1) == 0x70c);
static_assert(sizeof(void*) != 4 || offsetof(CGameLaunchDialog, race_button2) == 0x78c);
static_assert(sizeof(void*) != 4 || offsetof(CGameLaunchDialog, race_button3) == 0x80c);
static_assert(sizeof(void*) != 4 || offsetof(CGameLaunchDialog, race_button4) == 0x88c);
static_assert(sizeof(void*) != 4 || offsetof(CGameLaunchDialog, cancel_button) == 0x90c);
static_assert(sizeof(void*) != 4 || offsetof(CGameLaunchDialog, warp_button) == 0x9a0);
static_assert(sizeof(void*) != 4 || offsetof(CGameLaunchDialog, start_button) == 0xa34);
static_assert(sizeof(void*) != 4 || offsetof(CGameLaunchDialog, status_text) == 0xac8);
static_assert(sizeof(void*) != 4 || sizeof(CGameLaunchDialog) == 0xd1c);

// CConnectionDialog: connection types, running games and their players.
struct CConnectionDialog : ui::CDialog {
    // 0x47bf20
    CConnectionDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread, MenuSharedData* sharedData);
    virtual ~CConnectionDialog() noexcept(false);  // 0x47d7a0

    s3re::game::MenuSharedData* shared;            // 0x00c0
    s3re::game::menus::CDrawThread* draw_thread;   // 0x00c4 constructor argument 2
    s3re::game::gfx::CGraphicsData* graphics;      // 0x00c8
    ui::CStaticImage background;                   // 0x00cc
    ui::CStaticText title;                         // 0x00f0
    s3re::game::ui::CTextButton* search_button;    // 0x0134
    s3re::game::ui::CTextButton* new_game_button;  // 0x0138
    s3re::game::ui::CTextButton* join_button;      // 0x013c
    s3re::game::ui::CTextButton* cancel_button;    // 0x0140
    s3re::game::ui::CListBox* provider_list;       // 0x0144
    s3re::game::ui::CListBox* game_list;           // 0x0148
    s3re::game::ui::CListBox* player_list;         // 0x014c
    s3re::game::ui::CEditControl* name_edit;       // 0x0150
    s3re::game::ui::CEditControl* address_edit;    // 0x0154
    s3re::game::ui::CStaticText* captions[4];      // 0x0158
    s3re::game::ui::CStaticText* address_label;    // 0x0168
    s3re::game::ui::CStaticText* status_text;      // 0x016c
    ui::CFunctor2<ui::CScreenElement*, std::int32_t, CConnectionDialog> provider_functor;  // 0x0170
    ui::CFunctor2<ui::CScreenElement*, std::int32_t, CConnectionDialog> game_functor;      // 0x0188
    ui::CFunctor1<ui::CScreenElement*, CConnectionDialog> idle_functor;                    // 0x01a0
    ui::CFunctor1<ui::CScreenElement*, CConnectionDialog> search_functor;                  // 0x01b8
    ui::CFunctor1<ui::CScreenElement*, CConnectionDialog> new_game_functor;                // 0x01d0
    ui::CFunctor1<ui::CScreenElement*, CConnectionDialog> join_functor;                    // 0x01e8
    watcom::WCValSortedVector<framework::CRunningSession> sessions;  // 0x0200 the running sessions, 0x60 bytes each
    std::uint8_t unk021c[0x4];

    std::uint32_t OnGameSelected(ui::CScreenElement* arg1, std::uint32_t index);
    std::uint32_t OnIdle(ui::CScreenElement* arg1);
    void OnJoinGame(ui::CScreenElement* sender);
    void OnNewGame(ui::CScreenElement* arg1);
    void OnProviderSelected(ui::CScreenElement* sender, std::int32_t index);
    void OnSearchGames(ui::CScreenElement* arg1);

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CConnectionDialog) == 0x244);

// CLoadGameDialog: saved games and campaigns.
struct CLoadGameDialog : ui::CDialog {
    CLoadGameDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread);  // 0x47a320
    virtual ~CLoadGameDialog() noexcept(false);                                         // 0x49b650

    s3re::game::menus::CDrawThread* draw_thread;                      // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;                         // 0x00c4
    watcom::WCValOrderedVector<msvc6::String> names;                  // 0x00c8
    watcom::WCValOrderedVector<fileformats::SaveHeaderChunk> chunks;  // 0x00e4 (the original's GameChunkDescription)
    watcom::WCValOrderedVector<int> indices;                          // 0x0100 the campaign numbers
    std::uint8_t campaign_tab;                                        // 0x011c the campaigns are shown
    std::uint8_t unk011d[0x3];
    ui::CListView list;                  // 0x0120
    ui::CTextButton load_button;         // 0x06dc
    ui::CStaticText title;               // 0x0770
    ui::CTextButton saved_games_button;  // 0x07b4
    ui::CTextButton campaigns_button;    // 0x0848
    std::uint8_t unk08dc[0x4];
    ui::CSelectFunctor<CLoadGameDialog> select_functor;  // 0x08e0
    ui::CDefaultFunctor<CLoadGameDialog> tab_functor;    // 0x08f8

    void FillCampaignList();
    void FillList();
    void FillSaveGameList();

    std::uint32_t OnEntryChosen(ui::CScreenElement* arg1, std::int32_t index);
    void OnTabButton(ui::CScreenElement* sender);

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CLoadGameDialog, list) == 0x120);
static_assert(sizeof(void*) != 4 || offsetof(CLoadGameDialog, load_button) == 0x6dc);
static_assert(sizeof(void*) != 4 || offsetof(CLoadGameDialog, title) == 0x770);
static_assert(sizeof(void*) != 4 || offsetof(CLoadGameDialog, campaigns_button) == 0x848);
static_assert(sizeof(void*) != 4 || offsetof(CLoadGameDialog, select_functor) == 0x8e0);
static_assert(sizeof(void*) != 4 || sizeof(CLoadGameDialog) == 0x934);

}  // namespace s3re::game

#include "game/ui/game_setup_dialog_methods.h"
#include "game/ui/map_select_dialog_methods.h"
#include "game/ui/game_launch_dialog_methods.h"
#include "game/ui/connection_dialog_methods.h"
#include "game/ui/load_game_dialog_methods.h"
