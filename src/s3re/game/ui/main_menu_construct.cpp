// Menus::priv::CMainMenu::CMainMenu (0x00474010; Dirk\netdialogs.cpp,
// r21-part1). thiscall (graphicsData, drawThread, mostDerived) ret 0xc. EAX
// = this. The game's main menu.
//
//   most derived: vbptrs +4 = 0x657b10, +0x3c = 0x657b08, the virtual base
//     CScreenElement() 0x415610 at +0x96c (EH state 0 with the base flag);
//   CDialog({0, 0, 800, 600}, background, 0) 0x427850, the background
//     GuiImagePointer 0x5fac70 (0x20005) on graphicsData; +0xc4 =
//     graphicsData, +0xc0 = drawThread (state 1);
//   CTextButton_textId 0x41b640 (ScaleBy4(rect), text id, 0, 0x20000, 1):
//     +0xc8 (20, 5, 63, 13) 0x900e9, +0x15c (20, 15, ..) 0x9002c, +0x1f0
//     (20, 25) 0x90122, +0x284 (20, 35) 0x90166 (states 2..5); a local
//     string "Blah" (string(string(chars)) inlined) for the CTextButton
//     (string) 0x41b470 +0x318 (ScaleBy4(20, 45, 63, 53), &text, 1,
//     0x20000, 1), the string destroyed; +0x3ac (20, 55) 0x90000, +0x440
//     (20, 65) 0x90001, +0x4d4 (20, 75) 0x90002, +0x568 (20, 100) 0x900d3,
//     +0x5fc (20, 110) 0x90123, +0x690 (20, 120) 0x900d4, +0x724 (20, 135)
//     0x90003, +0x7b8 (20, 85) 0x900d5 (each 8 high; states 13..20); a
//     local string "" for the CStaticText 0x41c3e0 +0x84c (ScaleBy4(8, 143,
//     195, 149), &text, 0x24), destroyed;
//   nine member functors (vtable 0x657b04: {vtable, this, handler, 0, 0})
//     at +0x890 OnTutorialButton 0x4753c0, +0x8a8 OnCampaignButton
//     0x475a20, +0x8c0 OnOptionButton 0x475640, +0x8d8 OnHelpButton
//     0x4763c0, +0x8f0 OnCredits 0x476770, +0x908 OnSinglePlayerButton
//     0x475e40, +0x920 0x475e70 (the LAN button), +0x938 0x4760b0, +0x950
//     NoOp_ret4 0x582530;
//   the vtables (+0 0x657afc, +0x38 0x657af0, element 0x657a6c), vtordisp
//     displacement - 0x968;
//   the +0x318 button: SetChecked 0x41aa20(GameConfig byte +0x189 0x414030,
//     the whole EAX); its text: CGraphicsData::TextAddress 0x5faaa0(byte
//     +0x189 ? 0x90170 : 0x90171, -1) into a local string (two different
//     inlinings of string(string(chars))), SetText 0x41b810, destroyed;
//   the background (+0xb4): GuiImagePointer 0x20006 when GameConfig::
//     Dword28 0x4120a0 is 0; with HasAmazons 0x413bd0 0x300002 /
//     0x300003 (by Dword28) and SetGfxFile 0x41acb0(0x300000) on the 13
//     buttons; with GfxGroup61 0x413be0 0x3d0001 / 0x3d0002 and
//     SetGfxFile(0x3d0000); SetStyle 0x41b960(10) on the 13 buttons;
//   the buttons' functors (+0x38 of each): +0xc8 -> +0x890, +0x690 ->
//     +0x8f0, +0x318 -> +0x8c0, +0x3ac -> +0x908, +0x440 -> +0x920, +0x4d4
//     -> +0x938, +0x568 and +0x5fc -> +0x8d8, +0x15c, +0x1f0 and +0x284 ->
//     +0x8a8, +0x724 -> +0x950; +0x7fc = 22 (the +0x7b8 button's result);
//     +0x768 = 1 (the +0x724 button's result);
//   with HasAmazons and not HasMissionCD 0x413bc0: SetImages 0x41acc0
//     (0x300000, 1, 1, -1) on +0x1f0;
//   AddChild 0x416f10 on the group part (+0x38): the elements of +0xc8,
//     +0x15c; ShowChild 0x417090(HasMissionCD || HasAmazons, element of
//     +0x1f0); with HasAmazons +0x284; with Byte15A 0x414020 +0x5fc;
//     then +0x3ac, +0x440, +0x4d4, +0x7b8, +0x568, +0x690, +0x724, +0x318
//     and the static text itself; SetCancelButton 0x427930(+0x724);
//   the version: sprintf 0x61f27e("Version %i.%2i", g_versionNumber / 100,
//     g_versionNumber % 100), built into a string by value (in the
//     original over sprintf's argument area) for CStaticText::SetText
//     0x41c810 on +0x84c.
// The local strings' allocator byte is an unwritten byte of the original's
// frame (esp+0x13); ours 0 (docs/reimplementation_notes.md, "Uninitialized
// stack data in general"): the strings are locals or passed to SetText,
// which takes over the text; the byte is never read. The original builds
// the strings from constant texts with a branch for a null text that is
// never taken; ours leaves it out.
// Unwinding (funcinfo 0x676aa8): the local strings, the members in reverse
// order, the CDialog part and (most derived) the element, as the C++ compiler
// does for ours.

