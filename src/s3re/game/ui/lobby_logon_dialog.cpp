// Menus::priv::CLogonDialog::CLogonDialog (0x00438d70; Dirk\LobbyDialogs.cpp,
// r20-part1). thiscall (graphics, drawThread, sharedData, bool unkCC,
// bool prefill, const string* name, const string* password, bool remember,
// mostDerived) ret 0x24. EAX = this. Callers: CDrawThread::OnMainMenuResult
// 0x494990 and OnGameEnded 0x496190 (operator new 0x5b4). The internet
// lobby's log-on dialog: name and password lines with captions, a
// "remember" check box and three buttons (log on, 0x900a1 and 0x900a2).
//
//   most derived: vbptrs +4 = 0x656c58, +0x3c = 0x656c50, the virtual base
//     CScreenElement() 0x415610 at +0x594;
//   CDialog((0, 0, 800, 600), background, not most derived) 0x427850, the
//     background GuiImagePointer(0x20013) 0x5fac70 of `graphics` (its
//     result written into the mostDerived argument's slot);
//   +0xc4 graphics, +0xc0 sharedData, +0xcd prefill, +0xc8 drawThread,
//     +0xcc unkCC (bytes);
//   +0xd0, +0xe0: two empty strings (allocator byte: prefill's;
//     _Tidy(false) 0x402170);
//   CStaticTexts 0x41c680 (&rect, id, 0x24): +0xf0 (220, 150, 580, 200)
//     0x900a5, +0x134 (220, 200, 340, 224) 0x900a3, +0x178 (220, 234, 340,
//     258) 0x900a4;
//   CEditControls 0x418820 (rect, string by value, most derived 1): +0x1bc
//     (348, 200, 472, 224) with a copy of the config's login name
//     (GameConfig::String14 0x412120; string(x, 0, npos) 0x408cc0), +0x24c
//     (348, 234, 580, 258) with "" (string(const char*, -1) 0x401a10);
//   CTextButtons 0x41b640 (&rect, id, a, 0x20001, 1): +0x2dc (220, 270,
//     320, 294) 0x900a0, +0x370 (480, 270, 580, 294) 0x900a1, +0x404 (372,
//     270, 472, 294) 0x900a2 (a = 0), the check box +0x498 (480, 200, 580,
//     224) 0x9013c (a = 1);
//   member functors (vtable 0x656c4c): +0x530 LogOn 0x43a130, +0x548
//     0x439f30, +0x560 Lobby_ShowMessage90159 0x439f40; +0x578 (vtable
//     0x656c44) 0x439c20; the vtables (+0 0x656c3c, +0x38 0x656c30, the
//     element 0x656bac), the vtordisp (displacement - 0x590);
//   the edits: +0x201 = 1, SetMaxLength(32) 0x418e50, element slot 6 (1);
//     +0x291 = 1, SetMaxLength(32), +0x293 = 1, element slot 6 (1);
//   the check box: SetTooltipTextId(0x9013d) 0x418330, SetChecked(the
//     config's Byte24 0x412270) 0x41aa20;
//   prefill: the edits' SetText(name), SetText(password) 0x418b40, the check
//     box SetChecked(remember);
//   +0xf0 SetFormat(0x25) 0x41ca50, SetFontType(7) 0x41ca60;
//   the actions: +0x314 and +0x3a8 = &functor 0x530 (the first two
//     buttons), +0x378 = &functor 0x578, +0x43c = &functor 0x548 (the third
//     button), +0x1f8 and +0x288 = &functor 0x560 (the edits);
//   AddChild 0x416f10 to the group part +0x38: +0xf0, +0x134, the first
//     edit's element, +0x178, the second edit's element, the buttons
//     +0x370, +0x2dc, +0x404 and the check box (elements);
//   the first edit's element slot 3 (0) (probably the focus);
//   SetDefaultButton(+0x370) 0x427920, SetCancelButton(+0x404) 0x427930;
//   a serial = Lobby_AskSerial 0x439540 (by value) destroyed at once (the
//     destructor inlined: _Split, erase, _Tidy(true));
//   Lobby_ForgetLogin(0) 0x4399d0.
//
// Differences from the original (docs/todo/known-differences.md): the EH
// unwinding (funcinfo 0x633fed, states 0..0xd) of a throwing callee is not
// mirrored (the members built so far stay undestroyed; the callees throw
// only on fatal errors).

