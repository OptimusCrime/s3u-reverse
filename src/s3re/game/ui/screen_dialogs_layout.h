#pragma once

// The menus' other screens (Dirk\\netdialogs.cpp), each up to its
// CScreenElement virtual base; the constructors are described in
// *_dialog_construct.cpp.

#include "game/ui/controls_layout.h"
#include "game/ui/credits_text.h"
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
    CMainMenu(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread);  // 0x474010
    virtual ~CMainMenu() noexcept(false);  // 0x49a7e0

    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    ui::CTextButton tutorial_button;  // 0x00c8
    ui::CTextButton campaign_button;  // 0x015c
    ui::CTextButton mission_cd_button;  // 0x01f0 the Mission CD's campaigns (or the Amazons' picture)
    ui::CTextButton amazon_campaign_button;  // 0x0284
    ui::CTextButton option_button;  // 0x0318 text id 0x90170/0x90171, checked by the configuration's byte +0x189
    ui::CTextButton single_player_button;  // 0x03ac
    ui::CTextButton lan_button;  // 0x0440
    ui::CTextButton internet_button;  // 0x04d4
    ui::CTextButton help_button;  // 0x0568
    ui::CTextButton tips_button;  // 0x05fc "Tips & Tricks"
    ui::CTextButton credits_button;  // 0x0690
    ui::CTextButton quit_button;  // 0x0724 result 1
    ui::CTextButton load_game_button;  // 0x07b8 result 22
    ui::CStaticText version_text;  // 0x084c
    ui::CDefaultFunctor<CMainMenu> tutorial_functor;  // 0x0890
    ui::CDefaultFunctor<CMainMenu> campaign_functor;  // 0x08a8
    ui::CDefaultFunctor<CMainMenu> option_functor;  // 0x08c0
    ui::CDefaultFunctor<CMainMenu> help_functor;  // 0x08d8
    ui::CDefaultFunctor<CMainMenu> credits_functor;  // 0x08f0
    ui::CDefaultFunctor<CMainMenu> single_player_functor;  // 0x0908
    ui::CDefaultFunctor<CMainMenu> lan_functor;  // 0x0920
    ui::CDefaultFunctor<CMainMenu> internet_functor;  // 0x0938
    ui::CDefaultFunctor<CMainMenu> quit_functor;  // 0x0950

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t CheckSerialNumber();
    s3re::game::CMainMenu* Construct(s3re::game::gfx::CGraphicsData* graphicsData, s3re::game::menus::CDrawThread* drawThread, std::uint32_t mostDerived);
    void Destroy();
    void OnCampaignButton(s3re::game::ui::CScreenElement* sender);
    std::uint32_t OnCredits(std::uintptr_t arg2);
    void OnHelpButton(s3re::game::ui::CScreenElement* sender);
    void OnInternetButton(std::uintptr_t sender);
    std::uint32_t OnLanButton(std::uintptr_t sender);
    void OnOptionButton(std::uintptr_t sender);
    std::uint32_t OnSinglePlayerButton(std::uintptr_t sender);
    void OnTutorialButton(std::uintptr_t sender);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CMainMenu, campaign_button) == 0x15c);
static_assert(sizeof(void*) != 4 || offsetof(CMainMenu, mission_cd_button) == 0x1f0);
static_assert(sizeof(void*) != 4 || offsetof(CMainMenu, amazon_campaign_button) == 0x284);
static_assert(sizeof(void*) != 4 || offsetof(CMainMenu, option_button) == 0x318);
static_assert(sizeof(void*) != 4 || offsetof(CMainMenu, single_player_button) == 0x3ac);
static_assert(sizeof(void*) != 4 || offsetof(CMainMenu, lan_button) == 0x440);
static_assert(sizeof(void*) != 4 || offsetof(CMainMenu, internet_button) == 0x4d4);
static_assert(sizeof(void*) != 4 || offsetof(CMainMenu, help_button) == 0x568);
static_assert(sizeof(void*) != 4 || offsetof(CMainMenu, tips_button) == 0x5fc);
static_assert(sizeof(void*) != 4 || offsetof(CMainMenu, credits_button) == 0x690);
static_assert(sizeof(void*) != 4 || offsetof(CMainMenu, quit_button) == 0x724);
static_assert(sizeof(void*) != 4 || offsetof(CMainMenu, load_game_button) == 0x7b8);
static_assert(sizeof(void*) != 4 || offsetof(CMainMenu, version_text) == 0x84c);
static_assert(sizeof(void*) != 4 || sizeof(CMainMenu) == 0x98c);

