// Menus::priv::CBriefingDialog::CBriefingDialog (0x00479de0;
// Dirk\netdialogs.cpp, r19-part4). thiscall (graphicsData, drawThread,
// text, title, mostDerived) ret 0x14. EAX = this.
//
//   most derived: vbptrs +4 = 0x657db8, +0x3c = 0x657db0, the virtual base
//     CScreenElement() 0x415610 at +0xaa4 (EH state 0);
//   CDialog(rect {0, 0, 800, 600}, background, not most derived) 0x427850,
//     the background CGraphicsData::GuiImagePointer 0x5fac70 (on
//     graphicsData; (&result, 0x20008), the result in the argument slot of
//     mostDerived in the original, a local in ours) (state 1);
//   +0xc4 = graphicsData, +0xc0 = drawThread;
//   two CTextViews 0x420510 at +0xc8 (rect ScaleBy4(21, 15, 175, 72), 1, 1;
//     state 2) and +0x520 (rect ScaleBy4(83, 83, 175, 135), 0, 1; state 3),
//     the rects from Lobby_ScaleBy4 0x44c450 on the dialog into locals;
//   two CTextButtons (text id) 0x41b640 at +0x974 (ScaleBy4(170, 139, 195,
//     145), text 0x900d1, 0, 0x20001, 1; state 4) and +0xa08 (ScaleBy4(140,
//     139, 165, 145), text 0x900d2, 0, 0x20001, 1; state 5);
//   the vtables (+0 0x657dac, +0x38 0x657da0, the element 0x657d1c) and the
//     vtordisp before the element (displacement - 0xaa0);
//   each text view: SetText 0x420890 (text / title), ScrollTo(0) 0x420d60,
//     then its element's virtual slot 6 (+0x18) with 1;
//   +0xa4c = 1 and +0x9b8 = 2 (the two buttons' +0x44, probably their
//     dialog results);
//   the group part's AddChild 0x416f10 with the elements of text view 1,
//     text view 2, button +0xa08, button +0x974 (each null for a null
//     member, which can't happen); SetDefaultButton(+0x974) 0x427920,
//     SetCancelButton(+0xa08) 0x427930.
// Unwinding (funcinfo 0x6775c8): state 5 ~CTextButton 0x439520 on +0xa08,
// 4 the same on +0x974, 3 ~CTextView 0x4416e0 on +0x520, 2 the same on
// +0xc8, 1 ~CDialog 0x42a0a0 on +0xc4, 0 with the base built
// ~CScreenElement 0x4156b0 on +0xaa4. Ours does the same in a __finally.

#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "msvc6/string.h"
#include "game/ui/member_test_kit.h"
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
// msvc6/deleting_destructors.cpp
std::uint32_t __fastcall CompleteDestructor_439520(std::uintptr_t self, void*);
std::uint32_t __fastcall CompleteDestructor_4416e0(std::uintptr_t self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(void* self, void*, std::uint32_t out, std::uint32_t id);
std::uint32_t __stdcall Lobby_ScaleBy4_44c450(std::uint32_t* out, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                              std::uint32_t d);
// ui/controls.cpp
std::uintptr_t __fastcall CTextButton_ConstructTextId(std::uintptr_t self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t toggle, std::uint32_t file,
                                                      std::uint32_t mostDerived);
// ui/screen_element.cpp
std::uint32_t __fastcall CScreenElement_Destroy(void* self, void*);
void* __fastcall CScreenElement_Construct(void* self, void*);
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
// ui/ui_control_destructors.cpp
std::uint32_t __fastcall CDialog_Destroy(std::uintptr_t self, void*);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CDialog_SetCancelButton(std::uintptr_t self, void*, std::uint32_t button);
std::uint32_t __fastcall CDialog_SetDefaultButton(std::uintptr_t self, void*, std::uint32_t button);
std::uint32_t __fastcall CTextView_ScrollTo(std::uintptr_t self, void*, std::uint32_t line);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenGroup_AddChild(std::uintptr_t self, void*, std::uint32_t child);
// ui/ui_text_control_constructors.cpp
std::uintptr_t __fastcall CTextView_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t flags,
                                              std::uint32_t mostDerived);