#include "game/graphics/gfx_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/dialog_scene_stubs.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
// ui/ui_text_control_constructors.cpp
std::uintptr_t __fastcall CEditControl_Construct(std::uintptr_t self, void*, RECT rect, msvc6::String text,
                                                 std::uint32_t mostDerived);
}  // namespace s3re::game

namespace s3re::game::ui {

namespace {

using msvc6::String;

namespace lgd {
S3RE_CODE_CONSTANT std::uint32_t kElementConstruct = S3RE_CODE(0x00415610, CScreenElement_Construct);  // CScreenElement::CScreenElement()
S3RE_CODE_CONSTANT std::uint32_t kGuiImage = S3RE_CODE(0x005fac70, CGraphicsData_GuiImagePointer);          // CGraphicsData::GuiImagePointer(out, id)
constexpr std::uint32_t kDialogConstruct = 0x00427850;   // CDialog::CDialog(rect, background, mostDerived)
S3RE_CODE_CONSTANT std::uint32_t kTidy = S3RE_CODE(0x00402170, String_Tidy);              // std::string::_Tidy(built)
S3RE_CODE_CONSTANT std::uint32_t kTextConstruct = S3RE_CODE(0x0041c680, CStaticText_ConstructTextId);     // CStaticText::CStaticText_textId(&rect, id, flags)
S3RE_CODE_CONSTANT std::uint32_t kConfigLoginName = S3RE_CODE(0x00412120, GameConfig_String14);   // GameConfig::String14 (the lobby login name)
S3RE_CODE_CONSTANT std::uint32_t kStringFromSubstr = S3RE_CODE(0x00408cc0, String_FromSubstrDefault);  // std::string(x, pos, n)
S3RE_CODE_CONSTANT std::uint32_t kStringFromCString = S3RE_CODE(0x00401a10, String_FromChars);  // std::string(const char*, n)
constexpr std::uint32_t kEditConstruct = 0x00418820;     // CEditControl::CEditControl(rect, string, mostDerived)
S3RE_CODE_CONSTANT std::uint32_t kButtonConstruct = S3RE_CODE(0x0041b640, CTextButton_ConstructTextId);   // CTextButton::CTextButton_textId(&rect, id, a, b, c)
S3RE_CODE_CONSTANT std::uint32_t kSetMaxLength = S3RE_CODE(0x00418e50, CEditControl_SetMaxLength);      // CEditControl::SetMaxLength
S3RE_CODE_CONSTANT std::uint32_t kSetTooltip = S3RE_CODE(0x00418330, CControl_SetTooltipTextId);        // CControl::SetTooltipTextId
S3RE_CODE_CONSTANT std::uint32_t kConfigRemember = S3RE_CODE(0x00412270, GameConfig_Byte24);    // GameConfig::Byte24 (remember the login)
S3RE_CODE_CONSTANT std::uint32_t kSetChecked = S3RE_CODE(0x0041aa20, CButton_SetChecked);        // CButton::SetChecked
S3RE_CODE_CONSTANT std::uint32_t kEditSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);       // CEditControl::SetText(const string*)
S3RE_CODE_CONSTANT std::uint32_t kSetFormat = S3RE_CODE(0x0041ca50, CStaticText_SetFormat);         // CStaticText::SetFormat
S3RE_CODE_CONSTANT std::uint32_t kSetFontType = S3RE_CODE(0x0041ca60, CStaticText_SetFontType);       // CStaticText::SetFontType
S3RE_CODE_CONSTANT std::uint32_t kAddChild = S3RE_CODE(0x00416f10, CScreenGroup_AddChild);          // CScreenGroup::AddChild
S3RE_CODE_CONSTANT std::uint32_t kSetDefaultButton = S3RE_CODE(0x00427920, CDialog_SetDefaultButton);  // CDialog::SetDefaultButton
S3RE_CODE_CONSTANT std::uint32_t kSetCancelButton = S3RE_CODE(0x00427930, CDialog_SetCancelButton);   // CDialog::SetCancelButton
S3RE_CODE_CONSTANT std::uint32_t kAskSerial = S3RE_CODE(0x00439540, Lobby_AskSerial);         // Lobby_AskSerial (string by value)
S3RE_CODE_CONSTANT std::uint32_t kForgetLogin = S3RE_CODE(0x004399d0, Lobby_ForgetLogin);       // Lobby_ForgetLogin
S3RE_CODE_CONSTANT std::uint32_t kLogOn = S3RE_CODE(0x0043a130, CLogonDialog_LogOn);             // CLogonDialog::LogOn (functor member)
S3RE_CODE_CONSTANT std::uint32_t kMember439f30 = S3RE_CODE(0x00439f30, CLogonDialog_OnCancel);      // functor member (+0x548)
S3RE_CODE_CONSTANT std::uint32_t kShowMessage90159 = S3RE_CODE(0x00439f40, Lobby_ShowMessage90159);  // Lobby_ShowMessage90159 (functor member, +0x560)
S3RE_CODE_CONSTANT std::uint32_t kMember439c20 = S3RE_CODE(0x00439c20, CLogonDialog_OnPoll);      // functor member (+0x578)

constexpr std::int32_t kElementVbPtr = 0x4;
constexpr std::int32_t kGroupPart = 0x38;
constexpr std::int32_t kGroupVbPtr = 0x3c;
constexpr std::int32_t kSharedData = 0xc0;
constexpr std::int32_t kGraphics = 0xc4;
constexpr std::int32_t kDrawThread = 0xc8;
constexpr std::int32_t kUnkCC = 0xcc;
constexpr std::int32_t kPrefill = 0xcd;
constexpr std::int32_t kNameString = 0xd0;
constexpr std::int32_t kPasswordString = 0xe0;
constexpr std::int32_t kTitle = 0xf0;
constexpr std::int32_t kNameCaption = 0x134;
constexpr std::int32_t kPasswordCaption = 0x178;
constexpr std::int32_t kNameEdit = 0x1bc;
constexpr std::int32_t kPasswordEdit = 0x24c;
constexpr std::int32_t kLogOnButton = 0x2dc;
constexpr std::int32_t kButton370 = 0x370;
constexpr std::int32_t kButton404 = 0x404;
constexpr std::int32_t kRememberBox = 0x498;
constexpr std::int32_t kLogOnFunctor = 0x530;
constexpr std::int32_t kFunctor548 = 0x548;
constexpr std::int32_t kEditFunctor = 0x560;
constexpr std::int32_t kFunctor578 = 0x578;
constexpr std::int32_t kElement = 0x594;  // the virtual base
constexpr std::int32_t kVtorDispBase = 0x590;
constexpr std::int32_t kVbPtr = 4;        // the controls' vbptr
constexpr std::int32_t kAction = 0x38;    // a button's / an edit's action (functor pointer)
constexpr std::int32_t kAction8 = 0x8;    // a second functor pointer of the button +0x370
constexpr std::int32_t kEditFlagA = 0x45;  // edit +0x45 / +0x47 (bytes)
constexpr std::int32_t kEditFlagB = 0x47;
constexpr std::int32_t kSlotEnable = 6;   // element slot 6 (1): probably enable/show
constexpr std::int32_t kSlotFocus = 3;    // element slot 3 (0): probably the focus

constexpr std::uint32_t kBackground = 0x20013;
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kMaxLength = 32;
constexpr std::uint32_t kTooltipId = 0x9013d;  // raw-ok: text id
constexpr std::uint32_t kTitleFormat = 0x25;
constexpr std::uint32_t kTitleFont = 7;
constexpr std::uint32_t kAllChars = 0xffffffffu;
}  // namespace lgd

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: dialog fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

struct Rect {
    std::uint32_t left, top, right, bottom;
};

using DialogFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void*, Rect rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
using EditFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void*, Rect rect, String text,
                                          std::uint32_t mostDerived);