#include "game/ui/main_menu_methods.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/format.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <array>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void __cdecl NoOp_ret4();

// Purpose: The handler of the main menu's quit button: nothing (the button's
// result ends the menu): NoOp_ret4 (0x582530) under this type (S3RE_FOLDED,
// game/call.h).
void __fastcall CMainMenu_OnQuitButton(CMainMenu* /*self*/, void* /*edx*/, ui::CScreenElement* /*sender*/) {}
S3RE_FOLDED(0x00582530, NoOp_ret4, CMainMenu_OnQuitButton);

namespace {

using ui::CTextButton;
namespace build = ui::build;

constexpr std::uint32_t kBackgroundImage = 0x20005;
constexpr std::uint32_t kPlainBackground = 0x20006;
constexpr std::uint32_t kAmazonBackground = 0x300002;   // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kAmazonBackground2 = 0x300003;  // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kAmazonGfx = 0x300000;          // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kGroup61Background = 0x3d0001;  // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kGroup61Background2 = 0x3d0002;  // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kGroup61Gfx = 0x3d0000;         // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kButtonGfx = 0x20000;
constexpr std::uint32_t kButtonStyle = 10;
constexpr std::uint32_t kOptionTextOn = 0x90170;   // raw-ok: a text id
constexpr std::uint32_t kOptionTextOff = 0x90171;  // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kStaticTextFlags = 0x24;
constexpr std::uint32_t kLoadGameResult = 22;
constexpr std::uint32_t kQuitResult = 1;
constexpr std::int32_t kVersionDivisor = 100;
constexpr RECT kScreen{0, 0, 800, 600};

// A menu button's place: 20..63 wide, 8 high from `top` (in units of 4 pixels).
constexpr Place ButtonAt(LONG top) { return Place{Scaled(20, top, 63, top + 8)}; }

bool Flag(std::uint32_t value) { return static_cast<std::uint8_t>(value) != 0; }

// Every menu button, in the order the original re-skins them.
std::array<CTextButton*, 13> Buttons(CMainMenu* menu) {
    return {
        &menu->tutorial_button,
        &menu->campaign_button,
        &menu->mission_cd_button,
        &menu->amazon_campaign_button,
        &menu->option_button,
        &menu->single_player_button,
        &menu->lan_button,
        &menu->internet_button,
        &menu->help_button,
        &menu->tips_button,
        &menu->credits_button,
        &menu->quit_button,
        &menu->load_game_button,
    };
}

void SetGraphics(CMainMenu* menu, std::uint32_t file) {
    for (CTextButton* const button : Buttons(menu)) {
        button->SetGfxFile(file);
    }
}

}  // namespace

