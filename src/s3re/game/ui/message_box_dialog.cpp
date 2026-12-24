// Menus::priv::CMessageBox::CMessageBox (0x004927e0; Dirk\netdialogs.cpp,
// wip/r19-part5). thiscall (graphics, title, text, flags, mostDerived)
// ret 0x14; title and text are `const std::string*`. EAX = this.
//
//   most derived: vbptrs +4 = 0x6583cc, +0x3c = 0x6583c4, the virtual base
//     CScreenElement() 0x415610 at +0xf4 (EH state 0);
//   CDialog(rect {200, 160, 600, 360}, *graphics->GuiImagePointer(0x20010),
//     not most derived) 0x427850 (state 1); the rectangles all come from
//     Lobby_ScaleBy4 0x44c450 (a stack local, contents compared);
//   +0xc0 = text (the caller's string, written back by OnOk), +0xc4..+0xd0
//     = 0, the OK functor at +0xd8 (vtable 0x6583c0, this, OnOk 0x492d40,
//     0, 0); the vtables (+0 0x6583b8, +0x38 0x6583ac, element 0x658328)
//     and the vtordisp (displacement - 0xf0);
//   flags & 1: +0xc8 = new(0x94) CTextButton(&{480, 316, 580, 340},
//     0x90078, 0, 0x20001, 1) 0x41b640 (state 2 around it), its +0x38 =
//     the OK functor, AddChild(its element), SetDefaultButton;
//   flags & 2: +0xcc = new(0x94) CTextButton({360, 316, 460, 340},
//     0x90079, ...) (state 3), its +0x44 = 2, AddChild, SetCancelButton;
//   flags & 4: +0xd0 = new(0x90) CEditControl({220, 276, 580, 300},
//     string(*text, 0, npos) 0x408cc0 by value, 1) 0x418820 (state 4; the
//     callee destroys the string), ASSERT(lpInput) line 4981, AddChild(its
//     element), +0xb4 = *GuiImagePointer(0x20011), flags 8 / 0x10 / 0x20
//     set its bytes +0x45 / +0x46 / +0x47, its element's slot 6 (0); then
//     new(0x44) CStaticText(&{220, 180, 580, 260}, title, 0x24) 0x41c3e0
//     (state 6); without the input field the text is {220, 180, 580, 300}
//     (state 7);
//   +0xc4 = the text, ASSERT(lpText) line 5000, SetFormat(16) 0x41ca50, its
//     slot 6 (1), AddChild(the text); with an input field its element's
//     slot 3 (0) (probably SetFocus).
// Unwinding (funcinfo 0x67a368): states 2, 3, 4, 6, 7 operator delete the
// block being constructed, 1 the CDialog part, 0 (most derived) the element,
// as the C++ compiler does for ours.

#include "game/ui/screen_dialogs_layout.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/texts.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

namespace {

constexpr std::uint32_t kCancelResult = 2;
constexpr std::uint32_t kBoxImage = 0x20010;    // GUI group 2, frame 16
constexpr std::uint32_t kInputImage = 0x20011;  // GUI group 2, frame 17
constexpr std::uint32_t kOkText = 0x90078;      // raw-ok: a text id (group 9, text 0x78), not an offset
constexpr std::uint32_t kCancelText = 0x90079;  // raw-ok: a text id
constexpr std::uint32_t kButtonFile = 0x20001;
constexpr std::uint32_t kTextFont = 0x24;
constexpr std::uint32_t kTextFormat = 16;
constexpr std::uint32_t kLpInputLine = 4981;
constexpr std::uint32_t kLpTextLine = 5000;

enum : std::uint32_t {
    kFlagOk = 1,
    kFlagCancel = 2,
    kFlagInput = 4,
    kFlagAsciiOnly = 8,
    kFlagAnyCharacter = 16,
    kFlagPassword = 32,
};

namespace build = ui::build;

// ASSERT(object): operator new gave no memory.
void CheckMemory(bool allocated, const GameText& expression, std::uint32_t line) {
    if (!allocated) {
        S3RE_CALL(0x00610960, Win32_ThrowOutOfMemory)(expression, texts::kNetdialogsFile, line);
    }
}

}  // namespace

