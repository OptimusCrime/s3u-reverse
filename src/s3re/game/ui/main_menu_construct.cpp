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

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
void __cdecl Crt_sprintf();
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(gfx::CGraphicsData* self, void*, std::uint32_t out, std::uint32_t id);
std::uint32_t __stdcall Lobby_ScaleBy4_44c450(std::uint32_t* out, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                              std::uint32_t d);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/controls.cpp
std::uintptr_t __fastcall CTextButton_Construct(std::uintptr_t self, void*, const RECT* rect, const msvc6::String* text,
                                                std::uint32_t toggle, std::uint32_t file, std::uint32_t mostDerived);
std::uintptr_t __fastcall CTextButton_ConstructTextId(std::uintptr_t self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t toggle, std::uint32_t file,
                                                      std::uint32_t mostDerived);
// ui/screen_element.cpp
void* __fastcall CScreenElement_Construct(void* self, void*);
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CDialog_SetCancelButton(std::uintptr_t self, void*, std::uint32_t button);
std::uint32_t __fastcall CImageButton_SetGfxFile(std::uintptr_t self, void*, std::uint32_t file);
std::uint32_t __fastcall CImageButton_SetImages(std::uintptr_t self, void*, std::uint32_t file, std::uint32_t normal,
                                                std::uint32_t pressed, std::uint32_t hover);
std::uint32_t __fastcall CTextButton_SetStyle(std::uintptr_t self, void*, std::uint32_t style);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenGroup_AddChild(ui::CScreenGroup* self, void*, std::uint32_t child);
// ui/ui_group_members.cpp
std::uint32_t __fastcall CScreenGroup_ShowChild(ui::CScreenGroup* self, void*, std::uint32_t show, std::uint32_t child);
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);
void* __fastcall CStaticText_Construct(void* self, void*, const RECT* rect, const msvc6::String* text,
                                       std::uint32_t font);
// ui/ui_text_button_text.cpp
std::uint32_t __fastcall CTextButton_SetText(std::uintptr_t self, void*, const msvc6::String* text);