// ui/ui_text_view_text.cpp
std::uint32_t __fastcall CTextView_SetText(std::uintptr_t self, void*, const msvc6::String* text);

namespace {

constexpr std::uintptr_t kElementConstruct = 0x00415610;  // CScreenElement::CScreenElement()
constexpr std::uintptr_t kElementDestroy = 0x004156b0;    // CScreenElement::~CScreenElement
constexpr std::uintptr_t kDialogConstruct = 0x00427850;   // CDialog::CDialog
constexpr std::uintptr_t kDialogDestroy = 0x0042a0a0;     // CDialog::~CDialog
constexpr std::uintptr_t kGuiImage = 0x005fac70;          // CGraphicsData::GuiImagePointer
constexpr std::uintptr_t kScaleBy4 = 0x0044c450;          // Lobby_ScaleBy4 (rect from 4-pixel units)
constexpr std::uintptr_t kTextViewConstruct = 0x00420510;  // CTextView::CTextView
constexpr std::uintptr_t kTextViewDestroy = 0x004416e0;    // ~CTextView
constexpr std::uintptr_t kButtonConstruct = 0x0041b640;    // CTextButton::CTextButton (text id)
constexpr std::uintptr_t kButtonDestroy = 0x00439520;      // ~CTextButton
constexpr std::uintptr_t kSetText = 0x00420890;            // CTextView::SetText
constexpr std::uintptr_t kScrollTo = 0x00420d60;           // CTextView::ScrollTo
constexpr std::uintptr_t kGroupAddChild = 0x00416f10;      // CScreenGroup::AddChild
constexpr std::uintptr_t kSetDefaultButton = 0x00427920;   // CDialog::SetDefaultButton
constexpr std::uintptr_t kSetCancelButton = 0x00427930;    // CDialog::SetCancelButton

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kGroupPart = 0x38;
constexpr std::size_t kGroupVbPtr = 0x3c;
constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kGraphicsData = 0xc4;
constexpr std::size_t kDialogEnd = 0xc4;  // ~CDialog's `this`
constexpr std::size_t kTextView = 0xc8;
constexpr std::size_t kTitleView = 0x520;
constexpr std::size_t kOkButton = 0x974;
constexpr std::size_t kBackButton = 0xa08;
constexpr std::size_t kElement = 0xaa4;
constexpr std::size_t kViewVbPtr = 4;     // a control's vbptr, relative to the control
constexpr std::size_t kButtonResult = 0x44;  // a button's result field, relative to the button
constexpr std::int32_t kVtorDispBase = 0xaa0;
constexpr std::uint32_t kOkResult = 2;
constexpr std::uint32_t kBackResult = 1;
constexpr std::uint32_t kBackgroundImage = 0x20008;
constexpr std::uint32_t kOkText = 0x900d1;    // raw-ok: a text id
constexpr std::uint32_t kBackText = 0x900d2;  // raw-ok: a text id
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kSlotShow = 6;  // the element's virtual slot 6 (+0x18), called with 1
constexpr LONG kScreenWidth = 800;
constexpr LONG kScreenHeight = 600;

std::uint32_t& Field(std::uintptr_t self, std::size_t offset) {
    return *reinterpret_cast<std::uint32_t*>(self + offset);  // raw-ok: the dialog's own fields
}

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using ScaleFn = RECT*(__fastcall*)(std::uintptr_t self, void* edx, RECT* out, std::int32_t x, std::int32_t y,
                                   std::int32_t right, std::int32_t bottom);

template <typename F>
void Call0(F fn, std::uintptr_t self) {
    reinterpret_cast<Thiscall0>(fn)(self, nullptr);
}
template <typename F>
void Call1(F fn, std::uintptr_t self, std::uintptr_t a) {
    reinterpret_cast<Thiscall1>(fn)(self, nullptr, static_cast<std::uint32_t>(a));
}

std::int32_t Displacement(std::uintptr_t vbptrAt) {
    return reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(Field(vbptrAt, 0)))[1];
}

