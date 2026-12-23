// Destructors of the grouped controls (Dirk\dialog.cpp), now that
// CScreenGroup::~CScreenGroup (ui_group_members.cpp) is ours. They are the
// compiler's chains of member and base destructors; "this" is the address
// the virtual base's thunks pass (the fields are relative to it).
//
// The CGroupControl part (CControl at -0xb8, CScreenGroup's element at
// "this") ends every chain: ~CScreenGroup 0x416da0(this; 0x80 for an object
// at address 0xb8, the compiler's null check of the base pointer), then
// ~CControl 0x4180a0(this - 0x7c). EAX = ~CControl's.
//
// CGroupControl::~CGroupControl (0x0041e210): the CGroupControl part.
// CDialog::~CDialog (0x0042a0a0): the CGroupControl part at this - 0xc.
// CScreen::~CScreen (0x0042a750): its message list (this-0x1c,
//   WCValListBase<MsgConsole> 0x656a4c -> WCIsvSListBase<MsgConsole>
//   0x656a40: with entries (+8) the exception hook NoOp 0x59f200 and
//   clearAndDestroy 0x60b560, then ~WCIsvListBase 0x60b5a0), then
//   ~CScreenGroup(this - 0x18). EAX = its.
// CVScrollBar::~CVScrollBar (0x0041f010): its four buttons (elements at
//   this-0x5c, -0xdc, -0x15c, -0x1dc: ~CButton 0x41a900 on element-0x10,
//   then ~CScreenElement 0x4156b0 on the element), then the CGroupControl
//   part at this-0x23c.
// CProgressBar::~CProgressBar (0x00429c70): its CStaticText (this-0x58:
//   the text's ~string inlined, then ~CScreenElement), then the
//   CGroupControl part at this-0x54.
// CUpDown::~CUpDown (0x0042b100): the up and down buttons (elements at
//   this-0x48, this-0xc8), the CStaticText at this-0x16c (~string,
//   ~CScreenElement), then the CGroupControl part at this-0x16c.
// CTextView::~CTextView (0x0042a380): its text (std::string at this-0x24,
//   ~string inlined), its scroll bar (~CVScrollBar inlined with this-0x80,
//   followed by ~CScreenElement on this-0x80), then the CGroupControl part
//   at this-0x37c.
// The inlined ~string is the one of 0x401b60 (split, erase, release).

#include "watcom/isv_slist.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/ui/built_control_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "watcom/slist_test_stubs.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <vector>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
struct IsvSList;
// watcom/isv_slist.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/framework_small.cpp
std::uint32_t __fastcall WCIsvListBase_Destroy(s3re::watcom::IsvSList* self, void*);

using namespace ui;

void __fastcall CGroupControl_Destroy(ui::ElementThis<ui::CGroupControl>* self, void* edx);
void __fastcall CDialog_Destroy(ui::ElementThis<ui::CDialog>* self, void* edx);
void __fastcall CScreen_Destroy(ui::ElementThis<ui::CScreen>* self, void* edx);
void __fastcall CVScrollBar_Destroy(ui::ElementThis<CVScrollBar>* self, void* edx);
void __fastcall CProgressBar_Destroy(ui::ElementThis<ui::CProgressBar>* self, void* edx);
void __fastcall CUpDown_Destroy(ui::ElementThis<CUpDown>* self, void* edx);
void __fastcall CTextView_Destroy(ui::ElementThis<ui::CTextView>* self, void* edx);

S3RE_HOOK(0x0041e210, CGroupControl_Destroy, decltype(&CGroupControl_Destroy), Original_CGroupControl_Destroy, CGroupControl_Destroy);
S3RE_HOOK(0x0042a0a0, CDialog_Destroy, decltype(&CDialog_Destroy), Original_CDialog_Destroy, CDialog_Destroy);
S3RE_HOOK(0x0042a750, CScreen_Destroy, decltype(&CScreen_Destroy), Original_CScreen_Destroy, CScreen_Destroy);
S3RE_HOOK(0x0041f010, CVScrollBar_Destroy, decltype(&CVScrollBar_Destroy), Original_CVScrollBar_Destroy, CVScrollBar_Destroy);
S3RE_HOOK(0x00429c70, CProgressBar_Destroy, decltype(&CProgressBar_Destroy), Original_CProgressBar_Destroy, CProgressBar_Destroy);
S3RE_HOOK(0x0042b100, CUpDown_Destroy, decltype(&CUpDown_Destroy), Original_CUpDown_Destroy, CUpDown_Destroy);
S3RE_HOOK(0x0042a380, CTextView_Destroy, decltype(&CTextView_Destroy), Original_CTextView_Destroy, CTextView_Destroy);

// The group part, then the control part, by their destructors.
ui::CGroupControl::~CGroupControl() noexcept(false) {
    S3RE_PART_FUNCTION("@CGroupControl_DestroyPart@4");
}

extern "C" void __fastcall CGroupControl_DestroyPart(ui::ElementThis<ui::CGroupControl>* self) noexcept(false);

