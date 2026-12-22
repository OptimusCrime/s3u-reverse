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
// Unwinding (funcinfo 0x676aa8, 41 states): the members (~CScreenElement
// 0x4156b0 with the base flag, ~CDialog 0x42a0a0, ~CTextButton 0x439520,
// ~CStaticText 0x41c580) and the local strings (~string 0x401b60 or
// _Tidy_free 0x401d20) as the map gives them. Ours the same in a __finally.

#include "game/ui/main_menu_methods.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "msvc6/format.h"

#include <windows.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
std::int32_t __cdecl Crt_sprintf(char* buffer, const char* format, ...);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
s3re::game::gfx::GfxDword* __fastcall CGraphicsData_GuiImagePointer(gfx::CGraphicsData* self, void*, s3re::game::gfx::GfxDword* out, std::uint32_t id);
RECT* __stdcall Lobby_ScaleBy4_44c450(RECT* out, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                              std::uint32_t d);
// graphics/graphics_helpers.cpp
// ui/text_button.cpp
s3re::game::ui::CTextButton* __fastcall CTextButton_Construct(s3re::game::ui::CTextButton* self, void*, const RECT* rect, const msvc6::String* text,
                                                std::uint32_t toggle, std::uint32_t file, std::uint32_t mostDerived);
s3re::game::ui::CTextButton* __fastcall CTextButton_ConstructTextId(s3re::game::ui::CTextButton* self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t toggle, std::uint32_t file,
                                                      std::uint32_t mostDerived);
// ui/screen_element.cpp
// ui/ui_control_constructors.cpp
// ui/ui_dialog_setters.cpp
// ui/ui_group_children.cpp
// ui/ui_group_members.cpp
// ui/ui_static_text.cpp
void __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);
ui::CStaticText* __fastcall CStaticText_Construct(s3re::game::ui::CStaticText* self, void*, const RECT* rect, const msvc6::String* text,
                                       std::uint32_t font);
// ui/ui_text_button_text.cpp
// ai/ai_constant_slots.cpp
void __cdecl NoOp_ret4();

// Purpose: The handler of the main menu's quit button: nothing (the button's
// result ends the menu): NoOp_ret4 (0x582530) under this type (S3RE_FOLDED,
// game/call.h).
void __fastcall CMainMenu_OnQuitButton(CMainMenu* /*self*/, void* /*edx*/, ui::CScreenElement* /*sender*/) {}
S3RE_FOLDED(0x00582530, NoOp_ret4, CMainMenu_OnQuitButton);