// The element (virtual base through the vbptr at +4) of the control at `offset`.
std::uintptr_t Element(std::uintptr_t self, std::int32_t offset) {
    const std::uintptr_t vbptr = self + offset + lgd::kVbPtr;
    return vbptr + Field<std::int32_t>(Field<std::uintptr_t>(vbptr, 0), 4);
}

void CallElementSlot(std::uintptr_t element, int slot, std::uint32_t value) {
    const auto* vtable = reinterpret_cast<const std::uint32_t*>(Field<std::uintptr_t>(element, 0));
    reinterpret_cast<std::uint32_t(__fastcall*)(std::uintptr_t, void*, std::uint32_t)>(vtable[slot])(element, nullptr,
                                                                                                    value);
}

void SetFunctor(std::uintptr_t functor, std::uint32_t vtable, std::uintptr_t self, std::uint32_t member) {
    Field<std::uint32_t>(functor, 4) = static_cast<std::uint32_t>(self);
    Field<std::uint32_t>(functor, 0) = vtable;
    Field<std::uint32_t>(functor, 8) = member;
    Field<std::uint32_t>(functor, 12) = 0;
    Field<std::uint32_t>(functor, 16) = 0;
}

// 0x438f1f..0x438fb5: the two edit lines, the first with the config's
// login name, the second empty.
void ConstructEdits(std::uintptr_t self) {
    String text;
    const std::uint32_t loginName = g_config.get().String14();
    CallThis(lgd::kStringFromSubstr, Address(&text), loginName, 0u, lgd::kAllChars);
    S3RE_CALL_AS(lgd::kEditConstruct, CEditControl_Construct, EditFn)(self + lgd::kNameEdit, nullptr,
                                                                      Rect{348, 200, 472, 224}, text, 1);
    CallThis(lgd::kStringFromCString, Address(&text), static_cast<std::uint32_t>(texts::kEmpty.address()),
             lgd::kAllChars);
    S3RE_CALL_AS(lgd::kEditConstruct, CEditControl_Construct, EditFn)(self + lgd::kPasswordEdit, nullptr,
                                                                      Rect{348, 234, 580, 258}, text, 1);
}