// CNationSelectDialog: the choice of a race or of a campaign, as pictures.
struct CNationSelectDialog : ui::CDialog {
    CNationSelectDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* unused, std::uint32_t page);  // 0x476f10
    virtual ~CNationSelectDialog() noexcept(false);  // 0x49ad10

    std::uint32_t mode;  // 0x00c0 0 a race, 1 and 2 a campaign
    CButton race_picture0;  // 0x00c4 mode 0
    CButton race_picture1;  // 0x0134 mode 0
    CButton race_picture2;  // 0x01a4 mode 0
    ui::CTextButton race_button0;  // 0x0214 mode 0
    ui::CTextButton race_button1;  // 0x02a8 mode 0
    ui::CTextButton race_button2;  // 0x033c mode 0
    ui::CImageButton campaign_button0;  // 0x03d0 mode 1
    ui::CImageButton campaign_button1;  // 0x0450 mode 1
    ui::CImageButton campaign_button2;  // 0x04d0 mode 1
    ui::CImageButton campaign_button3;  // 0x0550 mode 2
    ui::CImageButton campaign_button4;  // 0x05d0 mode 2
    ui::CStaticText race_label0;  // 0x0650 mode 0
    ui::CStaticText race_label1;  // 0x0694 mode 0
    ui::CStaticText race_label2;  // 0x06d8 mode 0
    ui::CStaticText mission_cd_text0;  // 0x071c mode 1
    ui::CStaticText mission_cd_text1;  // 0x0760 mode 1
    ui::CStaticText mission_cd_text2;  // 0x07a4 mode 1
    CButton mission_cd_picture0;  // 0x07e8 mode 1
    CButton mission_cd_picture1;  // 0x0858 mode 1
    CButton mission_cd_picture2;  // 0x08c8 mode 1
    ui::CStaticText amazon_text0;  // 0x0938 mode 2
    ui::CStaticText amazon_text1;  // 0x097c mode 2
    CButton amazon_picture0;  // 0x09c0 mode 2
    CButton amazon_picture1;  // 0x0a30 mode 2
    ui::CStaticText caption0;  // 0x0aa0 mode 0
    ui::CStaticText caption1;  // 0x0ae4 mode 1
    ui::CStaticText caption2;  // 0x0b28 mode 2
    CButton close_button;  // 0x0b6c the whole screen

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::CNationSelectDialog* Construct(s3re::game::gfx::CGraphicsData* graphicsData, s3re::game::menus::CDrawThread* unused, std::uint32_t mode, std::uint32_t mostDerived);
    void Destroy();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, race_picture1) == 0x134);
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, race_picture2) == 0x1a4);
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, race_button0) == 0x214);
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, race_button1) == 0x2a8);
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, race_button2) == 0x33c);
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, campaign_button0) == 0x3d0);
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, campaign_button1) == 0x450);
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, campaign_button2) == 0x4d0);
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, campaign_button3) == 0x550);
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, campaign_button4) == 0x5d0);
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, race_label0) == 0x650);
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, mission_cd_picture1) == 0x858);
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, mission_cd_picture2) == 0x8c8);
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, amazon_text0) == 0x938);
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, amazon_picture1) == 0xa30);
static_assert(sizeof(void*) != 4 || offsetof(CNationSelectDialog, caption0) == 0xaa0);
static_assert(sizeof(void*) != 4 || sizeof(CNationSelectDialog) == 0xc00);

// CCampaignDialog: a campaign mission's briefing.
struct CCampaignDialog : ui::CDialog {
    CCampaignDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread, std::int32_t number);  // 0x478b90
    virtual ~CCampaignDialog() noexcept(false);  // 0x4797e0

    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    std::int32_t mission;  // 0x00c8
    std::uint8_t unk00cc[0x4];
    ui::CTextView briefing_view;  // 0x00d0
    std::uint8_t unk0524[0x4];
    ui::CTextView goals_view;  // 0x0528 probably the goals
    ui::CStaticFrame frame;  // 0x097c
    ui::CTextButton start_button;  // 0x09a4
    ui::CTextButton back_button;  // 0x0a38 result 1
    std::uint8_t unk0acc[0x4];
    ui::CDefaultFunctor<CCampaignDialog> start_functor;  // 0x0ad0

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::CCampaignDialog* Construct(s3re::game::gfx::CGraphicsData* graphicsData, s3re::game::menus::CDrawThread* drawThread, std::int32_t mission, std::uint32_t mostDerived);
    void Destroy();
    std::uint32_t OnStartMission(std::uintptr_t sender);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CCampaignDialog, briefing_view) == 0xd0);
static_assert(sizeof(void*) != 4 || offsetof(CCampaignDialog, goals_view) == 0x528);
static_assert(sizeof(void*) != 4 || offsetof(CCampaignDialog, frame) == 0x97c);
static_assert(sizeof(void*) != 4 || offsetof(CCampaignDialog, back_button) == 0xa38);
static_assert(sizeof(void*) != 4 || offsetof(CCampaignDialog, start_functor) == 0xad0);
static_assert(sizeof(void*) != 4 || sizeof(CCampaignDialog) == 0xb0c);

