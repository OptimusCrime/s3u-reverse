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
// block being constructed (state 5, the string temporary, is never
// entered), 1 ~CDialog (0x42a0a0 on +0xc4), 0 with the base built
// ~CScreenElement (0x4156b0 on +0xf4). Ours does the same in a __finally.

#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "msvc6/string.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// ui/controls.cpp
// ui/screen_element.cpp
// ui/ui_control_constructors.cpp
// ui/ui_control_destructors.cpp
std::uint32_t __fastcall CDialog_Destroy(std::uintptr_t self, void*);
// ui/ui_dialog_setters.cpp
// ui/ui_group_children.cpp
// ui/ui_static_text.cpp
// ui/ui_text_control_constructors.cpp
s3re::game::ui::CEditControl* __fastcall CEditControl_Construct(s3re::game::ui::CEditControl* self, void*, RECT rect, msvc6::String text,
                                                 std::uint32_t mostDerived);

namespace {

constexpr std::uintptr_t kElementConstruct = 0x00415610;  // CScreenElement::CScreenElement() (ours)
constexpr std::uintptr_t kElementDestroy = 0x004156b0;    // CScreenElement::~CScreenElement (ours)
constexpr std::uintptr_t kGuiImagePointer = 0x005fac70;   // CGraphicsData::GuiImagePointer (ours)
constexpr std::uintptr_t kDialogConstruct = 0x00427850;   // CDialog::CDialog (ours)
constexpr std::uintptr_t kDialogDestroy = 0x0042a0a0;     // CDialog::~CDialog (ours)
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;       // operator new (ours)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;    // operator delete (ours)
constexpr std::uintptr_t kTextButtonConstruct = 0x0041b640;  // CTextButton::CTextButton(text id) (ours)
constexpr std::uintptr_t kStringSubstr = 0x00408cc0;      // std::string(x, pos, n) (ours)
constexpr std::uintptr_t kEditConstruct = 0x00418820;     // CEditControl::CEditControl (ours)
constexpr std::uintptr_t kStaticTextConstruct = 0x0041c3e0;  // CStaticText::CStaticText (ours)
constexpr std::uintptr_t kSetFormat = 0x0041ca50;         // CStaticText::SetFormat (ours)
constexpr std::uintptr_t kSetDefaultButton = 0x00427920;  // CDialog::SetDefaultButton (ours)
constexpr std::uintptr_t kSetCancelButton = 0x00427930;   // CDialog::SetCancelButton (ours)
constexpr std::uintptr_t kGroupAddChild = 0x00416f10;     // CScreenGroup::AddChild (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (never returns)
S3RE_CODE_CONSTANT std::uintptr_t kOnOk = S3RE_CODE(0x00492d40, CMessageBox_OnOk);              // CMessageBox::OnOk (ours)

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kElement = sizeof(CMessageBox) + 4;  // behind the vtordisp

constexpr std::uint32_t kCancelKind = 2;

constexpr std::uint32_t kBoxImage = 0x20010;    // GUI group 2, frame 16
constexpr std::uint32_t kInputImageId = 0x20011;  // GUI group 2, frame 17
constexpr std::uint32_t kOkTextId = 0x90078;  // raw-ok: a text id (group 9, text 0x78), not an offset
constexpr std::uint32_t kCancelTextId = 0x90079;  // raw-ok: a text id
constexpr std::uint32_t kButtonFile = 0x20001;
constexpr std::uint32_t kTextFont = 0x24;
constexpr std::uint32_t kTextFormat = 16;
constexpr std::uint32_t kNpos = 0xffffffffu;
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

// Lobby_ScaleBy4: the layout is in units of 4 pixels.
constexpr RECT Scaled(LONG left, LONG top, LONG right, LONG bottom) {
    return RECT{left * 4, top * 4, right * 4, bottom * 4};
}

namespace build = ui::build;
using build::Address;
using ui::CScreenElement;
using ui::StoreOwnVtables;
using ui::CStaticText;
using ui::CTextButton;

void Unwind(CMessageBox* dialog, int state, bool builtBase, void* pending) {
    if (state >= 2) {  // 2, 3, 4, 6, 7: the block being constructed
        S3RE_CALL_AS(kOperatorDelete, msvc6::Crt_OperatorDelete, void(__cdecl*)(void*))(pending);
    }
    if (state >= 1) {
        dialog->ui::CDialog::Destroy();
    }
    if (state >= 0 && builtBase) {
        dialog->Element()->Destroy();
    }
}

// Memory for a control, with its CScreenElement behind it.
void* New(std::size_t size) {
    return S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(size);
}

}  // namespace