namespace {

using msvc6::String;
using namespace ui::dialog;
namespace build = ui::build;
using build::Address;
using ui::CScreenElement;
using ui::StoreOwnVtables;
using ui::CTextButton;

constexpr std::uintptr_t kElementConstruct = 0x00415610;     // CScreenElement::CScreenElement()
S3RE_CODE_CONSTANT std::uintptr_t kElementDestroy = S3RE_CODE(0x004156b0, CScreenElement_Destroy);       // CScreenElement::~CScreenElement
constexpr std::uintptr_t kDialogConstruct = 0x00427850;      // CDialog::CDialog(rect, background, mostDerived)
S3RE_CODE_CONSTANT std::uintptr_t kDialogDestroy = S3RE_CODE(0x0042a0a0, CDialog_Destroy);        // CDialog::~CDialog
constexpr std::uintptr_t kGuiImage = 0x005fac70;             // CGraphicsData::GuiImagePointer(out, id)
constexpr std::uintptr_t kTextAddress = 0x005faaa0;          // CGraphicsData::TextAddress(id, variant)
constexpr std::uintptr_t kScaleBy4 = 0x0044c450;             // Lobby_ScaleBy4(out, l, t, r, b)
constexpr std::uintptr_t kTextIdButton = 0x0041b640;         // CTextButton::CTextButton (text id)
constexpr std::uintptr_t kTextButton = 0x0041b470;           // CTextButton::CTextButton (string)
S3RE_CODE_CONSTANT std::uintptr_t kButtonDestroy = S3RE_CODE(0x00439520, CompleteDestructor_439520);        // ~CTextButton
constexpr std::uintptr_t kStaticTextConstruct = 0x0041c3e0;  // CStaticText::CStaticText (string)
S3RE_CODE_CONSTANT std::uintptr_t kStaticTextDestroy = S3RE_CODE(0x0041c580, CStaticText_Destroy);    // ~CStaticText
constexpr std::uintptr_t kStaticSetText = 0x0041c810;        // CStaticText::SetText (string by value)
constexpr std::uintptr_t kButtonSetText = 0x0041b810;        // CTextButton::SetText(const string*)
S3RE_CODE_CONSTANT std::uintptr_t kSetChecked = S3RE_CODE(0x0041aa20, CButton_SetChecked);           // CButton::SetChecked
constexpr std::uintptr_t kSetGfxFile = 0x0041acb0;           // CImageButton::SetGfxFile
constexpr std::uintptr_t kSetImages = 0x0041acc0;            // CImageButton::SetImages
constexpr std::uintptr_t kSetStyle = 0x0041b960;             // CTextButton::SetStyle
constexpr std::uintptr_t kAddChild = 0x00416f10;             // CScreenGroup::AddChild
constexpr std::uintptr_t kShowChild = 0x00417090;            // CScreenGroup::ShowChild(show, element)
constexpr std::uintptr_t kSetCancelButton = 0x00427930;      // CDialog::SetCancelButton
S3RE_CODE_CONSTANT std::uintptr_t kConfigByte189 = S3RE_CODE(0x00414030, GetMemberByte189);        // GetMemberByte189 (on g_config)
S3RE_CODE_CONSTANT std::uintptr_t kConfigDword28 = S3RE_CODE(0x004120a0, GameConfig_Dword28);        // GameConfig::Dword28
S3RE_CODE_CONSTANT std::uintptr_t kHasMissionCD = S3RE_CODE(0x00413bc0, GameConfig_HasMissionCD);        // GameConfig::HasMissionCD
S3RE_CODE_CONSTANT std::uintptr_t kHasAmazons = S3RE_CODE(0x00413bd0, GameConfig_HasAmazons);    // GameConfig::HasAmazons
S3RE_CODE_CONSTANT std::uintptr_t kGfxGroup61 = S3RE_CODE(0x00413be0, GameConfig_GfxGroup61);           // GameConfig::GfxGroup61
S3RE_CODE_CONSTANT std::uintptr_t kConfigByte15A = S3RE_CODE(0x00414020, GameConfig_Byte15A);        // GameConfig::Byte15A
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);        // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);       // std::string::_Tidy(true)

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kDialogEnd = offsetof(CMainMenu, graphics);
constexpr std::size_t kTextField = offsetof(CMainMenu, version_text);
constexpr std::size_t kElement = sizeof(CMainMenu) - sizeof(ui::CScreenElement);

// The buttons (CTextButton, 0x94 bytes each).
constexpr std::size_t kTutorialButton = offsetof(CMainMenu, tutorial_button);
constexpr std::size_t kButton15c = offsetof(CMainMenu, campaign_button);
constexpr std::size_t kButton1f0 = offsetof(CMainMenu, mission_cd_button);
constexpr std::size_t kButton284 = offsetof(CMainMenu, amazon_campaign_button);
constexpr std::size_t kOptionButton = offsetof(CMainMenu, option_button);
constexpr std::size_t kSinglePlayerButton = offsetof(CMainMenu, single_player_button);
constexpr std::size_t kLanButton = offsetof(CMainMenu, lan_button);
constexpr std::size_t kButton4d4 = offsetof(CMainMenu, internet_button);
constexpr std::size_t kHelpButton = offsetof(CMainMenu, help_button);
constexpr std::size_t kButton5fc = offsetof(CMainMenu, tips_button);
constexpr std::size_t kCreditsButton = offsetof(CMainMenu, credits_button);
constexpr std::size_t kQuitButton = offsetof(CMainMenu, quit_button);
constexpr std::size_t kButton7b8 = offsetof(CMainMenu, load_game_button);