CMainMenu::CMainMenu(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCMainMenu_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCMainMenu))),
      CDialog(kScreen, build::GuiImage(graphicsData, kBackgroundImage)),
      draw_thread(drawThread),
      graphics(graphicsData),
      tutorial_button(ButtonAt(5), 0x900e9, 0, kButtonGfx),
      campaign_button(ButtonAt(15), 0x9002c, 0, kButtonGfx),
      mission_cd_button(ButtonAt(25), 0x90122, 0, kButtonGfx),
      amazon_campaign_button(ButtonAt(35), 0x90166, 0, kButtonGfx),
      option_button(ButtonAt(45), TextCopy(texts::kBlah.c_str()).get(), 1, kButtonGfx),  // (its text is set below)
      single_player_button(ButtonAt(55), 0x90000, 0, kButtonGfx),
      lan_button(ButtonAt(65), 0x90001, 0, kButtonGfx),
      internet_button(ButtonAt(75), 0x90002, 0, kButtonGfx),
      help_button(ButtonAt(100), 0x900d3, 0, kButtonGfx),
      tips_button(ButtonAt(110), 0x90123, 0, kButtonGfx),
      credits_button(ButtonAt(120), 0x900d4, 0, kButtonGfx),
      quit_button(ButtonAt(135), 0x90003, 0, kButtonGfx),
      load_game_button(ButtonAt(85), 0x900d5, 0, kButtonGfx),
      version_text(Place{Scaled(8, 143, 195, 149)}, &kNoCaption, kStaticTextFlags),
      tutorial_functor(this, S3RE_CALL(0x004753c0, CMainMenu_OnTutorialButton)),
      campaign_functor(this, S3RE_CALL(0x00475a20, CMainMenu_OnCampaignButton)),
      option_functor(this, S3RE_CALL(0x00475640, CMainMenu_OnOptionButton)),
      help_functor(this, S3RE_CALL(0x004763c0, CMainMenu_OnHelpButton)),
      credits_functor(this, S3RE_CALL(0x00476770, CMainMenu_OnCredits)),
      single_player_functor(this, S3RE_CALL(0x00475e40, CMainMenu_OnSinglePlayerButton)),
      lan_functor(this, S3RE_CALL(0x00475e70, CMainMenu_OnLanButton)),
      internet_functor(this, S3RE_CALL(0x004760b0, CMainMenu_OnInternetButton)),
      quit_functor(this, S3RE_CALL(0x00582530, CMainMenu_OnQuitButton)) {
    S3RE_PART_FUNCTION(CMainMenu_ConstructPart, 20);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCMainMenu_group);
    S3RE_ORIGINAL_VTABLE(this, kCMainMenu);
    S3RE_ORIGINAL_VTABLE(Element(), kCMainMenu_element);
    GameConfig& config = g_config.get();
    option_button.SetChecked(config.GetByte189());
    // 0x474818 / 0x474a2c: the option button's text.
    const std::uint32_t optionText = config.GetByte189() != 0 ? kOptionTextOn : kOptionTextOff;
    option_button.SetText(TextCopy(graphics->TextAddress(optionText, kAnyVariant)).get());

    // 0x474c4a: the background and the button graphics.
    if (config.Dword28() == 0) {
        background = gfx::GuiImage(graphics, kPlainBackground);
    }
    if (Flag(config.HasAmazons())) {
        background = gfx::GuiImage(graphics, config.Dword28() == 0 ? kAmazonBackground : kAmazonBackground2);
        SetGraphics(this, kAmazonGfx);
    }
    if (Flag(config.GfxGroup61())) {
        background = gfx::GuiImage(graphics, config.Dword28() == 0 ? kGroup61Background : kGroup61Background2);
        SetGraphics(this, kGroup61Gfx);
    }
    for (CTextButton* const button : Buttons(this)) {
        button->SetStyle(kButtonStyle);
    }

    // 0x474f7a: the buttons' functors and results.
    tutorial_button.click_functor = &tutorial_functor;
    credits_button.click_functor = &credits_functor;
    option_button.click_functor = &option_functor;
    single_player_button.click_functor = &single_player_functor;
    lan_button.click_functor = &lan_functor;
    internet_button.click_functor = &internet_functor;
    help_button.click_functor = &help_functor;
    tips_button.click_functor = &help_functor;
    // The three campaign buttons share OnCampaignButton.
    campaign_button.click_functor = &campaign_functor;
    mission_cd_button.click_functor = &campaign_functor;
    amazon_campaign_button.click_functor = &campaign_functor;
    load_game_button.command_id = kLoadGameResult;
    quit_button.click_functor = &quit_functor;
    quit_button.command_id = kQuitResult;

    if (Flag(config.HasAmazons()) && !Flag(config.HasMissionCD())) {
        mission_cd_button.SetImages(kAmazonGfx, 1, 1, kAnyVariant);
    }

    // 0x475034: the children.
    CScreenGroup::AddChild(tutorial_button.Element());
    CScreenGroup::AddChild(campaign_button.Element());
    const bool showMissionCd = Flag(config.HasMissionCD()) || Flag(config.HasAmazons());
    ShowChild(showMissionCd ? 1u : 0u, mission_cd_button.Element());
    if (Flag(config.HasAmazons())) {
        CScreenGroup::AddChild(amazon_campaign_button.Element());
    }
    if (Flag(config.Byte15A())) {
        CScreenGroup::AddChild(tips_button.Element());
    }
    CScreenGroup::AddChild(single_player_button.Element());
    CScreenGroup::AddChild(lan_button.Element());
    CScreenGroup::AddChild(internet_button.Element());
    CScreenGroup::AddChild(load_game_button.Element());
    CScreenGroup::AddChild(help_button.Element());
    CScreenGroup::AddChild(credits_button.Element());
    CScreenGroup::AddChild(quit_button.Element());
    CScreenGroup::AddChild(option_button.Element());
    CScreenGroup::AddChild(&version_text);
    SetCancelButton(&quit_button);

    // 0x47524b: the version text, "Version %i.%2i" (C division).
    char version[1024];
    const std::int32_t number = g_versionNumber;
    msvc6::Sprintf(version, texts::kVersionFormat.c_str(), number / kVersionDivisor, number % kVersionDivisor);
    SetLabel(version_text, version);
}