// Purpose: Destructor of a control that contains other elements (buttons
// of a scroll bar, a list's rows...).
void __fastcall CGroupControl_Destroy(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/) {
    CGroupControl_DestroyPart(self);
}

// The control, by its destructor.
ui::CDialog::~CDialog() noexcept(false) {
    S3RE_PART_FUNCTION("@CDialog_DestroyPart@4");
}

extern "C" void __fastcall CDialog_DestroyPart(ui::ElementThis<ui::CDialog>* self) noexcept(false);

// Purpose: Destructor of a dialog window of the menus.
void __fastcall CDialog_Destroy(ui::ElementThis<ui::CDialog>* self, void* /*edx*/) {
    CDialog_DestroyPart(self);
}

// The queued messages; then the container, by its destructor.
ui::CScreen::~CScreen() noexcept(false) {
    S3RE_PART_FUNCTION("@CScreen_DestroyPart@4");
    watcom::DestroyInPlace(messages.get());
}

extern "C" void __fastcall CScreen_DestroyPart(ui::ElementThis<ui::CScreen>* self) noexcept(false);

// Purpose: Destructor of a whole menu screen: its queued messages, then the
// container.
void __fastcall CScreen_Destroy(ui::ElementThis<ui::CScreen>* self, void* /*edx*/) {
    CScreen_DestroyPart(self);
}

// The members (the buttons from the last to the first), then the control, by
// their destructors.
CVScrollBar::~CVScrollBar() noexcept(false) {
    S3RE_PART_FUNCTION("@CVScrollBar_DestroyPart@4");
}
ui::CProgressBar::~CProgressBar() noexcept(false) {
    S3RE_PART_FUNCTION("@CProgressBar_DestroyPart@4");
}
CUpDown::~CUpDown() noexcept(false) {
    S3RE_PART_FUNCTION("@CUpDown_DestroyPart@4");
}

ui::CTextView::~CTextView() noexcept(false) {
    S3RE_PART_FUNCTION("@CTextView_DestroyPart@4");
    text.Destroy();
}

extern "C" void __fastcall CTextView_DestroyPart(ui::ElementThis<ui::CTextView>* self) noexcept(false);
extern "C" void __fastcall CVScrollBar_DestroyPart(ui::ElementThis<CVScrollBar>* self) noexcept(false);
extern "C" void __fastcall CProgressBar_DestroyPart(ui::ElementThis<ui::CProgressBar>* self) noexcept(false);
extern "C" void __fastcall CUpDown_DestroyPart(ui::ElementThis<CUpDown>* self) noexcept(false);

// Purpose: Destructor of a scroll bar: its four buttons, then the control.
void __fastcall CVScrollBar_Destroy(ui::ElementThis<CVScrollBar>* self, void* /*edx*/) {
    CVScrollBar_DestroyPart(self);
}

// Purpose: Destructor of a progress bar: its number label, then the control.
void __fastcall CProgressBar_Destroy(ui::ElementThis<ui::CProgressBar>* self, void* /*edx*/) {
    CProgressBar_DestroyPart(self);
}

// Purpose: Destructor of a number spinner: its two buttons and its label,
// then the control.
void __fastcall CUpDown_Destroy(ui::ElementThis<CUpDown>* self, void* /*edx*/) {
    CUpDown_DestroyPart(self);
}