constexpr std::uint32_t kBackgroundImage = 0x20005;
constexpr std::uint32_t kPlainBackground = 0x20006;
constexpr std::uint32_t kAmazonBackground = 0x300002;  // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kAmazonBackground2 = 0x300003;  // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kAmazonGfx = 0x300000;  // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kGroup61Background = 0x3d0001;  // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kGroup61Background2 = 0x3d0002;  // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kGroup61Gfx = 0x3d0000;  // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kButtonGfx = 0x20000;
constexpr std::uint32_t kButtonStyle = 10;
constexpr std::uint32_t kOptionTextOn = 0x90170;   // raw-ok: a text id
constexpr std::uint32_t kOptionTextOff = 0x90171;  // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kStaticTextFlags = 0x24;
constexpr std::uint32_t kAll = 0xffffffffu;  // the literal -1 of the inlined copies
constexpr std::int32_t kVersionDivisor = 100;
constexpr LONG kScreenWidth = 800;
constexpr LONG kScreenHeight = 600;

// The local strings of the original (esp+0x24, +0x14, +0x38, +0x4c) and
// the by-value argument of the last SetText.
struct Frame {
    String text;      // the option button's text, later its label
    String chars;     // string(chars)
    String copy;      // string(string(chars))
    String text2;     // the static text's string
    String argument;  // SetText's argument
};

enum Slot : std::uint8_t { kText, kChars, kCopy, kText2, kArgument, kObject };
struct FrameUnwind {
    int toState;
    Slot slot;
    std::uintptr_t destroy;
    std::size_t offset;  // kObject: the member
};

// funcinfo 0x676aa8. In states 39 and 40 (the version string) the temporaries
// are `copy` (esp+0x38) and `chars` (esp+0x14), in that order.
S3RE_CODE_CONSTANT FrameUnwind kUnwindMap[] = {
    {-1, kObject, kElementDestroy, kElement},              // 0 (with the base flag)
    {0, kObject, kDialogDestroy, kDialogEnd},              // 1
    {1, kObject, kButtonDestroy, kTutorialButton},         // 2
    {2, kObject, kButtonDestroy, kButton15c},              // 3
    {3, kObject, kButtonDestroy, kButton1f0},              // 4
    {4, kObject, kButtonDestroy, kButton284},              // 5
    {5, kText, kStringTidyFree, 0},                        // 6
    {6, kChars, kStringTidyFree, 0},                       // 7
    {7, kCopy, kStringTidyFree, 0},                        // 8
    {5, kText, kStringDestroy, 0},                         // 9
    {9, kObject, kButtonDestroy, kOptionButton},           // 10
    {5, kObject, kButtonDestroy, kOptionButton},           // 11
    {11, kText, kStringTidyFree, 0},                       // 12
    {11, kObject, kButtonDestroy, kSinglePlayerButton},    // 13
    {13, kObject, kButtonDestroy, kLanButton},             // 14
    {14, kObject, kButtonDestroy, kButton4d4},             // 15
    {15, kObject, kButtonDestroy, kHelpButton},            // 16
    {16, kObject, kButtonDestroy, kButton5fc},             // 17
    {17, kObject, kButtonDestroy, kCreditsButton},         // 18
    {18, kObject, kButtonDestroy, kQuitButton},            // 19
    {19, kObject, kButtonDestroy, kButton7b8},             // 20
    {20, kText2, kStringTidyFree, 0},                      // 21
    {21, kChars, kStringTidyFree, 0},                      // 22
    {22, kCopy, kStringTidyFree, 0},                       // 23
    {20, kText2, kStringDestroy, 0},                       // 24
    {24, kObject, kStaticTextDestroy, kTextField},         // 25
    {20, kObject, kStaticTextDestroy, kTextField},         // 26
    {26, kText2, kStringTidyFree, 0},                      // 27
    {26, kText, kStringTidyFree, 0},                       // 28
    {28, kChars, kStringTidyFree, 0},                      // 29
    {29, kCopy, kStringTidyFree, 0},                       // 30
    {26, kText, kStringDestroy, 0},                        // 31
    {26, kText, kStringTidyFree, 0},                       // 32
    {26, kText, kStringTidyFree, 0},                       // 33
    {33, kChars, kStringTidyFree, 0},                      // 34
    {34, kCopy, kStringTidyFree, 0},                       // 35
    {26, kText, kStringDestroy, 0},                        // 36
    {26, kText, kStringTidyFree, 0},                       // 37
    {26, kArgument, kStringTidyFree, 0},                   // 38
    {38, kCopy, kStringTidyFree, 0},                       // 39
    {39, kChars, kStringTidyFree, 0},                      // 40
};