extern "C" CMainMenu* __fastcall CMainMenu_ConstructPart(CMainMenu* self, S3RE_PART_EDX(void* edx) gfx::CGraphicsData* graphicsData,
                                                         menus::CDrawThread* drawThread,
                                                         std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the game's main menu: the column of menu buttons
// (tutorial, campaigns, single player, LAN, options, help, credits, quit and
// others; the Amazon add-on or another graphics set re-skins them), the
// handlers behind them and the version text.
s3re::game::CMainMenu* __fastcall CMainMenu_Construct(CMainMenu* dialog, void*, gfx::CGraphicsData* graphicsData,
                                              menus::CDrawThread* drawThread, std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CMainMenu_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphicsData, drawThread, mostDerived);
    });
}

S3RE_HOOK(0x00474010, CMainMenu_Construct, decltype(&CMainMenu_Construct), Original_CMainMenu_Construct, CMainMenu_Construct);

#if S3RE_WITH_TESTS
namespace {

namespace kit = ui::kit;

constexpr std::size_t kGraphics = 0x0100;  // the graphics data (only passed on)

void Compare(test::Context& ctx, decltype(&CMainMenu_Construct) ours, int cases) {
    kit::Stubs stubs;
    stubs.This<0x00414030, 0>()   // GetMemberByte189
        .This<0x004120a0, 0>()    // GameConfig::Dword28
        .This<0x00413bc0, 0>()    // GameConfig::HasMissionCD
        .This<0x00413bd0, 0>()    // GameConfig::HasAmazons
        .This<0x00413be0, 0>()    // GameConfig::GfxGroup61
        .This<0x00414020, 0>()    // GameConfig::Byte15A
        .This<0x00417090, 2>();   // CScreenGroup::ShowChild
    const auto with = [](decltype(&CMainMenu_Construct) fn) {
        return [fn](CMainMenu* dialog, test::Rng& r, std::uint32_t mostDerived) {
            g_versionNumber = static_cast<std::int32_t>(r.Chance(1, 4) ? r.Next32() : 100 + r.Below(1000));
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(kit::Current().base + kGraphics),
                      reinterpret_cast<menus::CDrawThread*>(kit::Current().base + kGraphics + 0x10), mostDerived);
        };
    };
    const std::int32_t savedVersion = g_versionNumber;
    kit::CompareDialogConstructors<CMainMenu>(ctx, "CMainMenu", cases, 90, vbtables::kCMainMenu,
                                              vbtables::kCMainMenu_group, with(Original_CMainMenu_Construct),
                                              with(ours),
                                              [](CMainMenu* dialog) { dialog->version_text.text.allocator = 0; });
    g_versionNumber = savedVersion;
}

// Wrong: the quit button's result 2.
CMainMenu* __fastcall WrongConstruct(CMainMenu* self, void* edx, gfx::CGraphicsData* graphicsData,
                                     menus::CDrawThread* drawThread, std::uint32_t mostDerived) {
    CMainMenu* const result = CMainMenu_Construct(self, edx, graphicsData, drawThread, mostDerived);
    self->quit_button.command_id = 2;
    return result;
}

}  // namespace

S3RE_TEST(MainMenuConstruct_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CMainMenu_Construct, 600);
    S3RE_EXPECT(kit::g_dialogsThrown > 60);
}

S3RE_TEST(MainMenuConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