// The CScreenElement virtual base of a control at self + offset (0 for a
// null control).
std::uintptr_t ElementOf(std::uintptr_t self, std::size_t offset) {
    const std::uintptr_t control = self + offset;
    if (control == 0) {
        return 0;
    }
    return control + kViewVbPtr + static_cast<std::size_t>(Displacement(control + kViewVbPtr));
}

void Unwind(std::uintptr_t self, int state, bool builtBase) {
    if (state >= 5) {
        Call0(S3RE_CALL(kButtonDestroy, msvc6::CompleteDestructor_439520), self + kBackButton);
    }
    if (state >= 4) {
        Call0(S3RE_CALL(kButtonDestroy, msvc6::CompleteDestructor_439520), self + kOkButton);
    }
    if (state >= 3) {
        Call0(S3RE_CALL(kTextViewDestroy, msvc6::CompleteDestructor_4416e0), self + kTitleView);
    }
    if (state >= 2) {
        Call0(S3RE_CALL(kTextViewDestroy, msvc6::CompleteDestructor_4416e0), self + kTextView);
    }
    if (state >= 1) {
        Call0(S3RE_CALL(kDialogDestroy, CDialog_Destroy), self + kDialogEnd);
    }
    if (state >= 0 && builtBase) {
        Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), self + kElement);
    }
}

// A text view's text, scrolled to the top, then its element's slot 6 (1).
void FillView(std::uintptr_t self, std::size_t view, std::uint32_t text) {
    Call1(S3RE_CALL(kSetText, CTextView_SetText), self + view, text);
    Call1(S3RE_CALL(kScrollTo, CTextView_ScrollTo), self + view, 0);
    const std::uintptr_t vbptrAt = self + view + kViewVbPtr;
    const std::uintptr_t element = vbptrAt + static_cast<std::size_t>(Displacement(vbptrAt));
    const auto* vtable = reinterpret_cast<const Thiscall1*>(static_cast<std::uintptr_t>(Field(element, 0)));
    vtable[kSlotShow](element, nullptr, 1);
}

}  // namespace

std::uintptr_t __fastcall CBriefingDialog_Construct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                                    std::uint32_t drawThread, std::uint32_t text,
                                                    std::uint32_t title, std::uint32_t mostDerived);
using BriefingConstructFn = decltype(&CBriefingDialog_Construct);

S3RE_HOOK(0x00479de0, CBriefingDialog_Construct, BriefingConstructFn, Original_CBriefingDialog_Construct,
          CBriefingDialog_Construct);

