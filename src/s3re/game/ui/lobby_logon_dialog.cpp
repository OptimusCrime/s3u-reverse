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
// Difference from the original (docs/todo/known-differences.md): the
// labels take their allocator byte from the low byte of their rectangle's
// address (ui_static_text.cpp), a stack address here; never read.
//
// Unwinding (funcinfo 0x633fed, states 0..0xd): the members built so far, the CDialog
// part and, most derived, the element, as the C++ compiler does for ours.

#include "game/call.h"
#include "game/globals.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

msvc6::String* __fastcall Lobby_AskSerial(CLogonDialog* self, void*, msvc6::String* result);  // ui/lobby_serial_prompt.cpp
void __fastcall Lobby_ForgetLogin(CLogonDialog* self, void*, std::uint32_t close);            // ui/lobby_serial_prompt.cpp
void __fastcall Lobby_ShowMessage90159(CLogonDialog* self, void*, ui::CScreenElement* sender);  // ui/lobby_message_functor.cpp

namespace {

constexpr PixelRect kScreen{0, 0, 800, 600};
constexpr std::uint32_t kBackground = 0x20013;
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kButtonGfx = 0x20001;
constexpr std::uint32_t kMaxLength = 32;
constexpr std::uint32_t kRememberTooltip = 0x9013d;  // raw-ok: text id
constexpr std::uint32_t kTitleFormat = 0x25;
constexpr std::uint32_t kTitleFont = 7;

// The user name of the last log-on.
const msvc6::String* StoredLoginName() { return g_config.get().String14(); }

}  // namespace

CLogonDialog::CLogonDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                           MenuSharedData* sharedData, std::uint8_t unknown, std::uint8_t fillIn,
                           const msvc6::String* nameText, const msvc6::String* passwordText, std::uint32_t remember)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCLogonDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCLogonDialog))),
      CDialog(kScreen, ui::build::GuiImage(graphicsData, kBackground)),
      shared(sharedData),
      graphics(graphicsData),
      draw_thread(drawThread),
      unk_cc(unknown),
      prefill(fillIn),
      name(fillIn),
      password(fillIn),
      title(Place{PixelRect{220, 150, 580, 200}}, 0x900a5, kTextFlags),
      name_caption(Place{PixelRect{220, 200, 340, 224}}, 0x900a3, kTextFlags),
      password_caption(Place{PixelRect{220, 234, 340, 258}}, 0x900a4, kTextFlags),
      name_edit(PixelRect{348, 200, 472, 224}, StringCopy(StoredLoginName()).get()),
      password_edit(PixelRect{348, 234, 580, 258}, &kNoCaption),
      log_on_button(Place{PixelRect{220, 270, 320, 294}}, 0x900a0, 0, kButtonGfx),
      button370(Place{PixelRect{480, 270, 580, 294}}, 0x900a1, 0, kButtonGfx),
      cancel_button(Place{PixelRect{372, 270, 472, 294}}, 0x900a2, 0, kButtonGfx),
      remember_box(Place{PixelRect{480, 200, 580, 224}}, 0x9013c, 1, kButtonGfx),
      log_on_functor(this, S3RE_CALL(0x0043a130, CLogonDialog_LogOn)),
      cancel_functor(this, S3RE_CALL(0x00439f30, CLogonDialog_OnCancel)),
      edit_functor(this, S3RE_CALL(0x00439f40, Lobby_ShowMessage90159)),
      poll_functor(this, S3RE_CALL(0x00439c20, CLogonDialog_OnPoll)) {
    S3RE_PART_FUNCTION(CLogonDialog_ConstructPart, 44);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCLogonDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCLogonDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCLogonDialog_element);
    for (ui::CEditControl* const edit : {&name_edit, &password_edit}) {
        edit->ascii_only = 1;
        edit->SetMaxLength(kMaxLength);
        edit->Element()->SetFlag1F(1);
    }
    password_edit.password = 1;

    // 0x4391e9: the check box; the caller's texts.
    remember_box.SetTooltipTextId(kRememberTooltip);
    remember_box.SetChecked(g_config.get().Byte24());
    if (prefill != 0) {
        name_edit.SetText(nameText);
        password_edit.SetText(passwordText);
        remember_box.SetChecked(remember);
    }
    title.SetFormat(kTitleFormat);
    title.SetFontType(kTitleFont);

    // 0x439261: the actions.
    log_on_button.click_functor = &log_on_functor;
    button370.click_functor = &log_on_functor;
    button370.timer_functor = &poll_functor;
    cancel_button.click_functor = &cancel_functor;
    name_edit.reject_functor = &edit_functor;
    password_edit.reject_functor = &edit_functor;

    // 0x43927f: the children.
    CScreenGroup::AddChild(&title);
    CScreenGroup::AddChild(&name_caption);
    CScreenGroup::AddChild(name_edit.Element());
    CScreenGroup::AddChild(&password_caption);
    CScreenGroup::AddChild(password_edit.Element());
    CScreenGroup::AddChild(button370.Element());
    CScreenGroup::AddChild(log_on_button.Element());
    CScreenGroup::AddChild(cancel_button.Element());
    CScreenGroup::AddChild(remember_box.Element());
    name_edit.Element()->SetFocus(nullptr);
    SetDefaultButton(&button370);
    SetCancelButton(&cancel_button);

    {  // 0x4393b8: a serial asked for and dropped at once.
        StringResult serial;
        S3RE_CALL(0x00439540, Lobby_AskSerial)(this, nullptr, serial.out());
    }
    S3RE_CALL(0x004399d0, Lobby_ForgetLogin)(this, nullptr, 0);
}

}  // namespace s3re::game