s3re::game::CMessageBox* __fastcall CMessageBox_Construct(s3re::game::CMessageBox* self, void* edx, gfx::CGraphicsData* graphics,
                                                const msvc6::String* title, msvc6::String* text, std::uint32_t flags,
                                                std::uint32_t mostDerived);
using MessageBoxConstructFn = decltype(&CMessageBox_Construct);

S3RE_HOOK(0x004927e0, CMessageBox_Construct, decltype(&CMessageBox_Construct), Original_CMessageBox_Construct,
          CMessageBox_Construct);

// Purpose: Builds the menus' message box: a title text, optionally an OK
// and a Cancel button and an input field whose text OK writes back into
// the caller's string (flags 1, 2, 4; flags 8..32 are input field options).
s3re::game::CMessageBox* __fastcall CMessageBox_Construct(CMessageBox* dialog, void*, gfx::CGraphicsData* graphics,
                                                const msvc6::String* title, msvc6::String* text, std::uint32_t flags,
                                                std::uint32_t mostDerived) {
    volatile int state = -1;
    volatile bool builtBase = false;
    void* volatile pending = nullptr;
    __try {
        if (mostDerived != 0) {
            build::StartMostDerived(dialog, vbtables::kCMessageBox, vbtables::kCMessageBox_group);
            builtBase = true;
            state = 0;
        }
        const std::uint32_t background = build::GuiImage(graphics, kBoxImage);
        dialog->CDialog::Construct(Scaled(50, 40, 150, 90), background, 0);
        dialog->text = text;
        dialog->text_control = nullptr;
        dialog->ok_button = nullptr;
        dialog->cancel_button = nullptr;
        dialog->input_field = nullptr;
        dialog->ok_functor.Bind(vtables::kCMessageBoxOkFunctor, dialog, static_cast<std::uint32_t>(kOnOk));
        state = 1;
        StoreOwnVtables(dialog, vtables::kCMessageBox, vtables::kCMessageBox_group, vtables::kCMessageBox_element);

        if ((flags & kFlagOk) != 0) {  // 0x492909
            auto* button = static_cast<CTextButton*>(New(sizeof(ui::WithElement<CTextButton>)));
            pending = button;
            state = 2;
            if (button != nullptr) {
                const RECT rect = Scaled(120, 79, 145, 85);
                button = button->ConstructTextId(&rect, kOkTextId, 0, kButtonFile, 1);
            }
            dialog->ok_button = button;
            button->click_functor = &dialog->ok_functor;
            state = 1;
            dialog->AddChild(build::ElementOf(button));
            dialog->SetDefaultButton(Address(button));
        }
        if ((flags & kFlagCancel) != 0) {  // 0x49299d
            auto* button = static_cast<CTextButton*>(New(sizeof(ui::WithElement<CTextButton>)));
            pending = button;
            state = 3;
            if (button != nullptr) {
                const RECT rect = Scaled(90, 79, 115, 85);
                button = button->ConstructTextId(&rect, kCancelTextId, 0, kButtonFile, 1);
            }
            dialog->cancel_button = button;
            button->command_id = kCancelKind;
            state = 1;
            dialog->AddChild(build::ElementOf(button));
            dialog->SetCancelButton(Address(button));
        }
        RECT textRect = Scaled(55, 45, 145, 75);
        int textState = 7;
        if ((flags & kFlagInput) != 0) {  // 0x492a32
            auto* edit = static_cast<ui::CEditControl*>(New(sizeof(ui::WithElement<ui::CEditControl>)));
            pending = edit;
            state = 4;
            if (edit != nullptr) {
                // The copy's bytes go over as they are: the control takes the string over.
                msvc6::String copy;
                copy.FromSubstrDefault(text, 0, kNpos);
                edit = S3RE_CALL(kEditConstruct, CEditControl_Construct)(
                    edit, nullptr, Scaled(55, 69, 145, 75), copy, 1);
            }
            state = 1;
            dialog->input_field = edit;
            if (edit == nullptr) {
                S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpInput, texts::kNetdialogsFile,
                                                                     kLpInputLine);
            }
            dialog->AddChild(build::ElementOf(edit));
            dialog->background = build::GuiImage(graphics, kInputImageId);
            if ((flags & kFlagAsciiOnly) != 0) {
                edit->ascii_only = 1;
            }
            if ((flags & kFlagAnyCharacter) != 0) {
                edit->any_character = 1;
            }
            if ((flags & kFlagPassword) != 0) {
                edit->password = 1;
            }
            edit->Element()->Virtual().SetFlag1F(0);
            textRect = Scaled(55, 45, 145, 65);  // above the input field
            textState = 6;
        }
        auto* textControl = static_cast<CStaticText*>(New(sizeof(CStaticText)));  // 0x492b8e without an input field
        pending = textControl;
        state = textState;
        if (textControl != nullptr) {
            textControl = static_cast<CStaticText*>(
                textControl->Construct(&textRect, title, kTextFont));
        }
        state = 1;
        dialog->text_control = textControl;
        if (textControl == nullptr) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpText, texts::kNetdialogsFile, kLpTextLine);
        }
        textControl->SetFormat(kTextFormat);
        textControl->Virtual().SetFlag1F(1);
        dialog->AddChild(textControl);
        if (dialog->input_field != nullptr) {
            dialog->input_field->Element()->Virtual().SetFocus(nullptr);
        }
    } __finally {
        if (AbnormalTermination()) {
            Unwind(dialog, state, builtBase, pending);
        }
    }
    return dialog;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): every callee a recording stub;