void UnwindFrame(ui::CDialog* dialog, Frame& frame, int state, bool builtBase) {
    String* const slots[] = {&frame.text, &frame.chars, &frame.copy, &frame.text2, &frame.argument};
    while (state >= 0) {
        const FrameUnwind& entry = kUnwindMap[state];
        if (entry.slot == kObject) {
            if (state != 0 || builtBase) {
                CallThis(entry.destroy, Address(dialog) + entry.offset);
            }
        } else {
            CallThis(entry.destroy, slots[entry.slot]);
        }
        state = entry.toState;
    }
}

// The inlined _Tidy(true): release the buffer, empty the fields.
void TidyInline(String* s) {
    if (s->ptr != nullptr) {
        msvc6::detail::Release(s->ptr);
    }
    msvc6::detail::Clear(s);
}

// The empty string the compiler builds in place: the allocator byte (the
// original's unwritten frame byte, 0 here), then _Tidy(false).
void MakeEmpty(String* s) {
    s->allocator = 0;
    msvc6::String_Tidy(s, nullptr, 0);
}

// The inlined `target = string(string(chars))`: the two temporaries, the
// states while each exists (`charsState`, `copyState`, `assignState`
// while the result is assigned), then both freed.
void AssignThroughTemporaries(Frame& frame, String* target, const char* chars, volatile int& state,
                              int charsState, int copyState, int assignState) {
    state = charsState;
    MakeEmpty(&frame.chars);
    msvc6::String_AssignChars(&frame.chars, nullptr, chars, msvc6::detail::Length(chars));
    state = copyState;
    MakeEmpty(&frame.copy);
    msvc6::String_AssignSubstr(&frame.copy, nullptr, &frame.chars, 0, kAll);
    state = assignState;
    msvc6::String_AssignSubstr(target, nullptr, &frame.copy, 0, msvc6::detail::Npos());
    state = copyState;
    TidyInline(&frame.copy);
    TidyInline(&frame.chars);
}

// The inlined ~string: split, erase(0, npos) (detail::Erase splits a
// shared buffer first), then free in `freeState`.
void DestroyInline(String* s, volatile int& state, int freeState) {
    msvc6::detail::Erase(s, 0, msvc6::detail::Npos());
    state = freeState;
    msvc6::String_Tidy(s, nullptr, 1);
}

std::uint32_t Config(std::uintptr_t getter) { return CallThis(getter, g_config.address()); }
bool ConfigFlag(std::uintptr_t getter) { return static_cast<std::uint8_t>(Config(getter)) != 0; }

// Every menu button, in the order the original re-skins them.
std::array<CTextButton*, 13> Buttons(CMainMenu* dialog) {
    return {
        &dialog->tutorial_button,
        &dialog->campaign_button,
        &dialog->mission_cd_button,
        &dialog->amazon_campaign_button,
        &dialog->option_button,
        &dialog->single_player_button,
        &dialog->lan_button,
        &dialog->internet_button,
        &dialog->help_button,
        &dialog->tips_button,
        &dialog->credits_button,
        &dialog->quit_button,
        &dialog->load_game_button,
    };
}

// The option button's text (0x474818..0x474a27 and 0x474a2c..0x474c47):
// TextAddress's text into a local string, SetText, the string destroyed.
void SetOptionText(CMainMenu* dialog, Frame& frame, volatile int& state, bool on) {
    const auto* const chars =
        dialog->graphics->TextAddress(on ? kOptionTextOn : kOptionTextOff, kAnyVariant);
    MakeEmpty(&frame.text);
    const int base = on ? 28 : 33;
    state = base;
    if (chars != nullptr) {
        AssignThroughTemporaries(frame, &frame.text, chars, state, base, base + 1, base + 2);
    }
    state = base + 3;
    dialog->option_button.SetText(&frame.text);
    state = base + 4;
    DestroyInline(&frame.text, state, 26);
}

}  // namespace