namespace {

using msvc6::String;
using namespace ui::dialog;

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
constexpr std::uintptr_t kSprintf = 0x0061f27e;              // the CRT's sprintf

// The handlers of the member functors.
S3RE_CODE_CONSTANT std::uint32_t kOnTutorial = S3RE_CODE(0x004753c0, MainMenu_OnTutorialButton);
S3RE_CODE_CONSTANT std::uint32_t kOnCampaign = S3RE_CODE(0x00475a20, MainMenu_OnCampaignButton);
S3RE_CODE_CONSTANT std::uint32_t kOnOption = S3RE_CODE(0x00475640, MainMenu_OnOptionButton);
S3RE_CODE_CONSTANT std::uint32_t kOnHelp = S3RE_CODE(0x004763c0, MainMenu_OnHelpButton);
S3RE_CODE_CONSTANT std::uint32_t kOnCredits = S3RE_CODE(0x00476770, MainMenu_OnCredits);
S3RE_CODE_CONSTANT std::uint32_t kOnSinglePlayer = S3RE_CODE(0x00475e40, MainMenu_OnSinglePlayerButton);
S3RE_CODE_CONSTANT std::uint32_t kOnLan = S3RE_CODE(0x00475e70, MainMenu_OnLanButton);
S3RE_CODE_CONSTANT std::uint32_t kOn4760b0 = S3RE_CODE(0x004760b0, MainMenu_OnInternetButton);
S3RE_CODE_CONSTANT std::uint32_t kNoOp = S3RE_CODE(0x00582530, NoOp_ret4);  // NoOp_ret4

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kGroupPart = 0x38;
constexpr std::size_t kGroupVbPtr = 0x3c;
constexpr std::size_t kBackground = 0xb4;
constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kGraphicsData = 0xc4;
constexpr std::size_t kDialogEnd = 0xc4;  // ~CDialog's `this`
constexpr std::size_t kTextField = 0x84c;  // CStaticText (the version)
constexpr std::size_t kElement = 0x96c;
constexpr std::int32_t kVtorDispBase = 0x968;
constexpr std::size_t kFunctorBytes = 0x18;
constexpr std::size_t kButtonFunctor = 0x38;  // a button's functor pointer (+0x38 of the button)

// The buttons (CTextButton, 0x94 bytes each).
constexpr std::size_t kTutorialButton = 0xc8;
constexpr std::size_t kButton15c = 0x15c;
constexpr std::size_t kButton1f0 = 0x1f0;
constexpr std::size_t kButton284 = 0x284;
constexpr std::size_t kOptionButton = 0x318;  // the string button (checked by byte +0x189)
constexpr std::size_t kSinglePlayerButton = 0x3ac;
constexpr std::size_t kLanButton = 0x440;
constexpr std::size_t kButton4d4 = 0x4d4;
constexpr std::size_t kHelpButton = 0x568;
constexpr std::size_t kButton5fc = 0x5fc;
constexpr std::size_t kCreditsButton = 0x690;
constexpr std::size_t kQuitButton = 0x724;
constexpr std::size_t kButton7b8 = 0x7b8;
constexpr std::size_t kButtons[] = {kTutorialButton, kButton15c,      kButton1f0, kButton284, kOptionButton,
                                    kSinglePlayerButton, kLanButton, kButton4d4, kHelpButton, kButton5fc,
                                    kCreditsButton, kQuitButton,     kButton7b8};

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

void UnwindFrame(std::uintptr_t self, Frame& frame, int state, bool builtBase) {
    String* const slots[] = {&frame.text, &frame.chars, &frame.copy, &frame.text2, &frame.argument};
    while (state >= 0) {
        const FrameUnwind& entry = kUnwindMap[state];
        if (entry.slot == kObject) {
            if (state != 0 || builtBase) {
                CallThis(entry.destroy, self + entry.offset);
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

std::uint32_t Image(std::uintptr_t self, std::uint32_t id) {
    std::uint32_t slot = 0;
    return *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(
        CallThis(S3RE_CALL(kGuiImage, CGraphicsData_GuiImagePointer), Field(self, kGraphicsData), &slot, id)));
}

// A member functor {vtable, owner, handler, 0, 0} (pointer to member with
// its adjustments).
void PutFunctor(std::uintptr_t self, std::size_t offset, std::uint32_t handler) {
    Field(self, offset) = vtables::kCMainMenuFunctor;
    Field(self, offset + 4) = static_cast<std::uint32_t>(self);
    Field(self, offset + 8) = handler;
    Field(self, offset + 12) = 0;
    Field(self, offset + 16) = 0;
}

// The option button's text (0x474818..0x474a27 and 0x474a2c..0x474c47):
// TextAddress's text into a local string, SetText, the string destroyed.
void SetOptionText(std::uintptr_t self, Frame& frame, volatile int& state, bool on) {
    const auto* const chars = reinterpret_cast<const char*>(static_cast<std::uintptr_t>(
        CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), Field(self, kGraphicsData),
                 on ? kOptionTextOn : kOptionTextOff, kAnyVariant)));
    MakeEmpty(&frame.text);
    const int base = on ? 28 : 33;
    state = base;
    if (chars != nullptr) {
        AssignThroughTemporaries(frame, &frame.text, chars, state, base, base + 1, base + 2);
    }
    state = base + 3;
    CallThis(S3RE_CALL(kButtonSetText, CTextButton_SetText), self + kOptionButton, &frame.text);
    state = base + 4;
    DestroyInline(&frame.text, state, 26);
}

}  // namespace

std::uintptr_t __fastcall CMainMenu_Construct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                              std::uint32_t drawThread, std::uint32_t mostDerived);
using MainMenuConstructFn = decltype(&CMainMenu_Construct);

S3RE_HOOK(0x00474010, CMainMenu_Construct, MainMenuConstructFn, Original_CMainMenu_Construct, CMainMenu_Construct);