// Purpose: Builds the mission briefing screen: the briefing text and its
// title in two text views over the briefing background, with two buttons
// (start and back, probably).
std::uintptr_t __fastcall CBriefingDialog_Construct(std::uintptr_t self, void*, std::uint32_t graphicsData,
                                                    std::uint32_t drawThread, std::uint32_t text,
                                                    std::uint32_t title, std::uint32_t mostDerived) {
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            Field(self, kElementVbPtr) = vbtables::kCBriefingDialog;
            Field(self, kGroupVbPtr) = vbtables::kCBriefingDialog_group;
            Call0(S3RE_CALL(kElementConstruct, CScreenElement_Construct), self + kElement);
            builtBase = true;
            state = 0;
        }
        std::uint32_t backgroundSlot = 0;
        const std::uint32_t background =
            *reinterpret_cast<std::uint32_t*>(S3RE_CALL(kGuiImage, CGraphicsData_GuiImagePointer)(reinterpret_cast<void*>(graphicsData), nullptr, reinterpret_cast<std::uint32_t>(&backgroundSlot),
                kBackgroundImage));
        const RECT screen{0, 0, kScreenWidth, kScreenHeight};
        S3RE_CALL(kDialogConstruct, CDialog_Construct)(self, nullptr, screen, background, 0);
        Field(self, kGraphicsData) = graphicsData;
        state = 1;
        Field(self, kDrawThread) = drawThread;
        RECT first{};
        RECT second{};
        const auto scale = [&](RECT* out, std::int32_t x, std::int32_t y, std::int32_t right, std::int32_t bottom) {
            return S3RE_CALL_AS(kScaleBy4, Lobby_ScaleBy4_44c450, ScaleFn)(self, nullptr, out, x, y, right, bottom);
        };
        S3RE_CALL(kTextViewConstruct, CTextView_Construct)(self + kTextView, nullptr, scale(&first, 21, 15, 175, 72), 1,
                                                           1);
        state = 2;
        S3RE_CALL(kTextViewConstruct, CTextView_Construct)(self + kTitleView, nullptr, scale(&second, 83, 83, 175, 135),
                                                           0, 1);
        state = 3;
        S3RE_CALL(kButtonConstruct, CTextButton_ConstructTextId)(
            self + kOkButton, nullptr, scale(&first, 170, 139, 195, 145), kOkText, 0, kButtonStyle, 1);
        state = 4;
        S3RE_CALL(kButtonConstruct, CTextButton_ConstructTextId)(
            self + kBackButton, nullptr, scale(&second, 140, 139, 165, 145), kBackText, 0, kButtonStyle, 1);
        Field(self, 0) = vtables::kCBriefingDialog;
        state = 5;
        Field(self, kGroupPart) = vtables::kCBriefingDialog_group;
        Field(self, kElementVbPtr + static_cast<std::size_t>(Displacement(self + kElementVbPtr))) =
            vtables::kCBriefingDialog_element;
        const std::int32_t displacement = Displacement(self + kElementVbPtr);
        Field(self, static_cast<std::size_t>(displacement)) = static_cast<std::uint32_t>(displacement - kVtorDispBase);
        FillView(self, kTextView, text);
        FillView(self, kTitleView, title);
        Field(self, kBackButton + kButtonResult) = kBackResult;
        Field(self, kOkButton + kButtonResult) = kOkResult;
        const std::uintptr_t group = self + kGroupPart;
        Call1(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kTextView));
        Call1(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kTitleView));
        Call1(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kBackButton));
        Call1(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kOkButton));
        Call1(S3RE_CALL(kSetDefaultButton, CDialog_SetDefaultButton), self, self + kOkButton);
        Call1(S3RE_CALL(kSetCancelButton, CDialog_SetCancelButton), self, self + kBackButton);
    } __finally {
        if (AbnormalTermination()) {
            Unwind(self, state, builtBase);
        }
    }
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): every callee a recording stub;
// GuiImagePointer writes a value to its result and returns it, ScaleBy4
// fills its rect from its arguments and returns it (the constructors record
// the rect's contents). The element's vbtable either the class's own (most
// derived) or one in the buffer; the four controls' vbptrs ones in the
// buffer (their elements fake objects whose virtual slots record). One case
// in three makes the n-th recorded call throw a game exception
// (Win32::ThrowOutOfMemory, real): the unwind actions are compared through
// the destructor stubs' calls.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;

int g_calls = 0;
int g_throwAt = -1;

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    if (g_calls++ == g_throwAt) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)("x", "y", 1);
    }
    if (call.callee == kGuiImage) {
        *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(raw[0])) = 0x5000u + raw[1];
        return raw[0];
    }
    if (call.callee == kScaleBy4) {
        auto* rect = reinterpret_cast<RECT*>(static_cast<std::uintptr_t>(raw[0]));
        rect->left = static_cast<LONG>(raw[1] * 4);
        rect->top = static_cast<LONG>(raw[2] * 4);
        rect->right = static_cast<LONG>(raw[3] * 4);
        rect->bottom = static_cast<LONG>(raw[4] * 4);
        return raw[0];
    }
    return (call.callee * 2654435761u) ^ call.self;
}