s3re::game::CMainMenu* __fastcall CMainMenu_Construct(s3re::game::CMainMenu* self, void* edx, gfx::CGraphicsData* graphicsData,
                                              menus::CDrawThread* drawThread, std::uint32_t mostDerived);
using MainMenuConstructFn = decltype(&CMainMenu_Construct);

S3RE_HOOK(0x00474010, CMainMenu_Construct, decltype(&CMainMenu_Construct), Original_CMainMenu_Construct, CMainMenu_Construct);

// Purpose: Builds the game's main menu: the column of menu buttons
// (tutorial, campaigns, single player, LAN, options, help, credits, quit and
// others; the Amazon add-on or another graphics set re-skins them), the
// handlers behind them and the version text.
s3re::game::CMainMenu* __fastcall CMainMenu_Construct(CMainMenu* dialog, void*, gfx::CGraphicsData* graphicsData,
                                              menus::CDrawThread* drawThread, std::uint32_t mostDerived) {
    Frame frame;
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            build::StartMostDerived(dialog, vbtables::kCMainMenu, vbtables::kCMainMenu_group);
            builtBase = true;
            state = 0;
        }
        auto* const graphics = graphicsData;
        const std::uint32_t background = build::GuiImage(graphics, kBackgroundImage);
        const RECT screen{0, 0, kScreenWidth, kScreenHeight};
        dialog->CDialog::Construct(screen, background, 0);
        dialog->graphics = graphics;
        state = 1;
        dialog->draw_thread = drawThread;

        build::Layout layout;
        // A menu button with a text id: 20..63 wide, 8 high from `top`.
        const auto button = [&](CTextButton& control, std::int32_t top, std::uint32_t textId, int builtState) {
            control.ConstructTextId(layout.At(20, top, 63, top + 8), textId, 0, kButtonGfx, 1);
            state = builtState;
        };
        button(dialog->tutorial_button, 5, 0x900e9, 2);
        button(dialog->campaign_button, 15, 0x9002c, 3);
        button(dialog->mission_cd_button, 25, 0x90122, 4);
        button(dialog->amazon_campaign_button, 35, 0x90166, 5);

        // 0x4741a8: the option button with the string "Blah" (its text is
        // set below).
        MakeEmpty(&frame.text);
        AssignThroughTemporaries(frame, &frame.text, texts::kBlah.c_str(), state, 6, 7, 8);
        state = 9;
        dialog->option_button.Construct(layout.At(20, 45, 63, 53), &frame.text, 1, kButtonGfx, 1);
        state = 12;
        DestroyInline(&frame.text, state, 11);

        button(dialog->single_player_button, 55, 0x90000, 13);
        button(dialog->lan_button, 65, 0x90001, 14);
        button(dialog->internet_button, 75, 0x90002, 15);
        button(dialog->help_button, 100, 0x900d3, 16);
        button(dialog->tips_button, 110, 0x90123, 17);
        button(dialog->credits_button, 120, 0x900d4, 18);
        button(dialog->quit_button, 135, 0x90003, 19);
        button(dialog->load_game_button, 85, 0x900d5, 20);

        // 0x4744f8: the version text field with an empty string.
        MakeEmpty(&frame.text2);
        AssignThroughTemporaries(frame, &frame.text2, texts::kEmpty.c_str(), state, 21, 22, 23);
        state = 24;
        dialog->version_text.Construct(layout.At(8, 143, 195, 149), &frame.text2, kStaticTextFlags);
        state = 27;
        DestroyInline(&frame.text2, state, 26);

        ::new (&dialog->tutorial_functor)
            ui::CDefaultFunctor<CMainMenu>(dialog, S3RE_CALL(0x004753c0, CMainMenu_OnTutorialButton));
        ::new (&dialog->campaign_functor)
            ui::CDefaultFunctor<CMainMenu>(dialog, S3RE_CALL(0x00475a20, CMainMenu_OnCampaignButton));
        ::new (&dialog->option_functor)
            ui::CDefaultFunctor<CMainMenu>(dialog, S3RE_CALL(0x00475640, CMainMenu_OnOptionButton));
        ::new (&dialog->help_functor)
            ui::CDefaultFunctor<CMainMenu>(dialog, S3RE_CALL(0x004763c0, CMainMenu_OnHelpButton));
        ::new (&dialog->credits_functor)
            ui::CDefaultFunctor<CMainMenu>(dialog, S3RE_CALL(0x00476770, CMainMenu_OnCredits));
        ::new (&dialog->single_player_functor)
            ui::CDefaultFunctor<CMainMenu>(dialog, S3RE_CALL(0x00475e40, CMainMenu_OnSinglePlayerButton));
        ::new (&dialog->lan_functor)
            ui::CDefaultFunctor<CMainMenu>(dialog, S3RE_CALL(0x00475e70, CMainMenu_OnLanButton));
        ::new (&dialog->internet_functor)
            ui::CDefaultFunctor<CMainMenu>(dialog, S3RE_CALL(0x004760b0, CMainMenu_OnInternetButton));
        ::new (&dialog->quit_functor)
            ui::CDefaultFunctor<CMainMenu>(dialog, S3RE_CALL(0x00582530, CMainMenu_OnQuitButton));
        StoreOwnVtables(dialog, vtables::kCMainMenu, vtables::kCMainMenu_group,
                        vtables::kCMainMenu_element);

        dialog->option_button.SetChecked(Config(kConfigByte189));  // the whole EAX, as the original
        SetOptionText(dialog, frame, state, ConfigFlag(kConfigByte189));

        // 0x474c4a: the background and the button graphics.
        if (Config(kConfigDword28) == 0) {
            dialog->background = build::GuiImage(graphics, kPlainBackground);
        }
        if (ConfigFlag(kHasAmazons)) {
            dialog->background =
                build::GuiImage(graphics, Config(kConfigDword28) == 0 ? kAmazonBackground : kAmazonBackground2);
            for (CTextButton* const button : Buttons(dialog)) {
                button->SetGfxFile(kAmazonGfx);
            }
        }
        if (ConfigFlag(kGfxGroup61)) {
            dialog->background =
                build::GuiImage(graphics, Config(kConfigDword28) == 0 ? kGroup61Background : kGroup61Background2);
            for (CTextButton* const button : Buttons(dialog)) {
                button->SetGfxFile(kGroup61Gfx);
            }
        }
        for (CTextButton* const button : Buttons(dialog)) {
            button->SetStyle(kButtonStyle);
        }

        // 0x474f7a: the buttons' functors and results.
        dialog->tutorial_button.click_functor = &dialog->tutorial_functor;
        dialog->credits_button.click_functor = &dialog->credits_functor;
        dialog->option_button.click_functor = &dialog->option_functor;
        dialog->single_player_button.click_functor = &dialog->single_player_functor;
        dialog->lan_button.click_functor = &dialog->lan_functor;
        dialog->internet_button.click_functor = &dialog->internet_functor;
        dialog->help_button.click_functor = &dialog->help_functor;
        dialog->tips_button.click_functor = &dialog->help_functor;
        dialog->campaign_button.click_functor =
            &dialog->campaign_functor;  // the three campaign buttons share OnCampaignButton
        dialog->mission_cd_button.click_functor = &dialog->campaign_functor;
        dialog->amazon_campaign_button.click_functor = &dialog->campaign_functor;
        dialog->load_game_button.command_id = 22;  // the button's result
        dialog->quit_button.click_functor = &dialog->quit_functor;
        dialog->quit_button.command_id = 1;  // the quit button's result

        if (ConfigFlag(kHasAmazons) && !ConfigFlag(kHasMissionCD)) {
            dialog->mission_cd_button.SetImages(kAmazonGfx, 1, 1, kAnyVariant);
        }

        // 0x475034: the children.
        dialog->CScreenGroup::AddChild(dialog->tutorial_button.Element());
        dialog->CScreenGroup::AddChild(dialog->campaign_button.Element());
        ui::CScreenElement* const missionCd = dialog->mission_cd_button.Element();
        const bool showMissionCd = ConfigFlag(kHasMissionCD) || ConfigFlag(kHasAmazons);
        dialog->ShowChild(showMissionCd ? 1u : 0u, missionCd);
        if (ConfigFlag(kHasAmazons)) {
            dialog->CScreenGroup::AddChild(dialog->amazon_campaign_button.Element());
        }
        if (ConfigFlag(kConfigByte15A)) {
            dialog->CScreenGroup::AddChild(dialog->tips_button.Element());
        }
        dialog->CScreenGroup::AddChild(dialog->single_player_button.Element());
        dialog->CScreenGroup::AddChild(dialog->lan_button.Element());
        dialog->CScreenGroup::AddChild(dialog->internet_button.Element());
        dialog->CScreenGroup::AddChild(dialog->load_game_button.Element());
        dialog->CScreenGroup::AddChild(dialog->help_button.Element());
        dialog->CScreenGroup::AddChild(dialog->credits_button.Element());
        dialog->CScreenGroup::AddChild(dialog->quit_button.Element());
        dialog->CScreenGroup::AddChild(dialog->option_button.Element());
        dialog->CScreenGroup::AddChild(&dialog->version_text);
        dialog->SetCancelButton(&dialog->quit_button);

        // 0x47524b: the version text, "Version %i.%2i" (C division).
        char version[1024];
        const std::int32_t number = g_versionNumber;
        msvc6::Sprintf(version, texts::kVersionFormat.c_str(), number / kVersionDivisor, number % kVersionDivisor);
        frame.argument.allocator = 0;  // the original's unwritten frame byte (see the header)
        msvc6::detail::Clear(&frame.argument);
        state = 38;
        frame.copy.allocator = 0;
        msvc6::detail::Clear(&frame.copy);
        msvc6::String_AssignChars(&frame.copy, nullptr, version, msvc6::detail::Length(version));
        state = 39;
        frame.chars.allocator = 0;
        msvc6::detail::Clear(&frame.chars);
        msvc6::String_AssignSubstr(&frame.chars, nullptr, &frame.copy, 0, kAll);
        state = 40;
        msvc6::String_AssignSubstr(&frame.argument, nullptr, &frame.chars, 0, msvc6::detail::Npos());
        TidyInline(&frame.chars);
        TidyInline(&frame.copy);
        state = 26;
        S3RE_CALL(kStaticSetText, CStaticText_SetText)(&dialog->version_text, nullptr,
                                                       frame.argument);  // takes it over
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(dialog, frame, state, builtBase);
        }
    }
    return dialog;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene, every callee a recording stub (strings recorded by contents, the
// by-value one without its allocator byte; TextAddress returns a scene text
// or null; the config getters random); the strings ours on the fake heap;
// g_versionNumber set per case (restored). One case in three makes the n-th
// stub throw.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kVbTables = 0x3f00;
constexpr std::size_t kOptionText = 0x3c00;  // TextAddress's text

std::uint32_t __fastcall DialogStub(std::uint32_t self, void*, RECT rect, std::uint32_t background,
                                    std::uint32_t mostDerived) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     background, mostDerived};
    return dt::LogCall(kDialogConstruct, self, values, 6);
}