// Purpose: Builds the game's main menu: the column of menu buttons
// (tutorial, campaigns, single player, LAN, options, help, credits, quit and
// others; the Amazon add-on or another graphics set re-skins them), the
// handlers behind them and the version text.
std::uintptr_t __fastcall CMainMenu_Construct(std::uintptr_t self, void*, std::uint32_t graphicsData,
                                              std::uint32_t drawThread, std::uint32_t mostDerived) {
    Frame frame;
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            Field(self, kElementVbPtr) = vbtables::kCMainMenu;
            Field(self, kGroupVbPtr) = vbtables::kCMainMenu_group;
            CallThis(S3RE_CALL(kElementConstruct, CScreenElement_Construct), self + kElement);
            builtBase = true;
            state = 0;
        }
        std::uint32_t backgroundSlot = 0;
        const std::uint32_t background = *reinterpret_cast<const std::uint32_t*>(CallThis(
            S3RE_CALL(kGuiImage, CGraphicsData_GuiImagePointer), graphicsData, &backgroundSlot, kBackgroundImage));
        const RECT screen{0, 0, kScreenWidth, kScreenHeight};
        S3RE_CALL(kDialogConstruct, CDialog_Construct)(self, nullptr, screen, background, 0);
        Field(self, kGraphicsData) = graphicsData;
        state = 1;
        Field(self, kDrawThread) = drawThread;

        RECT rect{};
        const auto scale = [&](std::int32_t x, std::int32_t y, std::int32_t right, std::int32_t bottom) {
            return CallThis(S3RE_CALL(kScaleBy4, Lobby_ScaleBy4_44c450), self, &rect, x, y, right, bottom);
        };
        // A menu button with a text id: 20..63 wide, 8 high from `top`.
        const auto button = [&](std::size_t offset, std::int32_t top, std::uint32_t textId, int builtState) {
            CallThis(S3RE_CALL(kTextIdButton, CTextButton_ConstructTextId), self + offset, scale(20, top, 63, top + 8),
                     textId, 0, kButtonGfx, 1);
            state = builtState;
        };
        button(kTutorialButton, 5, 0x900e9, 2);
        button(kButton15c, 15, 0x9002c, 3);
        button(kButton1f0, 25, 0x90122, 4);
        button(kButton284, 35, 0x90166, 5);

        // 0x4741a8: the option button with the string "Blah" (its text is
        // set below).
        MakeEmpty(&frame.text);
        AssignThroughTemporaries(frame, &frame.text, texts::kBlah.c_str(), state, 6, 7, 8);
        state = 9;
        CallThis(S3RE_CALL(kTextButton, CTextButton_Construct), self + kOptionButton, scale(20, 45, 63, 53),
                 &frame.text, 1, kButtonGfx, 1);
        state = 12;
        DestroyInline(&frame.text, state, 11);

        button(kSinglePlayerButton, 55, 0x90000, 13);
        button(kLanButton, 65, 0x90001, 14);
        button(kButton4d4, 75, 0x90002, 15);
        button(kHelpButton, 100, 0x900d3, 16);
        button(kButton5fc, 110, 0x90123, 17);
        button(kCreditsButton, 120, 0x900d4, 18);
        button(kQuitButton, 135, 0x90003, 19);
        button(kButton7b8, 85, 0x900d5, 20);

        // 0x4744f8: the version text field with an empty string.
        MakeEmpty(&frame.text2);
        AssignThroughTemporaries(frame, &frame.text2, texts::kEmpty.c_str(), state, 21, 22, 23);
        state = 24;
        CallThis(S3RE_CALL(kStaticTextConstruct, CStaticText_Construct), self + kTextField, scale(8, 143, 195, 149),
                 &frame.text2, kStaticTextFlags);
        state = 27;
        DestroyInline(&frame.text2, state, 26);

        PutFunctor(self, 0x890, kOnTutorial);
        PutFunctor(self, 0x8a8, kOnCampaign);
        PutFunctor(self, 0x8c0, kOnOption);
        PutFunctor(self, 0x8d8, kOnHelp);
        PutFunctor(self, 0x8f0, kOnCredits);
        PutFunctor(self, 0x908, kOnSinglePlayer);
        PutFunctor(self, 0x920, kOnLan);
        PutFunctor(self, 0x938, kOn4760b0);
        PutFunctor(self, 0x950, kNoOp);
        StoreDialogVtables(self, vtables::kCMainMenu, vtables::kCMainMenu_group, vtables::kCMainMenu_element,
                           kVtorDispBase);

        CallThis(kSetChecked, self + kOptionButton, Config(kConfigByte189));  // the whole EAX, as the original
        SetOptionText(self, frame, state, ConfigFlag(kConfigByte189));

        // 0x474c4a: the background and the button graphics.
        if (Config(kConfigDword28) == 0) {
            Field(self, kBackground) = Image(self, kPlainBackground);
        }
        if (ConfigFlag(kHasAmazons)) {
            Field(self, kBackground) =
                Image(self, Config(kConfigDword28) == 0 ? kAmazonBackground : kAmazonBackground2);
            for (const std::size_t b : kButtons) {
                CallThis(S3RE_CALL(kSetGfxFile, CImageButton_SetGfxFile), self + b, kAmazonGfx);
            }
        }
        if (ConfigFlag(kGfxGroup61)) {
            Field(self, kBackground) =
                Image(self, Config(kConfigDword28) == 0 ? kGroup61Background : kGroup61Background2);
            for (const std::size_t b : kButtons) {
                CallThis(S3RE_CALL(kSetGfxFile, CImageButton_SetGfxFile), self + b, kGroup61Gfx);
            }
        }
        for (const std::size_t b : kButtons) {
            CallThis(S3RE_CALL(kSetStyle, CTextButton_SetStyle), self + b, kButtonStyle);
        }

        // 0x474f7a: the buttons' functors and results.
        const auto functor = [&](std::size_t button, std::size_t at) {
            Field(self, button + kButtonFunctor) = static_cast<std::uint32_t>(self + at);
        };
        functor(kTutorialButton, 0x890);
        functor(kCreditsButton, 0x8f0);
        functor(kOptionButton, 0x8c0);
        functor(kSinglePlayerButton, 0x908);
        functor(kLanButton, 0x920);
        functor(kButton4d4, 0x938);
        functor(kHelpButton, 0x8d8);
        functor(kButton5fc, 0x8d8);
        functor(kButton15c, 0x8a8);  // the three campaign buttons share OnCampaignButton
        functor(kButton1f0, 0x8a8);
        functor(kButton284, 0x8a8);
        Field(self, kButton7b8 + 0x44) = 22;  // the button's result
        functor(kQuitButton, 0x950);
        Field(self, kQuitButton + 0x44) = 1;  // the quit button's result

        if (ConfigFlag(kHasAmazons) && !ConfigFlag(kHasMissionCD)) {
            CallThis(S3RE_CALL(kSetImages, CImageButton_SetImages), self + kButton1f0, kAmazonGfx, 1, 1, kAnyVariant);
        }

        // 0x475034: the children.
        const std::uintptr_t group = self + kGroupPart;
        CallThis(S3RE_CALL(kAddChild, CScreenGroup_AddChild), group, ElementOf(self, kTutorialButton));
        CallThis(S3RE_CALL(kAddChild, CScreenGroup_AddChild), group, ElementOf(self, kButton15c));
        const std::uintptr_t element1f0 = ElementOf(self, kButton1f0);
        const bool show1f0 = ConfigFlag(kHasMissionCD) || ConfigFlag(kHasAmazons);
        CallThis(S3RE_CALL(kShowChild, CScreenGroup_ShowChild), group, show1f0 ? 1u : 0u, element1f0);
        if (ConfigFlag(kHasAmazons)) {
            CallThis(S3RE_CALL(kAddChild, CScreenGroup_AddChild), group, ElementOf(self, kButton284));
        }
        if (ConfigFlag(kConfigByte15A)) {
            CallThis(S3RE_CALL(kAddChild, CScreenGroup_AddChild), group, ElementOf(self, kButton5fc));
        }
        for (const std::size_t b : {kSinglePlayerButton, kLanButton, kButton4d4, kButton7b8, kHelpButton,
                                    kCreditsButton, kQuitButton, kOptionButton}) {
            CallThis(S3RE_CALL(kAddChild, CScreenGroup_AddChild), group, ElementOf(self, b));
        }
        CallThis(S3RE_CALL(kAddChild, CScreenGroup_AddChild), group, self + kTextField);
        CallThis(S3RE_CALL(kSetCancelButton, CDialog_SetCancelButton), self, self + kQuitButton);

        // 0x47524b: the version text, "Version %i.%2i" (C division).
        char version[1024];
        const std::int32_t number = g_versionNumber;
        CallCdecl(S3RE_CALL(kSprintf, msvc6::Crt_sprintf), version, texts::kVersionFormat.c_str(),
                  number / kVersionDivisor, number % kVersionDivisor);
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
        S3RE_CALL(kStaticSetText, CStaticText_SetText)(reinterpret_cast<ui::CStaticText*>(self + kTextField), nullptr,
                                                       frame.argument);  // takes it over
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(self, frame, state, builtBase);
        }
    }
    return self;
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
    for (const std::size_t b : kButtons) {
        dt::SceneVbPtr(kThis + b + 4, table, 0x40 + static_cast<std::int32_t>(table & 0x30));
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
        const std::uint32_t drawThread = fill.Next32();
        const std::uint32_t most = fill.Chance(1, 4) ? 0 : 1 + fill.Below(0x300);
        const int throwAt = fill.Chance(1, 3) ? static_cast<int>(fill.Below(110)) : -1;
        const auto version = static_cast<std::int32_t>(fill.Chance(1, 4) ? fill.Next32() : 100 + fill.Below(1000));
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](MainMenuConstructFn fn) {
            g_versionNumber = version;
            return dt::RunCase(initial, options, throwAt,
                               [&] { return static_cast<std::uint32_t>(fn(self, nullptr, graphics, drawThread, most)); });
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
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                         std::uint32_t drawThread, std::uint32_t mostDerived) {
    const std::uintptr_t result = CMainMenu_Construct(self, edx, graphicsData, drawThread, mostDerived);
    Field(self, kQuitButton + 0x44) = 2;
    return result;
}

}  // namespace

S3RE_TEST(MainMenuConstruct_MatchOriginal) {
    Compare(ctx, &CMainMenu_Construct, 600);
}

S3RE_TEST(MainMenuConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