std::uint32_t __fastcall DialogStub(std::uint32_t self, void*, RECT rect, std::uint32_t background,
                                    std::uint32_t mostDerived) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     background, mostDerived};
    return kit::Record(kDialogConstruct, self, values, 6, false);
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
        kit::Put(b, kThis + kElementVbPtr, vbtables::kCBriefingDialog);
    } else {
        kit::VbPtr(b, kThis + kElementVbPtr, static_cast<std::int32_t>(kElement - kElementVbPtr), 2);
    }
    kit::FakeObject(b, kThis + kElement);
    kit::VbPtr(b, kThis + kTextView + kViewVbPtr, 0x40, 3);
    kit::VbPtr(b, kThis + kTitleView + kViewVbPtr, 0x48, 4);
    kit::VbPtr(b, kThis + kOkButton + kViewVbPtr, 0x30, 5);
    kit::VbPtr(b, kThis + kBackButton + kViewVbPtr, 0x38, 6);
}

struct Args {
    std::uint32_t graphics, draw, text, title, most;
    int throwAt;
};
Args Draw(test::Rng& r) {
    Args args{};
    args.graphics = r.Next32();
    args.draw = r.Next32();
    args.text = r.Next32();
    args.title = r.Next32();
    args.most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
    args.throwAt = r.Chance(1, 3) ? static_cast<int>(r.Below(24)) : -1;
    return args;
}

void CompareAll(test::Context& ctx, BriefingConstructFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kElementConstruct, 0>()
        .This<kElementDestroy, 0>()
        .This<kDialogDestroy, 0>()
        .This<kTextViewDestroy, 0>()
        .This<kButtonDestroy, 0>()
        .ThisOut<kGuiImage, 2>()
        .ThisOut<kScaleBy4, 5>()
        .This<kTextViewConstruct, 3>()
        .This<kButtonConstruct, 5>()
        .This<kSetText, 1>()
        .This<kScrollTo, 1>()
        .This<kSetCancelButton, 1>()
        .This<kSetDefaultButton, 1>()
        .This<kGroupAddChild, 1>();
    test::ScopedJump dialog(kDialogConstruct, reinterpret_cast<const void*>(&DialogStub));
    kit::Compare(
        ctx, "CBriefingDialog", cases, Setup,
        [](std::uintptr_t base, test::Rng& r) {
            const Args args = Draw(r);
            g_calls = 0;
            g_throwAt = args.throwAt;
            std::uintptr_t eax = 0;
            const std::uint32_t threw = Catching([&] {
                eax = Original_CBriefingDialog_Construct(base + kThis, nullptr, args.graphics, args.draw, args.text,
                                                         args.title, args.most);
            });
            return threw != 0 ? threw : static_cast<std::uint32_t>(eax);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const Args args = Draw(r);
            g_calls = 0;
            g_throwAt = args.throwAt;
            std::uintptr_t eax = 0;
            const std::uint32_t threw = Catching([&] {
                eax = ours(base + kThis, nullptr, args.graphics, args.draw, args.text, args.title, args.most);
            });
            return threw != 0 ? threw : static_cast<std::uint32_t>(eax);
        },
        0xffffffffu, &Effect);
}

// Wrong: the two button results swapped.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                         std::uint32_t drawThread, std::uint32_t text, std::uint32_t title,
                                         std::uint32_t mostDerived) {
    const std::uintptr_t result =
        CBriefingDialog_Construct(self, edx, graphicsData, drawThread, text, title, mostDerived);
    Field(self, kBackButton + kButtonResult) = kOkResult;
    Field(self, kOkButton + kButtonResult) = kBackResult;
    return result;
}

}  // namespace

S3RE_TEST(BriefingDialog_MatchOriginal) {
    CompareAll(ctx, &CBriefingDialog_Construct, 400);
}

S3RE_TEST(BriefingDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