std::uint32_t __fastcall SetTextStub(std::uint32_t self, void*, String text) {
    const std::uint32_t values[3] = {scene::Norm(scene::Address(text.ptr)), text.len,
                                     dt::StringContents(scene::Address(&text))};
    msvc6::String_Tidy(&text, nullptr, 1);  // the callee owns its by-value argument
    return dt::LogCall(kStaticSetText, self, values, 3);
}

void Prepare(test::Rng& fill) {
    fill.Fill(scene::Current().scene, scene::kSceneBytes);
    if (fill.Chance(1, 2)) {
        scene::Put32(kThis + kElementVbPtr, vbtables::kCMainMenu);
    } else {
        dt::SceneVbPtr(kThis + kElementVbPtr, kVbTables, static_cast<std::int32_t>(kElement - kElementVbPtr));
    }
    scene::Put32(kThis + kElement, scene::ThisVtableAddress());
    std::size_t table = kVbTables + 0x10;
    for (CTextButton* const button : Buttons(reinterpret_cast<CMainMenu*>(kThis))) {
        dt::SceneVbPtr(reinterpret_cast<std::uintptr_t>(button) + 4, table, 0x40 + static_cast<std::int32_t>(table & 0x30));
        table += 0x10;
    }
    scene::PutText(fill, kOptionText);
}