// CBriefingDialog: the briefing of a map.
struct CBriefingDialog : ui::CDialog {
    CBriefingDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread, const msvc6::String* text,
                    const msvc6::String* title);  // 0x479de0
    virtual ~CBriefingDialog() noexcept(false);  // 0x49b1c0
    std::uint32_t Draw(framework::CSurface* surface, const RECT* clip, const RECT* b) override;  // slot 10: 0x47a0c0

    s3re::game::menus::CDrawThread* draw_thread;  // 0x00c0
    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c4
    ui::CTextView text_view;  // 0x00c8
    std::uint8_t unk051c[0x4];
    ui::CTextView title_view;  // 0x0520
    ui::CTextButton ok_button;  // 0x0974
    ui::CTextButton back_button;  // 0x0a08
    std::uint8_t unk0a9c[0x4];

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::CBriefingDialog* Construct(s3re::game::gfx::CGraphicsData* graphicsData, s3re::game::menus::CDrawThread* drawThread, const s3re::msvc6::String* text, const s3re::msvc6::String* title, std::uint32_t mostDerived);
    void Destroy();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CBriefingDialog, title_view) == 0x520);
static_assert(sizeof(void*) != 4 || offsetof(CBriefingDialog, ok_button) == 0x974);
static_assert(sizeof(void*) != 4 || offsetof(CBriefingDialog, back_button) == 0xa08);
static_assert(sizeof(void*) != 4 || sizeof(CBriefingDialog) == 0xac4);

// CGameStatsDialog: the statistics after a game.
struct CGameStatsDialog : ui::CDialog {
    explicit CGameStatsDialog(gfx::CGraphicsData* graphicsData);  // 0x491820
    virtual ~CGameStatsDialog() noexcept(false);  // 0x492270

    s3re::game::gfx::CGraphicsData* graphics;  // 0x00c0
    ui::CStaticText title;  // 0x00c4
    ui::CListView list;  // 0x0108
    CButton close_button;  // 0x06c4 the whole screen
    std::uint8_t unk0734[0x4];

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::CGameStatsDialog* Construct(s3re::game::gfx::CGraphicsData* graphicsData, std::uint32_t mostDerived);
    void Destroy();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CGameStatsDialog, close_button) == 0x6c4);
static_assert(sizeof(void*) != 4 || sizeof(CGameStatsDialog) == 0x75c);

// CCampaignEndDialog: the picture after the last mission.
struct CCampaignEndDialog : ui::CDialog {
    CCampaignEndDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                       std::int32_t pictureNumber);  // 0x476d60
    virtual ~CCampaignEndDialog() noexcept(false);  // 0x49a1d0

    ui::CStaticImage picture;  // 0x00c0
    CButton close_button;  // 0x00e4 the whole screen

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::CCampaignEndDialog* Construct(s3re::game::gfx::CGraphicsData* graphicsData, s3re::game::menus::CDrawThread* drawThread, std::int32_t picture, std::uint32_t mostDerived);
    void Destroy();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CCampaignEndDialog) == 0x178);

// CCreditsDialog: the credits.
struct CCreditsDialog : ui::CDialog {
    explicit CCreditsDialog(gfx::CGraphicsData* graphics);  // 0x4923d0
    virtual ~CCreditsDialog() noexcept(false);  // 0x492620
    std::uint32_t Draw(framework::CSurface* surface, const RECT* clip, const RECT* b) override;  // slot 10: 0x492790
    std::uint32_t OnMessage20(ui::Message message) override;    // slot 20: 0x492750

    credits::CreditsView view;  // 0x00c0
    CButton close_button;  // 0x0134 the whole screen

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::CCreditsDialog* Construct(s3re::game::gfx::CGraphicsData* graphics, std::uint32_t mostDerived);
    void Destroy();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CCreditsDialog) == 0x1c8);

// CMessageBox: a text with OK and Cancel, or an input field.
struct CMessageBox : ui::CDialog {
    CMessageBox(gfx::CGraphicsData* graphics, const msvc6::String* title, msvc6::String* callersText,
                std::uint32_t flags);  // 0x4927e0
    virtual ~CMessageBox() noexcept(false);  // 0x492c50

    msvc6::String* text;  // 0x00c0 the caller's string for the input field's text
    s3re::game::ui::CStaticText* text_control;  // 0x00c4
    s3re::game::ui::CTextButton* ok_button;  // 0x00c8
    s3re::game::ui::CTextButton* cancel_button;  // 0x00cc
    s3re::game::ui::CEditControl* input_field;  // 0x00d0 null: no input field
    std::uint8_t unk00d4[0x4];
    ui::CFunctor1<ui::CScreenElement*, CMessageBox> ok_functor;  // 0x00d8

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::CMessageBox* Construct(s3re::game::gfx::CGraphicsData* graphics, const s3re::msvc6::String* title, s3re::msvc6::String* text, std::uint32_t flags, std::uint32_t mostDerived);
    void Destroy();
    void OnOk(std::uintptr_t arg2);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CMessageBox, ok_functor) == 0xd8);
static_assert(sizeof(void*) != 4 || sizeof(CMessageBox) == 0x114);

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