namespace s3re::game::ui {

using msvc6::String;

S3RE_CONSTRUCT_PART(CLogonDialog, CLogonDialog_ConstructPart, gfx::CGraphicsData* graphics,
                    menus::CDrawThread* drawThread, MenuSharedData* sharedData, std::uint8_t unkCC,
                    std::uint8_t prefill, const String* name, const String* password, std::uint32_t remember,
                    std::uint32_t mostDerived);

// Purpose: Builds the internet lobby's log-on dialog (name, password,
// "remember me", log-on and two other buttons), filled in from the
// configuration or, when asked to, from the caller's name and password.
s3re::game::CLogonDialog* __fastcall CLogonDialog_Construct(
    CLogonDialog* dialog, void*, gfx::CGraphicsData* graphics, menus::CDrawThread* drawThread, MenuSharedData* sharedData, std::uint32_t unkCC,
    std::uint32_t prefill, const String* name, const String* password, std::uint32_t remember,
    std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CLogonDialog_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphics, drawThread, sharedData, static_cast<std::uint8_t>(unkCC), static_cast<std::uint8_t>(prefill), name,
                                          password, remember, mostDerived);
    });
}

S3RE_HOOK(0x00438d70, CLogonDialog_Construct, decltype(&CLogonDialog_Construct), Original_CLogonDialog_Construct,
          CLogonDialog_Construct);

#if S3RE_WITH_TESTS
namespace {

namespace kit = ui::kit;

constexpr std::size_t kGraphics = 0x0100;  // the graphics data, the thread, the shared data (only passed on)
constexpr std::size_t kName = 0x0140;      // the three strings; their texts in kit::MakeString's slots
constexpr std::size_t kPassword = 0x0150;
constexpr std::size_t kLoginName = 0x0160;

std::uint32_t __fastcall LoginNameStub(std::uint32_t, void*) {
    kit::Record(0x00412120, 0, nullptr, 0);
    return static_cast<std::uint32_t>(kit::Current().base + kLoginName);
}
// The serial: none, or up to nine digits in a block of its own, sometimes shared.
String* __fastcall AskSerialStub(std::uint32_t self, void*, String* out) {
    const std::uint32_t value = kit::Record(0x00439540, self, nullptr, 0);
    framework::MakeEmpty(out, 0);
    out->AssignChars("123456789", value % 10);
    if (out->ptr != nullptr && (value & 0x100) != 0) {
        ++out->ReferenceCount();
    }
    return out;
}

std::uint32_t __fastcall SetTextStub(std::uint32_t self, void*, const String* text) {
    return kit::RecordText(0x00418b40, self, *text);
}

void Compare(test::Context& ctx, decltype(&CLogonDialog_Construct) ours, int cases) {
    kit::Stubs stubs;
    stubs.This<0x00412270, 0>()  // GameConfig::Byte24
        .This<0x004399d0, 1>();  // Lobby_ForgetLogin
    const test::ScopedJump loginName(0x00412120, reinterpret_cast<const void*>(&LoginNameStub));
    const test::ScopedJump setText(0x00418b40, reinterpret_cast<const void*>(&SetTextStub));  // CEditControl::SetText
    const test::ScopedJump askSerial(0x00439540, reinterpret_cast<const void*>(&AskSerialStub));
    const auto with = [](decltype(&CLogonDialog_Construct) fn) {
        return [fn](CLogonDialog* dialog, test::Rng& r, std::uint32_t mostDerived) {
            const std::uintptr_t base = kit::Current().base;
            auto* const buffer = reinterpret_cast<std::uint8_t*>(base);
            std::size_t slot = 0;
            for (const std::size_t at : {kName, kPassword, kLoginName}) {
                kit::MakeString(r, buffer, *reinterpret_cast<String*>(base + at), slot++);
            }
            const std::uint32_t prefill = r.Chance(1, 2) ? r.Next32() & ~0xffu : r.Next32();
            const std::uint32_t unknown = r.Next32();
            const std::uint32_t remember = r.Next32();
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(base + kGraphics),
                      reinterpret_cast<menus::CDrawThread*>(base + kGraphics + 0x10),
                      reinterpret_cast<MenuSharedData*>(base + kGraphics + 0x20), unknown, prefill,
                      reinterpret_cast<const String*>(base + kName), reinterpret_cast<const String*>(base + kPassword),
                      remember, mostDerived);
        };
    };
    kit::CompareDialogConstructors<CLogonDialog>(ctx, "CLogonDialog", cases, 70, vbtables::kCLogonDialog,
                                                 vbtables::kCLogonDialog_group,
                                                 with(Original_CLogonDialog_Construct), with(ours),
                                                 [](CLogonDialog* dialog) {
                                                     for (CStaticText* const label :
                                                          {&dialog->title, &dialog->name_caption,
                                                           &dialog->password_caption}) {
                                                         label->text.allocator = 0;  // a stack byte, see above
                                                     }
                                                 });
}

// Wrong: the third button is also the default button.
CLogonDialog* __fastcall WrongConstruct(
    CLogonDialog* self, void* edx, gfx::CGraphicsData* graphics, menus::CDrawThread* drawThread, MenuSharedData* sharedData, std::uint32_t unkCC,
    std::uint32_t prefill, const String* name, const String* password, std::uint32_t remember,
    std::uint32_t mostDerived) {
    CLogonDialog* const result = CLogonDialog_Construct(self, edx, graphics, drawThread, sharedData, unkCC, prefill,
                                                        name, password, remember, mostDerived);
    self->SetDefaultButton(&self->cancel_button);
    return result;
}

}  // namespace

S3RE_TEST(LobbyLogonDialog_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CLogonDialog_Construct, 1000);
    S3RE_EXPECT(kit::g_dialogsThrown > 100);
}

S3RE_TEST(LobbyLogonDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