// operator new hands out blocks in the buffer, the control constructor
// stubs give them a vbptr / vtable leading to the kit's recording vtable.
// The element's vbtable either the class's own (most derived) or one in
// the buffer. One case in three makes the n-th recorded call throw a game
// exception (Win32::ThrowOutOfMemory, real): the unwind actions are
// compared through the destructor / delete stubs' calls. A null block
// from operator new is not tested (both crash on the button's field).
// ---------------------------------------------------------------------------

namespace {

struct StringBytes {  // a std::string passed by value (MSVC 6 layout, 16 bytes)
    std::uint32_t words[4];
};

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kHeap = 0x2000;      // operator new's blocks (0x100 each)
constexpr std::size_t kGraphics = 0x3000;  // only passed on
constexpr std::size_t kTitle = 0x3100;     // only passed on
constexpr std::size_t kCallerText = 0x3200;

int g_calls = 0;
int g_throwAt = -1;
int g_blocks = 0;
std::size_t g_nextSlot = 4;  // vbtable slots for the new controls

std::uint8_t* Buffer() { return reinterpret_cast<std::uint8_t*>(kit::Current().base); }

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    if (g_calls++ == g_throwAt) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)("x", "y", 1);
    }
    if (call.callee == kOperatorNew) {
        return static_cast<std::uint32_t>(kit::Current().base + kHeap + 0x100 * static_cast<std::size_t>(g_blocks++));
    }
    return (call.callee * 2654435761u) ^ call.self;
}

std::uint32_t __fastcall GuiImageStub(std::uint32_t self, void*, std::uint32_t out, std::uint32_t id) {
    const std::uint32_t values[2] = {out, id};
    *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(out)) =
        kit::Record(kGuiImagePointer, self, values, 2, false);
    return out;
}
std::uint32_t __fastcall DialogStub(std::uint32_t self, void*, RECT rect, std::uint32_t background,
                                    std::uint32_t mostDerived) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     background, mostDerived};
    return kit::Record(kDialogConstruct, self, values, 6, false);
}
// A control with a vbptr at +4 (its element in the buffer, fake vtable).
void GiveElement(std::uint32_t self) {
    kit::VbPtr(Buffer(), self - kit::Current().base + kElementVbPtr, 0x60, g_nextSlot++);
}
std::uint32_t __fastcall TextButtonStub(std::uint32_t self, void*, std::uint32_t rect, std::uint32_t textId,
                                        std::uint32_t toggle, std::uint32_t file, std::uint32_t mostDerived) {
    const std::uint32_t values[5] = {rect, textId, toggle, file, mostDerived};
    kit::Record(kTextButtonConstruct, self, values, 5, true);
    GiveElement(self);
    return self;
}
std::uint32_t __fastcall StringStub(std::uint32_t self, void*, std::uint32_t x, std::uint32_t pos, std::uint32_t n) {
    const std::uint32_t values[3] = {x, pos, n};
    const std::uint32_t hash = kit::Record(kStringSubstr, self, values, 3, false);
    auto* words = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(self));
    words[0] = hash;
    words[1] = kit::Normalize(x);
    words[2] = pos;
    words[3] = n;
    return self;
}
std::uint32_t __fastcall EditStub(std::uint32_t self, void*, RECT rect, StringBytes text, std::uint32_t mostDerived) {
    const std::uint32_t values[8] = {static_cast<std::uint32_t>(rect.left),
                                     static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right),
                                     static_cast<std::uint32_t>(rect.bottom),
                                     text.words[0],
                                     text.words[1] ^ (text.words[2] * 31),
                                     text.words[3],
                                     mostDerived};
    kit::Record(kEditConstruct, self, values, 8, false);
    GiveElement(self);
    return self;
}
std::uint32_t __fastcall StaticTextStub(std::uint32_t self, void*, std::uint32_t rect, std::uint32_t title,
                                        std::uint32_t font) {
    const std::uint32_t values[3] = {rect, title, font};
    kit::Record(kStaticTextConstruct, self, values, 3, true);
    kit::FakeObject(Buffer(), self - kit::Current().base);
    return self;
}