CMessageBox::CMessageBox(gfx::CGraphicsData* graphics, const msvc6::String* title, msvc6::String* callersText,
                         std::uint32_t flags)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCMessageBox_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCMessageBox))),
      CDialog(Scaled(50, 40, 150, 90), build::GuiImage(graphics, kBoxImage)),
      text(callersText),
      text_control(nullptr),
      ok_button(nullptr),
      cancel_button(nullptr),
      input_field(nullptr),
      ok_functor(this, S3RE_CALL(0x00492d40, CMessageBox_OnOk)) {
    S3RE_PART_FUNCTION(CMessageBox_ConstructPart, 28);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCMessageBox_group);
    S3RE_ORIGINAL_VTABLE(this, kCMessageBox);
    S3RE_ORIGINAL_VTABLE(Element(), kCMessageBox_element);
    if ((flags & kFlagOk) != 0) {  // 0x492909
        ok_button = new ui::CTextButton(Place{Scaled(120, 79, 145, 85)}, kOkText, 0, kButtonFile);
        ok_button->click_functor = &ok_functor;
        CScreenGroup::AddChild(ok_button->Element());
        SetDefaultButton(ok_button);
    }
    if ((flags & kFlagCancel) != 0) {  // 0x49299d
        cancel_button = new ui::CTextButton(Place{Scaled(90, 79, 115, 85)}, kCancelText, 0, kButtonFile);
        cancel_button->command_id = kCancelResult;
        CScreenGroup::AddChild(cancel_button->Element());
        SetCancelButton(cancel_button);
    }
    Place label{Scaled(55, 45, 145, 75)};
    if ((flags & kFlagInput) != 0) {  // 0x492a32
        input_field = new ui::CEditControl(Scaled(55, 69, 145, 75), StringCopy(callersText).get());
        CheckMemory(input_field != nullptr, texts::kLpInput, kLpInputLine);
        CScreenGroup::AddChild(input_field->Element());
        background = gfx::GuiImage(graphics, kInputImage);
        if ((flags & kFlagAsciiOnly) != 0) {
            input_field->ascii_only = 1;
        }
        if ((flags & kFlagAnyCharacter) != 0) {
            input_field->any_character = 1;
        }
        if ((flags & kFlagPassword) != 0) {
            input_field->password = 1;
        }
        input_field->Element()->SetFlag1F(0);
        label = Place{Scaled(55, 45, 145, 65)};  // above the input field
    }
    text_control = new ui::CStaticText(label, title, kTextFont);
    CheckMemory(text_control != nullptr, texts::kLpText, kLpTextLine);
    text_control->SetFormat(kTextFormat);
    text_control->SetFlag1F(1);
    CScreenGroup::AddChild(text_control);
    if (input_field != nullptr) {
        input_field->Element()->SetFocus(nullptr);
    }
}

extern "C" CMessageBox* __fastcall CMessageBox_ConstructPart(CMessageBox* self, S3RE_PART_EDX(void* edx) gfx::CGraphicsData* graphics,
                                                             const msvc6::String* title, msvc6::String* text,
                                                             std::uint32_t flags,
                                                             std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the menus' message box: a title text, optionally an OK
// and a Cancel button and an input field whose text OK writes back into
// the caller's string (flags 1, 2, 4; flags 8..32 are input field options).
s3re::game::CMessageBox* __fastcall CMessageBox_Construct(CMessageBox* dialog, void*, gfx::CGraphicsData* graphics,
                                                const msvc6::String* title, msvc6::String* text, std::uint32_t flags,
                                                std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CMessageBox_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphics, title, text, flags, mostDerived);
    });
}

S3RE_HOOK(0x004927e0, CMessageBox_Construct, decltype(&CMessageBox_Construct), Original_CMessageBox_Construct,
          CMessageBox_Construct);

#if S3RE_WITH_TESTS
namespace {

namespace kit = ui::kit;

constexpr std::size_t kGraphics = 0x0100;  // the graphics data (only passed on)
constexpr std::size_t kTitle = 0x0110;     // the two strings; their texts in kit::MakeString's slots 0 and 1
constexpr std::size_t kCallersText = 0x0120;

void Compare(test::Context& ctx, decltype(&CMessageBox_Construct) ours, int cases) {
    const auto with = [](decltype(&CMessageBox_Construct) fn) {
        return [fn](CMessageBox* dialog, test::Rng& r, std::uint32_t mostDerived) {
            const std::uintptr_t base = kit::Current().base;
            auto* const buffer = reinterpret_cast<std::uint8_t*>(base);
            auto* const title = reinterpret_cast<msvc6::String*>(base + kTitle);
            auto* const text = reinterpret_cast<msvc6::String*>(base + kCallersText);
            kit::MakeString(r, buffer, *title, 0);
            kit::MakeString(r, buffer, *text, 1);
            const std::uint32_t flags = r.Chance(1, 8) ? r.Next32() : r.Below(64);
            if (r.Chance(1, 6)) {  // the two controls whose memory is checked
                kit::g_dialogRun.failingSize = r.Chance(1, 2) ? sizeof(ui::CEditControl) : sizeof(ui::CStaticText);
            }
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(base + kGraphics), title, text, flags,
                      mostDerived);
        };
    };
    // The label is the last block made: its text's allocator byte.
    const auto normalize = [](CMessageBox* dialog) {
        if (kit::InBuffer(dialog->text_control)) {
            dialog->text_control->text.allocator = 0;
        }
    };
    kit::CompareDialogConstructors<CMessageBox>(
        ctx, "CMessageBox", cases, 40, vbtables::kCMessageBox, vbtables::kCMessageBox_group,
        with(Original_CMessageBox_Construct), with(ours), normalize);
}

// Wrong: the cancel button's result not 2.
CMessageBox* __fastcall WrongConstruct(CMessageBox* self, void* edx, gfx::CGraphicsData* graphics,
                                       const msvc6::String* title, msvc6::String* text, std::uint32_t flags,
                                       std::uint32_t mostDerived) {
    CMessageBox* const result = CMessageBox_Construct(self, edx, graphics, title, text, flags, mostDerived);
    if (self->cancel_button != nullptr) {
        self->cancel_button->command_id = 3;
    }
    return result;
}

}  // namespace

S3RE_TEST(MessageBoxDialog_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CMessageBox_Construct, 1000);
    S3RE_EXPECT(kit::g_dialogsThrown > 100);
}

S3RE_TEST(MessageBoxDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
