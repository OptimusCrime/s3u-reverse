#pragma once

// The menus' other screens (Dirk\\netdialogs.cpp), each up to its
// CScreenElement virtual base; the constructors are described in
// *_dialog_construct.cpp.

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::gfx {
struct CGraphicsData;
}
namespace s3re::game::menus {
struct CDrawThread;
}
namespace s3re::game::ui {
struct CEditControl;
struct CStaticText;
struct CTextButton;
}

namespace s3re::game {

#pragma pack(push, 1)

// CMainMenu: the main menu.
struct CMainMenu : ui::CDialog {
    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    ui::CTextButton tutorial_button;  // 0x00c8
    std::uint8_t unk0138[0x24];
    ui::CTextButton campaign_button;  // 0x015c
    std::uint8_t unk01cc[0x24];
    ui::CTextButton mission_cd_button;  // 0x01f0 the Mission CD's campaigns (or the Amazons' picture)
    std::uint8_t unk0260[0x24];
    ui::CTextButton amazon_campaign_button;  // 0x0284
    std::uint8_t unk02f4[0x24];
    ui::CTextButton option_button;  // 0x0318 text id 0x90170/0x90171, checked by the configuration's byte +0x189
    std::uint8_t unk0388[0x24];
    ui::CTextButton single_player_button;  // 0x03ac
    std::uint8_t unk041c[0x24];
    ui::CTextButton lan_button;  // 0x0440
    std::uint8_t unk04b0[0x24];
    ui::CTextButton internet_button;  // 0x04d4
    std::uint8_t unk0544[0x24];
    ui::CTextButton help_button;  // 0x0568
    std::uint8_t unk05d8[0x24];
    ui::CTextButton tips_button;  // 0x05fc "Tips & Tricks"
    std::uint8_t unk066c[0x24];
    ui::CTextButton credits_button;  // 0x0690
    std::uint8_t unk0700[0x24];
    ui::CTextButton quit_button;  // 0x0724 result 1
    std::uint8_t unk0794[0x24];
    ui::CTextButton load_game_button;  // 0x07b8 result 22
    std::uint8_t unk0828[0x24];
    ui::CStaticText version_text;  // 0x084c
    std::uint8_t tutorial_functor[0x18];  // 0x0890
    std::uint8_t campaign_functor[0x18];  // 0x08a8
    std::uint8_t option_functor[0x18];  // 0x08c0
    std::uint8_t help_functor[0x18];  // 0x08d8
    std::uint8_t credits_functor[0x18];  // 0x08f0
    std::uint8_t single_player_functor[0x18];  // 0x0908
    std::uint8_t lan_functor[0x18];  // 0x0920
    std::uint8_t internet_functor[0x18];  // 0x0938
    std::uint8_t quit_functor[0x18];  // 0x0950

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t CheckSerialNumber();
    std::uintptr_t Construct(std::uint32_t graphicsData, std::uint32_t drawThread, std::uint32_t mostDerived);
    std::uint32_t OnCampaignButton(std::uintptr_t sender);
    std::uint32_t OnCredits(std::uint32_t arg2);
    std::uint32_t OnHelpButton(std::uintptr_t sender);
    std::uint32_t OnInternetButton(std::uint32_t sender);
    std::uint32_t OnLanButton(std::uint32_t sender);
    std::uint32_t OnOptionButton(std::uintptr_t sender);
    std::uint32_t OnSinglePlayerButton(std::uintptr_t sender);
    std::uint32_t OnTutorialButton(std::uintptr_t sender);
    // </generated methods>
};
static_assert(offsetof(CMainMenu, campaign_button) == 0x15c);
static_assert(offsetof(CMainMenu, mission_cd_button) == 0x1f0);
static_assert(offsetof(CMainMenu, amazon_campaign_button) == 0x284);
static_assert(offsetof(CMainMenu, option_button) == 0x318);
static_assert(offsetof(CMainMenu, single_player_button) == 0x3ac);
static_assert(offsetof(CMainMenu, lan_button) == 0x440);
static_assert(offsetof(CMainMenu, internet_button) == 0x4d4);
static_assert(offsetof(CMainMenu, help_button) == 0x568);
static_assert(offsetof(CMainMenu, tips_button) == 0x5fc);
static_assert(offsetof(CMainMenu, credits_button) == 0x690);
static_assert(offsetof(CMainMenu, quit_button) == 0x724);
static_assert(offsetof(CMainMenu, load_game_button) == 0x7b8);
static_assert(offsetof(CMainMenu, version_text) == 0x84c);
static_assert(sizeof(CMainMenu) == 0x968);

// CNationSelectDialog: the choice of a race or of a campaign, as pictures.
struct CNationSelectDialog : ui::CDialog {
    std::uint32_t mode;  // 0x00c0 0 a race, 1 and 2 a campaign
    CButton race_picture0;  // 0x00c4 mode 0
    std::uint8_t unk0110[0x24];
    CButton race_picture1;  // 0x0134 mode 0
    std::uint8_t unk0180[0x24];
    CButton race_picture2;  // 0x01a4 mode 0
    std::uint8_t unk01f0[0x24];
    ui::CTextButton race_button0;  // 0x0214 mode 0
    std::uint8_t unk0284[0x24];
    ui::CTextButton race_button1;  // 0x02a8 mode 0
    std::uint8_t unk0318[0x24];
    ui::CTextButton race_button2;  // 0x033c mode 0
    std::uint8_t unk03ac[0x24];
    ui::CImageButton campaign_button0;  // 0x03d0 mode 1
    std::uint8_t unk042c[0x24];
    ui::CImageButton campaign_button1;  // 0x0450 mode 1
    std::uint8_t unk04ac[0x24];
    ui::CImageButton campaign_button2;  // 0x04d0 mode 1
    std::uint8_t unk052c[0x24];
    ui::CImageButton campaign_button3;  // 0x0550 mode 2
    std::uint8_t unk05ac[0x24];
    ui::CImageButton campaign_button4;  // 0x05d0 mode 2
    std::uint8_t unk062c[0x24];
    ui::CStaticText race_label0;  // 0x0650 mode 0
    ui::CStaticText race_label1;  // 0x0694 mode 0
    ui::CStaticText race_label2;  // 0x06d8 mode 0
    ui::CStaticText mission_cd_text0;  // 0x071c mode 1
    ui::CStaticText mission_cd_text1;  // 0x0760 mode 1
    ui::CStaticText mission_cd_text2;  // 0x07a4 mode 1
    CButton mission_cd_picture0;  // 0x07e8 mode 1
    std::uint8_t unk0834[0x24];
    CButton mission_cd_picture1;  // 0x0858 mode 1
    std::uint8_t unk08a4[0x24];
    CButton mission_cd_picture2;  // 0x08c8 mode 1
    std::uint8_t unk0914[0x24];
    ui::CStaticText amazon_text0;  // 0x0938 mode 2
    ui::CStaticText amazon_text1;  // 0x097c mode 2
    CButton amazon_picture0;  // 0x09c0 mode 2
    std::uint8_t unk0a0c[0x24];
    CButton amazon_picture1;  // 0x0a30 mode 2
    std::uint8_t unk0a7c[0x24];
    ui::CStaticText caption0;  // 0x0aa0 mode 0
    ui::CStaticText caption1;  // 0x0ae4 mode 1
    ui::CStaticText caption2;  // 0x0b28 mode 2
    CButton close_button;  // 0x0b6c the whole screen
    std::uint8_t unk0bb8[0x24];

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(std::uint32_t graphicsData, std::uint32_t arg3, std::uint32_t mode, std::uint32_t mostDerived);
    // </generated methods>
};
static_assert(offsetof(CNationSelectDialog, race_picture1) == 0x134);
static_assert(offsetof(CNationSelectDialog, race_picture2) == 0x1a4);
static_assert(offsetof(CNationSelectDialog, race_button0) == 0x214);
static_assert(offsetof(CNationSelectDialog, race_button1) == 0x2a8);
static_assert(offsetof(CNationSelectDialog, race_button2) == 0x33c);
static_assert(offsetof(CNationSelectDialog, campaign_button0) == 0x3d0);
static_assert(offsetof(CNationSelectDialog, campaign_button1) == 0x450);
static_assert(offsetof(CNationSelectDialog, campaign_button2) == 0x4d0);
static_assert(offsetof(CNationSelectDialog, campaign_button3) == 0x550);
static_assert(offsetof(CNationSelectDialog, campaign_button4) == 0x5d0);
static_assert(offsetof(CNationSelectDialog, race_label0) == 0x650);
static_assert(offsetof(CNationSelectDialog, mission_cd_picture1) == 0x858);
static_assert(offsetof(CNationSelectDialog, mission_cd_picture2) == 0x8c8);
static_assert(offsetof(CNationSelectDialog, amazon_text0) == 0x938);
static_assert(offsetof(CNationSelectDialog, amazon_picture1) == 0xa30);
static_assert(offsetof(CNationSelectDialog, caption0) == 0xaa0);
static_assert(sizeof(CNationSelectDialog) == 0xbdc);

// CCampaignDialog: a campaign mission's briefing.
struct CCampaignDialog : ui::CDialog {
    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    std::int32_t mission;  // 0x00c8
    std::uint8_t unk00cc[0x4];
    ui::CTextView briefing_view;  // 0x00d0
    std::uint8_t unk04fc[0x2c];
    ui::CTextView goals_view;  // 0x0528 probably the goals
    std::uint8_t unk0954[0x28];
    std::uint8_t frame[0x28];  // 0x097c a CStaticFrame
    ui::CTextButton start_button;  // 0x09a4
    std::uint8_t unk0a14[0x24];
    ui::CTextButton back_button;  // 0x0a38 result 1
    std::uint8_t unk0aa8[0x28];
    std::uint8_t start_functor[0x18];  // 0x0ad0

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(std::uint32_t graphicsData, std::uint32_t drawThread, std::int32_t mission, std::uint32_t mostDerived);
    std::uint32_t OnStartMission(std::uintptr_t sender);
    // </generated methods>
};
static_assert(offsetof(CCampaignDialog, briefing_view) == 0xd0);
static_assert(offsetof(CCampaignDialog, goals_view) == 0x528);
static_assert(offsetof(CCampaignDialog, frame) == 0x97c);
static_assert(offsetof(CCampaignDialog, back_button) == 0xa38);
static_assert(offsetof(CCampaignDialog, start_functor) == 0xad0);
static_assert(sizeof(CCampaignDialog) == 0xae8);

// CBriefingDialog: the briefing of a map.
struct CBriefingDialog : ui::CDialog {
    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    ui::CTextView text_view;  // 0x00c8
    std::uint8_t unk04f4[0x2c];
    ui::CTextView title_view;  // 0x0520
    std::uint8_t unk094c[0x28];
    ui::CTextButton ok_button;  // 0x0974
    std::uint8_t unk09e4[0x24];
    ui::CTextButton back_button;  // 0x0a08
    std::uint8_t unk0a78[0x28];

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(std::uint32_t graphicsData, std::uint32_t drawThread, std::uint32_t text, std::uint32_t title, std::uint32_t mostDerived);
    // </generated methods>
};
static_assert(offsetof(CBriefingDialog, title_view) == 0x520);
static_assert(offsetof(CBriefingDialog, ok_button) == 0x974);
static_assert(offsetof(CBriefingDialog, back_button) == 0xa08);
static_assert(sizeof(CBriefingDialog) == 0xaa0);

// CGameStatsDialog: the statistics after a game.
struct CGameStatsDialog : ui::CDialog {
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c0
    ui::CStaticText title;  // 0x00c4
    ui::CListView list;  // 0x0108
    std::uint8_t unk067c[0x48];
    CButton close_button;  // 0x06c4 the whole screen
    std::uint8_t unk0710[0x28];

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(std::uint32_t graphicsData, std::uint32_t mostDerived);
    // </generated methods>
};
static_assert(offsetof(CGameStatsDialog, close_button) == 0x6c4);
static_assert(sizeof(CGameStatsDialog) == 0x738);

// CCampaignEndDialog: the picture after the last mission.
struct CCampaignEndDialog : ui::CDialog {
    std::uint8_t picture[0x24];  // 0x00c0 a CStaticImage
    CButton close_button;  // 0x00e4 the whole screen
    std::uint8_t unk0130[0x24];

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(std::uint32_t arg2, std::uint32_t arg3, std::int32_t picture, std::uint32_t mostDerived);
    // </generated methods>
};
static_assert(sizeof(CCampaignEndDialog) == 0x154);

// CCreditsDialog: the credits.
struct CCreditsDialog : ui::CDialog {
    std::uint8_t view[0x74];  // 0x00c0 a Credits::CreditsView
    CButton close_button;  // 0x0134 the whole screen
    std::uint8_t unk0180[0x24];

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(std::uintptr_t graphics, std::uint32_t mostDerived);
    // </generated methods>
};
static_assert(sizeof(CCreditsDialog) == 0x1a4);

// CMessageBox: a text with OK and Cancel, or an input field.
struct CMessageBox : ui::CDialog {
    msvc6::String* text;  // 0x00c0 the caller's string for the input field's text
    s3re::game::ui::CStaticText* text_control;  // 0x00c4
    s3re::game::ui::CTextButton* ok_button;  // 0x00c8
    s3re::game::ui::CTextButton* cancel_button;  // 0x00cc
    s3re::game::ui::CEditControl* input_field;  // 0x00d0 null: no input field
    std::uint8_t unk00d4[0x4];
    std::uint8_t ok_functor[0x18];  // 0x00d8

    // <generated methods: python tools/class_methods.py gen>
    std::uintptr_t Construct(std::uintptr_t graphics, std::uintptr_t title, std::uintptr_t text, std::uint32_t flags, std::uint32_t mostDerived);
    std::uint32_t OnOk(std::uint32_t arg2);
    // </generated methods>
};
static_assert(offsetof(CMessageBox, ok_functor) == 0xd8);
static_assert(sizeof(CMessageBox) == 0xf0);

#pragma pack(pop)

}  // namespace s3re::game

#include "game/ui/main_menu_methods.h"
#include "game/ui/nation_select_dialog_methods.h"
#include "game/ui/campaign_dialog_methods.h"
#include "game/ui/briefing_dialog_methods.h"
#include "game/ui/game_stats_dialog_methods.h"
#include "game/ui/campaign_end_dialog_methods.h"
#include "game/ui/credits_dialog_methods.h"
#include "game/ui/message_box_methods.h"