template <typename Fn>
std::uint32_t Catching(Fn fn) {
    test::CaughtException caught;
    __try {
        fn();
    } __except (test::CatchGameException(GetExceptionInformation(), &caught)) {
        return 0xdead;
    }
    return 0;
}

void Setup(test::Rng& r, std::uint8_t* b) {
    if (r.Chance(1, 2)) {
        kit::Put(b, kThis + kElementVbPtr, vbtables::kCMessageBox);
    } else {
        kit::VbPtr(b, kThis + kElementVbPtr, static_cast<std::int32_t>(kElement - kElementVbPtr), 2);
    }
    kit::FakeObject(b, kThis + kElement);
}

struct Args {
    std::uint32_t flags, most;
    int throwAt;
};
Args Draw(test::Rng& r) {
    Args args{};
    args.flags = r.Chance(1, 8) ? r.Next32() : r.Below(64);
    args.most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
    args.throwAt = r.Chance(1, 3) ? static_cast<int>(r.Below(26)) : -1;
    return args;
}

void Reset(const Args& args) {
    g_calls = 0;
    g_throwAt = args.throwAt;
    g_blocks = 0;
    g_nextSlot = 4;
}

void CompareAll(test::Context& ctx, MessageBoxConstructFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kElementConstruct, 0>()
        .This<kElementDestroy, 0>()
        .This<kDialogDestroy, 0>()
        .This<kSetDefaultButton, 1>()
        .This<kSetCancelButton, 1>()
        .This<kGroupAddChild, 1>()
        .This<kSetFormat, 1>()
        .Cdecl<kOperatorNew, 1>()
        .Cdecl<kOperatorDelete, 1>();
    test::ScopedJump image(kGuiImagePointer, reinterpret_cast<const void*>(&GuiImageStub));
    test::ScopedJump dialog(kDialogConstruct, reinterpret_cast<const void*>(&DialogStub));
    test::ScopedJump button(kTextButtonConstruct, reinterpret_cast<const void*>(&TextButtonStub));
    test::ScopedJump string(kStringSubstr, reinterpret_cast<const void*>(&StringStub));
    test::ScopedJump edit(kEditConstruct, reinterpret_cast<const void*>(&EditStub));
    test::ScopedJump label(kStaticTextConstruct, reinterpret_cast<const void*>(&StaticTextStub));
    kit::Compare(
        ctx, "CMessageBox", cases, Setup,
        [](std::uintptr_t base, test::Rng& r) {
            const Args args = Draw(r);
            Reset(args);
            std::uintptr_t eax = 0;
            const std::uint32_t threw = Catching([&] {
                eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Original_CMessageBox_Construct(reinterpret_cast<s3re::game::CMessageBox*>(base + kThis), nullptr, reinterpret_cast<s3re::game::gfx::CGraphicsData*>(base + kGraphics), reinterpret_cast<const s3re::msvc6::String*>(base + kTitle),
                                                     reinterpret_cast<s3re::msvc6::String*>(base + kCallerText), args.flags, args.most)));
            });
            return threw != 0 ? threw : static_cast<std::uint32_t>(eax);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const Args args = Draw(r);
            Reset(args);
            std::uintptr_t eax = 0;
            const std::uint32_t threw = Catching([&] {
                eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(ours(reinterpret_cast<s3re::game::CMessageBox*>(base + kThis), nullptr, reinterpret_cast<s3re::game::gfx::CGraphicsData*>(base + kGraphics), reinterpret_cast<const s3re::msvc6::String*>(base + kTitle), reinterpret_cast<s3re::msvc6::String*>(base + kCallerText), args.flags,
                           args.most)));
            });
            return threw != 0 ? threw : static_cast<std::uint32_t>(eax);
        },
        0xffffffffu, &Effect);
}

// Wrong: the cancel button's kind (+0x44) not 2.
std::uintptr_t __fastcall WrongConstruct(CMessageBox* self, void* edx, gfx::CGraphicsData* graphics, const msvc6::String* title,
                                         msvc6::String* text, std::uint32_t flags, std::uint32_t mostDerived) {
    const std::uintptr_t result = reinterpret_cast<std::uintptr_t>(CMessageBox_Construct(self, edx, graphics, title, text, flags, mostDerived));
    auto* const dialog = reinterpret_cast<CMessageBox*>(self);
    if (dialog->cancel_button != nullptr) {
        dialog->cancel_button->command_id = 3;
    }
    return result;
}

}  // namespace

S3RE_TEST(MessageBoxDialog_MatchOriginal) {
    CompareAll(ctx, &CMessageBox_Construct, 600);
}

S3RE_TEST(MessageBoxDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, test::AnyFunction(&WrongConstruct), 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