void Compare(test::Context& ctx, MainMenuConstructFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kElementConstruct, 0>()
        .This<kElementDestroy, 0>()
        .This<kDialogDestroy, 0>()
        .This<kGuiImage, 2>()
        .This<kTextAddress, 2>()
        .This<kScaleBy4, 5>()
        .This<kTextIdButton, 5>()
        .This<kTextButton, 5>()
        .This<kButtonDestroy, 0>()
        .This<kStaticTextConstruct, 3>()
        .This<kStaticTextDestroy, 0>()
        .This<kButtonSetText, 1>()
        .This<kSetChecked, 1>()
        .This<kSetGfxFile, 1>()
        .This<kSetImages, 4>()
        .This<kSetStyle, 1>()
        .This<kAddChild, 1>()
        .This<kShowChild, 2>()
        .This<kSetCancelButton, 1>()
        .This<kConfigByte189, 0>()
        .This<kConfigDword28, 0>()
        .This<kHasMissionCD, 0>()
        .This<kHasAmazons, 0>()
        .This<kGfxGroup61, 0>()
        .This<kConfigByte15A, 0>()
        .Custom(kDialogConstruct, reinterpret_cast<const void*>(&DialogStub))
        .Custom(kStaticSetText, reinterpret_cast<const void*>(&SetTextStub));
    dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kTextButton), 2u},
                            {static_cast<std::uint32_t>(kStaticTextConstruct), 2u},
                            {static_cast<std::uint32_t>(kButtonSetText), 1u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t*, int, std::uint32_t* eax) {
        switch (id) {
        case kTextAddress: *eax = (*eax % 4) == 0 ? 0 : scene::SceneAt(kOptionText); break;
        case kConfigDword28: *eax = (*eax % 3) == 0 ? *eax : 0; break;
        case kConfigByte189:
        case kHasMissionCD:
        case kHasAmazons:
        case kGfxGroup61:
        case kConfigByte15A: *eax = (*eax % 2) == 0 ? *eax & ~0xffu : *eax | 1; break;
        default: break;
        }
        return true;
    };

    const std::int32_t savedVersion = g_versionNumber;
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        Prepare(fill);
        std::memcpy(initial, scene::Current().scene, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t graphics = fill.Next32();
        menus::CDrawThread* const drawThread = reinterpret_cast<game::menus::CDrawThread*>(fill.Next32());
        const std::uint32_t most = fill.Chance(1, 4) ? 0 : 1 + fill.Below(0x300);
        const int throwAt = fill.Chance(1, 3) ? static_cast<int>(fill.Below(110)) : -1;
        const auto version = static_cast<std::int32_t>(fill.Chance(1, 4) ? fill.Next32() : 100 + fill.Below(1000));
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](MainMenuConstructFn fn) {
            g_versionNumber = version;
            return dt::RunCase(initial, options, throwAt,
                               [&] { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(fn(reinterpret_cast<s3re::game::CMainMenu*>(self), nullptr, reinterpret_cast<s3re::game::gfx::CGraphicsData*>(graphics), drawThread, most))); });
        };
        const scene::Result a = run(Original_CMainMenu_Construct);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CMainMenu", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
    g_versionNumber = savedVersion;
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
}

// Wrong: the quit button's result 2.
std::uintptr_t __fastcall WrongConstruct(CMainMenu* self, void* edx, gfx::CGraphicsData* graphicsData,
                                         menus::CDrawThread* drawThread, std::uint32_t mostDerived) {
    const std::uintptr_t result = reinterpret_cast<std::uintptr_t>(CMainMenu_Construct(self, edx, graphicsData, drawThread, mostDerived));
    self->quit_button.command_id = 2;
    return result;
}

}  // namespace

S3RE_TEST(MainMenuConstruct_MatchOriginal) {
    Compare(ctx, &CMainMenu_Construct, 600);
}

S3RE_TEST(MainMenuConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, test::AnyFunction(&WrongConstruct), 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