// Purpose: Destructor of a multi-line text view: its text, its scroll bar,
// then the control.
void __fastcall CTextView_Destroy(ui::ElementThis<ui::CTextView>* self, void* /*edx*/) {
    CTextView_DestroyPart(self);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// (~CGroupControl and ~CScreen are tested with ~CScreenGroup:
// ui_group_members.cpp.)

namespace {

// The destructors of real C++ classes: the control built for real
// (built_control_test_kit.h), its bases and members destroyed for real.
struct BuiltMembers {
    decltype(&CVScrollBar_Destroy) scrollBar = &CVScrollBar_Destroy;
    decltype(&CProgressBar_Destroy) progressBar = &CProgressBar_Destroy;
    decltype(&CUpDown_Destroy) upDown = &CUpDown_Destroy;
    decltype(&CTextView_Destroy) textView = &CTextView_Destroy;
    decltype(&CDialog_Destroy) dialog = &CDialog_Destroy;
};

template <typename Control, typename Build>
void CompareBuilt(test::Context& ctx, const char* name, void(__fastcall* original)(ui::ElementThis<Control>*, void*),
                  void(__fastcall* ours)(ui::ElementThis<Control>*, void*), int cases, Build build) {
    auto destroy = [](void(__fastcall* fn)(ui::ElementThis<Control>*, void*)) {
        return [fn](std::uintptr_t base, test::Rng&) {
            fn(ui::ElementPlace(reinterpret_cast<Control*>(base + kit::kThis)), nullptr);
        };
    };
    kit::Compare(
        ctx, name, cases,
        [&](test::Rng& r, std::uint8_t* b) {
            const RECT* const place = kit::StartBuilding(r, b);
            build(r, b, reinterpret_cast<Control*>(b + kit::kThis), place);
        },
        destroy(original), destroy(ours));
}

void CompareAllBuilt(test::Context& ctx, const BuiltMembers& ours, int cases) {
    const kit::BuiltControls built;
    CompareBuilt<CVScrollBar>(ctx, "~CVScrollBar", Original_CVScrollBar_Destroy, ours.scrollBar, cases,
                              [](test::Rng& r, std::uint8_t* b, CVScrollBar* bar, const RECT* place) {
                                  kit::MakeScrollBar(r, b, *bar, place, 0);
                              });
    CompareBuilt<CProgressBar>(ctx, "~CProgressBar", Original_CProgressBar_Destroy, ours.progressBar, cases,
                               [](test::Rng& r, std::uint8_t* b, CProgressBar* bar, const RECT* place) {
                                   bar->Construct(place, 1);
                                   bar->text.text.allocator = 0;  // the low byte of a stack address
                                   kit::MakeTooltip(r, b, *bar, 0);
                                   kit::MakeString(r, b, bar->text.text, 1);
                               });
    CompareBuilt<CUpDown>(ctx, "~CUpDown", Original_CUpDown_Destroy, ours.upDown, cases,
                          [](test::Rng& r, std::uint8_t* b, CUpDown* spinner, const RECT* place) {
                              spinner->Construct(place, 0, r.Below(100), 1);
                              spinner->text.text.allocator = 0;
                              kit::MakeTooltip(r, b, *spinner, 0);
                              kit::MakeTooltip(r, b, spinner->up, 1);
                              kit::MakeTooltip(r, b, spinner->down, 2);
                              kit::MakeString(r, b, spinner->text.text, 3);
                          });
    CompareBuilt<CTextView>(ctx, "~CTextView", Original_CTextView_Destroy, ours.textView, cases,
                            [](test::Rng& r, std::uint8_t* b, CTextView* view, const RECT* place) {
                                kit::BuildBases(view, place, vbtables::kCTextView, vbtables::kCTextView_group);
                                kit::MakeTooltip(r, b, *view, 0);
                                kit::MakeScrollBar(r, b, view->scroll_bar, place, 1);
                                kit::MakeString(r, b, view->text, 6);
                            });
    CompareBuilt<CDialog>(ctx, "~CDialog", Original_CDialog_Destroy, ours.dialog, cases,
                          [](test::Rng& r, std::uint8_t* b, CDialog* dialog, const RECT* place) {
                              dialog->Construct(*place, gfx::GfxDword{test::AnyPointer(std::uintptr_t{r.Next32()})}, 1);
                              kit::MakeTooltip(r, b, *dialog, 0);
                          });
}

// Wrong: the first button's tooltip forgotten.
void __fastcall WrongScrollBarDestroy(ui::ElementThis<CVScrollBar>* self, void* edx) {
    ObjectFromElement<CVScrollBar>(self)->buttons[0].button.tooltip = nullptr;
    CVScrollBar_Destroy(self, edx);
}

// Wrong: the label's text not released.
void __fastcall WrongProgressBarDestroy(ui::ElementThis<CProgressBar>* self, void* edx) {
    msvc6::detail::Clear(&ObjectFromElement<CProgressBar>(self)->text.text);
    CProgressBar_Destroy(self, edx);
}

// Wrong: the label's text released too early.
void __fastcall WrongUpDownDestroy(ui::ElementThis<CUpDown>* self, void* edx) {
    ObjectFromElement<CUpDown>(self)->text.text.Destroy();
    CUpDown_Destroy(self, edx);
}

// Wrong: the text view's text forgotten.
void __fastcall WrongTextViewDestroy(ui::ElementThis<CTextView>* self, void* edx) {
    msvc6::detail::Clear(&ObjectFromElement<CTextView>(self)->text);
    CTextView_Destroy(self, edx);
}

// Wrong: a dialog's control part forgotten.
void __fastcall WrongDialogDestroy(ui::ElementThis<CDialog>* self, void*) {
    auto* const group = static_cast<CScreenGroup*>(ObjectFromElement<CDialog>(self));
    S3RE_CALL(0x00416da0, CScreenGroup_Destroy)(ui::ElementPlace(group), nullptr);
}

}  // namespace

S3RE_TEST(UiControlDestructors_MatchOriginal) {
    CompareAllBuilt(ctx, BuiltMembers{}, 500);
}

S3RE_TEST(UiControlDestructors_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 5; ++k) {
        BuiltMembers wrongBuilt;
        if (k == 0) {
            wrongBuilt.scrollBar = &WrongScrollBarDestroy;
        } else if (k == 1) {
            wrongBuilt.progressBar = &WrongProgressBarDestroy;
        } else if (k == 2) {
            wrongBuilt.upDown = &WrongUpDownDestroy;
        } else if (k == 3) {
            wrongBuilt.textView = &WrongTextViewDestroy;
        } else {
            wrongBuilt.dialog = &WrongDialogDestroy;
        }
        test::Context builtProbe(ctx.name(), 2, /*quiet=*/true);
        CompareAllBuilt(builtProbe, wrongBuilt, 200);
        S3RE_EXPECT(builtProbe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