// 0x4393b8..0x4394f4: a serial asked for and destroyed at once (the
// destructor inlined: _Split, erase(0, npos), _Tidy(true): the steps of
// ~string 0x401b60).
void AskSerialAndDrop(std::uintptr_t self) {
    String serial;
    CallThis(lgd::kAskSerial, self, Address(&serial));
    msvc6::String_Destroy(&serial, nullptr);
}

}  // namespace

// Purpose: Builds the internet lobby's log-on dialog (name, password,
// "remember me", log-on and two other buttons), filled in from the
// configuration or, when asked to, from the caller's name and password.
std::uintptr_t __fastcall CLogonDialog_Construct(std::uintptr_t self, void*, std::uintptr_t graphics,
                                                 std::uint32_t drawThread, std::uint32_t sharedData,
                                                 std::uint32_t unkCC, std::uint32_t prefill, const String* name,
                                                 const String* password, std::uint32_t remember,
                                                 std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        Field<std::uint32_t>(self, lgd::kElementVbPtr) = vbtables::kCLogonDialog;
        Field<std::uint32_t>(self, lgd::kGroupVbPtr) = vbtables::kCLogonDialog_group;
        reinterpret_cast<ui::CScreenElement*>(self + lgd::kElement)->Construct();
    }
    // 0x438dc5..0x438dfa: the dialog base, full screen, with its background.
    std::uint32_t background = 0;  // the original's: the mostDerived argument's slot
    const std::uint32_t image =
        reinterpret_cast<gfx::CGraphicsData*>(graphics)->GuiImagePointer(Address(&background), lgd::kBackground);
    S3RE_CALL_AS(lgd::kDialogConstruct, CDialog_Construct, DialogFn)(self, nullptr, Rect{0, 0, 800, 600},
                                                                     *reinterpret_cast<const std::uint32_t*>(image), 0);
    const auto prefillByte = static_cast<std::uint8_t>(prefill);
    Field<std::uint32_t>(self, lgd::kGraphics) = static_cast<std::uint32_t>(graphics);
    Field<std::uint32_t>(self, lgd::kSharedData) = sharedData;
    Field<std::uint8_t>(self, lgd::kPrefill) = prefillByte;
    Field<std::uint32_t>(self, lgd::kDrawThread) = drawThread;
    Field<std::uint8_t>(self, lgd::kUnkCC) = static_cast<std::uint8_t>(unkCC);
    // 0x438e2b..0x438e5d: two empty strings (allocator: prefill's low byte,
    // as the original reads it).
    Field<String>(self, lgd::kNameString).allocator = prefillByte;
    reinterpret_cast<msvc6::String*>(self + lgd::kNameString)->Tidy(0u);
    Field<String>(self, lgd::kPasswordString).allocator = prefillByte;
    reinterpret_cast<msvc6::String*>(self + lgd::kPasswordString)->Tidy(0u);

    // 0x438e62..0x438f1a: the title and the two captions.
    Rect rect{220, 150, 580, 200};
    CallThis(lgd::kTextConstruct, self + lgd::kTitle, Address(&rect), 0x900a5u, lgd::kTextFlags);
    rect = Rect{220, 200, 340, 224};
    CallThis(lgd::kTextConstruct, self + lgd::kNameCaption, Address(&rect), 0x900a3u, lgd::kTextFlags);
    rect = Rect{220, 234, 340, 258};
    CallThis(lgd::kTextConstruct, self + lgd::kPasswordCaption, Address(&rect), 0x900a4u, lgd::kTextFlags);
    ConstructEdits(self);
    // 0x438fba..0x4390c1: the buttons and the check box.
    rect = Rect{220, 270, 320, 294};
    CallThis(lgd::kButtonConstruct, self + lgd::kLogOnButton, Address(&rect), 0x900a0u, 0u, lgd::kButtonStyle, 1u);
    rect = Rect{480, 270, 580, 294};
    CallThis(lgd::kButtonConstruct, self + lgd::kButton370, Address(&rect), 0x900a1u, 0u, lgd::kButtonStyle, 1u);
    rect = Rect{372, 270, 472, 294};
    CallThis(lgd::kButtonConstruct, self + lgd::kButton404, Address(&rect), 0x900a2u, 0u, lgd::kButtonStyle, 1u);
    rect = Rect{480, 200, 580, 224};
    CallThis(lgd::kButtonConstruct, self + lgd::kRememberBox, Address(&rect), 0x9013cu, 1u, lgd::kButtonStyle, 1u);

    // 0x4390c6..0x439181: the functors and the vtables.
    SetFunctor(self + lgd::kLogOnFunctor, vtables::kCLogonDialog_functor, self, lgd::kLogOn);
    SetFunctor(self + lgd::kFunctor548, vtables::kCLogonDialog_functor, self, lgd::kMember439f30);
    SetFunctor(self + lgd::kEditFunctor, vtables::kCLogonDialog_functor, self, lgd::kShowMessage90159);
    SetFunctor(self + lgd::kFunctor578, vtables::kCLogonDialog_functor578, self, lgd::kMember439c20);
    Field<std::uint32_t>(self, 0) = vtables::kCLogonDialog;
    Field<std::uint32_t>(self, lgd::kGroupPart) = vtables::kCLogonDialog_group;
    const std::int32_t displacement = Field<std::int32_t>(Field<std::uintptr_t>(self, lgd::kElementVbPtr), 4);
    Field<std::uint32_t>(self, lgd::kElementVbPtr + displacement) = vtables::kCLogonDialog_element;
    const std::int32_t displacement2 = Field<std::int32_t>(Field<std::uintptr_t>(self, lgd::kElementVbPtr), 4);
    Field<std::int32_t>(self, displacement2) = displacement2 - lgd::kVtorDispBase;

    // 0x439184..0x4391e6: the edits' flags and lengths.
    const std::uintptr_t nameEdit = self + lgd::kNameEdit;
    Field<std::uint8_t>(nameEdit, lgd::kEditFlagA) = 1;
    reinterpret_cast<ui::CEditControl*>(nameEdit)->SetMaxLength(lgd::kMaxLength);
    CallElementSlot(Element(self, lgd::kNameEdit), lgd::kSlotEnable, 1);
    const std::uintptr_t passwordEdit = self + lgd::kPasswordEdit;
    Field<std::uint8_t>(passwordEdit, lgd::kEditFlagA) = 1;
    reinterpret_cast<ui::CEditControl*>(passwordEdit)->SetMaxLength(lgd::kMaxLength);
    Field<std::uint8_t>(passwordEdit, lgd::kEditFlagB) = 1;
    CallElementSlot(Element(self, lgd::kPasswordEdit), lgd::kSlotEnable, 1);

    // 0x4391e9..0x439242: the check box; the caller's texts.
    const std::uintptr_t box = self + lgd::kRememberBox;
    reinterpret_cast<ui::CControl*>(box)->SetTooltipTextId(lgd::kTooltipId);
    reinterpret_cast<CButton*>(box)->SetChecked(g_config.get().Byte24());
    if (prefillByte != 0) {
        reinterpret_cast<ui::CEditControl*>(nameEdit)->SetText(Address(name));
        reinterpret_cast<ui::CEditControl*>(passwordEdit)->SetText(Address(password));
        reinterpret_cast<CButton*>(box)->SetChecked(remember);
    }
    reinterpret_cast<ui::CStaticText*>(self + lgd::kTitle)->SetFormat(lgd::kTitleFormat);
    reinterpret_cast<ui::CStaticText*>(self + lgd::kTitle)->SetFontType(lgd::kTitleFont);

    // 0x439261..0x439291: the actions.
    const std::uint32_t logOn = static_cast<std::uint32_t>(self + lgd::kLogOnFunctor);
    Field<std::uint32_t>(self, lgd::kLogOnButton + lgd::kAction) = logOn;
    Field<std::uint32_t>(self, lgd::kButton370 + lgd::kAction) = logOn;
    Field<std::uint32_t>(self, lgd::kButton370 + lgd::kAction8) = static_cast<std::uint32_t>(self + lgd::kFunctor578);
    Field<std::uint32_t>(self, lgd::kButton404 + lgd::kAction) = static_cast<std::uint32_t>(self + lgd::kFunctor548);
    const std::uint32_t editAction = static_cast<std::uint32_t>(self + lgd::kEditFunctor);
    Field<std::uint32_t>(self, lgd::kNameEdit + lgd::kVbPtr + lgd::kAction) = editAction;
    Field<std::uint32_t>(self, lgd::kPasswordEdit + lgd::kVbPtr + lgd::kAction) = editAction;

    // 0x43927f..0x439387: the children.
    auto* group = reinterpret_cast<ui::CScreenGroup*>(self + lgd::kGroupPart);
    group->AddChild(reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(self + lgd::kTitle)));
    group->AddChild(reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(self + lgd::kNameCaption)));
    group->AddChild(reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(Element(self, lgd::kNameEdit))));
    group->AddChild(reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(self + lgd::kPasswordCaption)));
    group->AddChild(
        reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(Element(self, lgd::kPasswordEdit))));
    group->AddChild(reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(Element(self, lgd::kButton370))));
    group->AddChild(
        reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(Element(self, lgd::kLogOnButton))));
    group->AddChild(reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(Element(self, lgd::kButton404))));
    group->AddChild(
        reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(Element(self, lgd::kRememberBox))));

    // 0x43938c..0x4394fb: the focus, the default and cancel buttons, the
    // serial, the stored login.
    CallElementSlot(Element(self, lgd::kNameEdit), lgd::kSlotFocus, 0);
    reinterpret_cast<ui::CDialog*>(self)->SetDefaultButton(self + lgd::kButton370);
    reinterpret_cast<ui::CDialog*>(self)->SetCancelButton(self + lgd::kButton404);
    AskSerialAndDrop(self);
    CallThis(lgd::kForgetLogin, self, 0u);
    return self;
}

using LogonConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t graphics,
                                                     std::uint32_t drawThread, std::uint32_t sharedData,
                                                     std::uint32_t unkCC, std::uint32_t prefill, const String* name,
                                                     const String* password, std::uint32_t remember,
                                                     std::uint32_t mostDerived);

S3RE_HOOK(0x00438d70, CLogonDialog_Construct, LogonConstructFn, Original_CLogonDialog_Construct,
          CLogonDialog_Construct);

#if S3RE_WITH_TESTS
// ---- tests: the scene kit (test/scene.h) with the dialog stubs
// (dialog_scene_stubs.h); the string members are ours, on the scene heap.

namespace {

namespace scene = test::scene;
namespace ds = dialog_stubs;

constexpr std::size_t kThis = 0x400;  // the dialog (0x5b4 bytes)
constexpr std::size_t kVbTable = 0x100;
constexpr std::size_t kControlVbTables = 0x110;  // 8 bytes each
constexpr std::size_t kGraphicsAt = 0x200;
constexpr std::size_t kLoginNameAt = 0xa00;
constexpr std::size_t kNameAt = 0xa20;
constexpr std::size_t kPasswordAt = 0xa40;

enum StubId : std::uint32_t { kIdLoginName = 0x60, kIdRemember, kIdAskSerial, kIdForget };

std::uint32_t __fastcall LoginNameStub(void* self, void*) {
    scene::Log({kIdLoginName, self == &g_config.get() ? 1u : 0u});
    return scene::SceneAt(kLoginNameAt);
}
std::uint32_t __fastcall RememberStub(void* self, void*) {
    scene::Log({kIdRemember, self == &g_config.get() ? 1u : 0u});
    return scene::Current().rng.Next32();
}
String* __fastcall AskSerialStub(void* self, void*, String* out) {
    scene::Log({kIdAskSerial, ds::NormP(self), ds::NormP(out)});
    test::Rng& rng = scene::Current().rng;
    out->allocator = 0;
    msvc6::String_Tidy(out, nullptr, 0);
    char text[12];
    const std::uint32_t n = rng.Chance(1, 4) ? 0 : 1 + rng.Below(10);
    for (std::uint32_t i = 0; i < n; ++i) {
        text[i] = static_cast<char>('0' + rng.Below(10));
    }
    msvc6::String_AssignChars(out, nullptr, text, n);
    if (out->ptr != nullptr && rng.Chance(1, 3)) {
        // A shared buffer: the destructor's _Split copies it first.
        out->ptr[-1] = static_cast<char>(1 + rng.Below(2));
    }
    return out;
}
std::uint32_t __fastcall ForgetStub(void* self, void*, std::uint32_t value) {
    scene::Log({kIdForget, ds::NormP(self), value});
    return 0;
}

void ConstructCompare(test::Context& ctx, LogonConstructFn ours, int cases) {
    test::ScopedJump j1(ds::kElementConstruct, reinterpret_cast<const void*>(&ds::ElementStub));
    test::ScopedJump j2(ds::kGuiImage, reinterpret_cast<const void*>(&ds::ImageStub));
    test::ScopedJump j3(ds::kDialogConstruct, reinterpret_cast<const void*>(&ds::DialogStub));
    test::ScopedJump j4(ds::kTextConstruct, reinterpret_cast<const void*>(&ds::TextStub));
    test::ScopedJump j5(ds::kButtonConstruct, reinterpret_cast<const void*>(&ds::ButtonStub));
    test::ScopedJump j6(ds::kEditConstruct, reinterpret_cast<const void*>(&ds::EditStub));
    test::ScopedJump j7(ds::kSetFormat, reinterpret_cast<const void*>(&ds::FormatStub));
    test::ScopedJump j8(ds::kSetFontType, reinterpret_cast<const void*>(&ds::FontTypeStub));
    test::ScopedJump j9(ds::kAddChild, reinterpret_cast<const void*>(&ds::AddChildStub));
    test::ScopedJump j10(ds::kSetMaxLength, reinterpret_cast<const void*>(&ds::MaxLengthStub));
    test::ScopedJump j11(ds::kEditSetText, reinterpret_cast<const void*>(&ds::EditSetTextStub));
    test::ScopedJump j12(ds::kSetDefaultButton, reinterpret_cast<const void*>(&ds::DefaultStub));
    test::ScopedJump j13(ds::kSetCancelButton, reinterpret_cast<const void*>(&ds::CancelStub));
    test::ScopedJump j14(ds::kSetTooltip, reinterpret_cast<const void*>(&ds::TooltipStub));
    test::ScopedJump j15(ds::kSetChecked, reinterpret_cast<const void*>(&ds::CheckedStub));
    test::ScopedJump j16(lgd::kConfigLoginName, reinterpret_cast<const void*>(&LoginNameStub));
    test::ScopedJump j17(lgd::kConfigRemember, reinterpret_cast<const void*>(&RememberStub));
    test::ScopedJump j18(lgd::kAskSerial, reinterpret_cast<const void*>(&AskSerialStub));
    test::ScopedJump j19(lgd::kForgetLogin, reinterpret_cast<const void*>(&ForgetStub));
    scene::ThisSlot(4 * lgd::kSlotEnable, 1);
    scene::ThisSlot(4 * lgd::kSlotFocus, 1);
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + lgd::kElementVbPtr, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, lgd::kVtorDispBase + 4 * fill.Below(16));
        std::size_t table = kControlVbTables;
        for (const std::int32_t control : {lgd::kNameEdit, lgd::kPasswordEdit, lgd::kLogOnButton, lgd::kButton370,
                                           lgd::kButton404, lgd::kRememberBox}) {
            ds::VbPtr(kThis + control + lgd::kVbPtr, table, 0x50 + 4 * static_cast<std::int32_t>(fill.Below(4)));
            table += 8;
        }
        scene::PutRandomString(fill, kLoginNameAt, 0x1000);
        scene::PutRandomString(fill, kNameAt, 0x1100);
        scene::PutRandomString(fill, kPasswordAt, 0x1200);
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t drawThread = fill.Next32();
        const std::uint32_t shared = fill.Next32();
        const std::uint32_t unkCC = fill.Next32();
        const std::uint32_t prefill = fill.Chance(1, 2) ? fill.Next32() & 0xffffff00u : fill.Next32();
        const std::uint32_t remember = fill.Next32();
        const std::uint32_t mostDerived = fill.Chance(1, 4) ? 0 : 1 + fill.Below(0x300);
        scene::RunOptions options;
        options.seed = fill.Next64();
        auto run = [&](LogonConstructFn fn) {
            return scene::Run(initial, options, [&] {
                return ds::Norm(static_cast<std::uint32_t>(
                    fn(scene::SceneAt(kThis), nullptr, scene::SceneAt(kGraphicsAt), drawThread, shared, unkCC,
                       prefill, reinterpret_cast<const String*>(scene::ScenePtr(kNameAt)),
                       reinterpret_cast<const String*>(scene::ScenePtr(kPasswordAt)), remember, mostDerived)));
            });
        };
        const scene::Result a = run(Original_CLogonDialog_Construct);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CLogonDialog_Construct", i)) {
            break;
        }
    }
}

// Wrong: the third button is also the default button.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uintptr_t graphics,
                                         std::uint32_t drawThread, std::uint32_t sharedData, std::uint32_t unkCC,
                                         std::uint32_t prefill, const String* name, const String* password,
                                         std::uint32_t remember, std::uint32_t mostDerived) {
    CLogonDialog_Construct(self, edx, graphics, drawThread, sharedData, unkCC, prefill, name, password, remember,
                           mostDerived);
    CallThis(lgd::kSetDefaultButton, self, self + lgd::kButton404);
    return self;
}

}  // namespace

S3RE_TEST(LobbyLogonDialog_MatchOriginal) {
    ConstructCompare(ctx, &CLogonDialog_Construct, 1500);
}

S3RE_TEST(LobbyLogonDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    ConstructCompare(probe, &WrongConstruct, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
