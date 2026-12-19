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
#include "game/ui/dialog_destruction.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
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

namespace {

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

constexpr std::uintptr_t kScreenGroupDestroy = 0x00416da0;    // CScreenGroup::~CScreenGroup (ours)
constexpr std::uintptr_t kControlDestroy = 0x004180a0;        // CControl::~CControl (ours)
constexpr std::uintptr_t kButtonDestroy = 0x0041a900;         // CButton::~CButton (ours)
constexpr std::uintptr_t kElementDestroy = 0x004156b0;        // CScreenElement::~CScreenElement (ours)
constexpr std::uintptr_t kNoOp = 0x0059f200;                  // the containers' exception hook (`ret`)
constexpr std::uintptr_t kClearAndDestroy = 0x0060b560;       // WCIsvSListBase::clearAndDestroy (ours)
constexpr std::uintptr_t kIsvListDestroy = 0x0060b5a0;        // WCIsvListBase::~WCIsvListBase (ours)

template <typename F>
std::uint32_t Call0(F function, std::uintptr_t self) {
    return reinterpret_cast<Thiscall0>(function)(self, nullptr);
}

// ~CVScrollBar's body (0x41f02e..0x41f0cc).
void DestroyScrollBar(CVScrollBar* bar) {
    for (std::size_t k = std::size(bar->buttons); k-- > 0;) {
        DestroyButton(bar->buttons[k].button);
    }
    DestroyGroupAndControl(bar);
}

}  // namespace

using DestroyFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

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

// Purpose: Destructor of a control that contains other elements (buttons
// of a scroll bar, a list's rows...).
void __fastcall CGroupControl_Destroy(ui::ElementThis<ui::CGroupControl>* self, void* /*edx*/) {
    DestroyGroupAndControl(ObjectFromElement<CGroupControl>(self));
}

// Purpose: Destructor of a dialog window of the menus.
void __fastcall CDialog_Destroy(ui::ElementThis<ui::CDialog>* self, void* /*edx*/) {
    DestroyGroupAndControl(ObjectFromElement<CDialog>(self));
}

// Purpose: Destructor of a whole menu screen: its queued messages, then the
// container.
void __fastcall CScreen_Destroy(ui::ElementThis<ui::CScreen>* self, void* /*edx*/) {
    auto* const screen = ObjectFromElement<CScreen>(self);
    watcom::IsvSList& messages = screen->messages;
    const auto list = reinterpret_cast<std::uintptr_t>(&messages);
    messages.vtable = vtables::kWCValListBase_MsgConsole;
    if (messages.last != nullptr) {
        watcom::ErrorHook(&messages);
        reinterpret_cast<watcom::IsvSList*>(list)->ClearAndDestroy();
    }
    messages.vtable = vtables::kWCIsvSListBase_MsgConsole;
    reinterpret_cast<watcom::IsvSList*>(list)->Destroy();
    screen->CScreenGroup::Destroy();
}

// Purpose: Destructor of a scroll bar: its four buttons, then the control.
void __fastcall CVScrollBar_Destroy(ui::ElementThis<CVScrollBar>* self, void* /*edx*/) {
    DestroyScrollBar(ObjectFromElement<CVScrollBar>(self));
}

// Purpose: Destructor of a progress bar: its number label, then the control.
void __fastcall CProgressBar_Destroy(ui::ElementThis<ui::CProgressBar>* self, void* /*edx*/) {
    auto* const bar = ObjectFromElement<CProgressBar>(self);
    DestroyText(bar->text);
    DestroyGroupAndControl(bar);
}

// Purpose: Destructor of a number spinner: its two buttons and its label,
// then the control.
void __fastcall CUpDown_Destroy(ui::ElementThis<CUpDown>* self, void* /*edx*/) {
    auto* const spinner = ObjectFromElement<CUpDown>(self);
    DestroyButton(spinner->down);
    DestroyButton(spinner->up);
    DestroyText(spinner->text);
    DestroyGroupAndControl(spinner);
}

// Purpose: Destructor of a multi-line text view: its text, its scroll bar,
// then the control.
void __fastcall CTextView_Destroy(ui::ElementThis<ui::CTextView>* self, void* /*edx*/) {
    auto* const view = ObjectFromElement<CTextView>(self);
    view->text.Destroy();
    DestroyScrollBar(&view->scroll_bar);
    view->scroll_bar.own_element.Destroy();
    DestroyGroupAndControl(view);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// One random 0x800-byte buffer, `this` 0x600 bytes in, set up alike for
// both versions; the strings the destructors release (none, own, shared
// with an outside string, frozen) are rebuilt before each run. The
// destructors they call are CalleeStubs (recorded with ECX relative to the
// buffer, EAX fixed by the call). Compared: EAX, the calls, the buffer and
// the outside strings' count bytes and texts.

namespace {

constexpr std::size_t kBytes = 0x800;
constexpr std::size_t kThis = 0x600;

// A string member relative to the "this" of its class's destructor.
template <typename Control>
std::ptrdiff_t StringAt(std::size_t offset) {
    return static_cast<std::ptrdiff_t>(offset) - static_cast<std::ptrdiff_t>(sizeof(Control) + sizeof(std::int32_t));
}

struct Case {
    const char* name;
    DestroyFn original;
    DestroyFn ours;
    std::ptrdiff_t strings[2];  // string members relative to this (0 = none)
};

std::uint8_t g_buffer[kBytes];

std::uint32_t Fixed(CGameData*, std::uint32_t self, const std::uint32_t*) {
    return (self * 5) ^ 0xd0000000u;
}

bool CompareDestructor(test::Context& ctx, const Case& c, int cases) {
    static std::uint8_t afterOriginal[kBytes];
    for (int i = 0; i < cases; ++i) {
        const std::uint64_t seed = ctx.rng().Next64();
        std::uint32_t eax[2] = {};
        std::vector<test::StubCall> calls[2];
        msvc6::String outside[2][2] = {};
        {
            test::CalleeStubs stubs;
            stubs.Install<0, kScreenGroupDestroy>(&Fixed);
            stubs.Install<0, kControlDestroy>(&Fixed);
            stubs.Install<0, kElementDestroy>(&Fixed);
            stubs.Install<0, kButtonDestroy>(&Fixed);
            stubs.Install<0, kClearAndDestroy>(&Fixed);
            stubs.Install<0, kIsvListDestroy>(&Fixed);
            stubs.Install<0, kNoOp>(&Fixed);
            stubs.SetWorld(reinterpret_cast<CGameData*>(g_buffer));
            for (int side = 0; side < 2; ++side) {
                test::Rng rng(seed);
                rng.Fill(g_buffer, kBytes);
                for (int s = 0; s < 2; ++s) {
                    if (c.strings[s] == 0) {
                        continue;
                    }
                    auto* member = reinterpret_cast<msvc6::String*>(g_buffer + kThis + c.strings[s]);
                    msvc6::detail::Clear(member);
                    const int kind = static_cast<int>(rng.Below(4));  // 0 none, 1 own, 2 shared, 3 frozen
                    char text[24];
                    const std::uint32_t length = rng.Below(sizeof(text));
                    for (std::uint32_t k = 0; k < length; ++k) {
                        text[k] = static_cast<char>(1 + rng.Below(255));
                    }
                    if (kind != 0) {
                        msvc6::String_AssignChars(member, nullptr, text, length);
                    }
                    if (kind == 2 && member->ptr != nullptr) {
                        msvc6::String_AssignSubstr(&outside[side][s], nullptr, member, 0, 0xFFFFFFFFu);
                    }
                    if (kind == 3) {
                        msvc6::String_Freeze(member, nullptr);
                    }
                }
                const auto self = reinterpret_cast<std::uintptr_t>(g_buffer + kThis);
                eax[side] = side == 0 ? c.original(self, nullptr) : c.ours(self, nullptr);
                calls[side] = stubs.Take();
                if (side == 0) {
                    std::memcpy(afterOriginal, g_buffer, kBytes);
                }
            }
        }
        bool same = S3RE_EXPECT_EQ(eax[0], eax[1]) && S3RE_EXPECT(calls[0] == calls[1]) &&
                    S3RE_EXPECT_MEM_EQ(afterOriginal, g_buffer, kBytes);
        for (int s = 0; s < 2; ++s) {
            const msvc6::String& a = outside[0][s];
            const msvc6::String& b = outside[1][s];
            same = same && S3RE_EXPECT_EQ(a.ptr == nullptr, b.ptr == nullptr);
            if (same && a.ptr != nullptr) {
                same = S3RE_EXPECT_EQ(static_cast<std::uint8_t>(a.ptr[-1]), static_cast<std::uint8_t>(b.ptr[-1])) &&
                       S3RE_EXPECT_MEM_EQ(a.ptr, b.ptr, a.len + 1);
            }
            msvc6::String_Destroy(&outside[0][s], nullptr);
            msvc6::String_Destroy(&outside[1][s], nullptr);
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  %s case %d", c.name, i);
            return false;
        }
    }
    return true;
}

struct Members {
    DestroyFn groupControl = test::AnyFunction(&CGroupControl_Destroy);
    DestroyFn dialog = test::AnyFunction(&CDialog_Destroy);
    DestroyFn screen = test::AnyFunction(&CScreen_Destroy);
    DestroyFn scrollBar = test::AnyFunction(&CVScrollBar_Destroy);
    DestroyFn progressBar = test::AnyFunction(&CProgressBar_Destroy);
    DestroyFn upDown = test::AnyFunction(&CUpDown_Destroy);
    DestroyFn textView = test::AnyFunction(&CTextView_Destroy);
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    const Case all[] = {
        {"~CGroupControl", test::AnyFunction(Original_CGroupControl_Destroy), ours.groupControl, {0, 0}},
        {"~CDialog", test::AnyFunction(Original_CDialog_Destroy), ours.dialog, {0, 0}},
        {"~CScreen", test::AnyFunction(Original_CScreen_Destroy), ours.screen, {0, 0}},
        {"~CVScrollBar", test::AnyFunction(Original_CVScrollBar_Destroy), ours.scrollBar, {0, 0}},
        {"~CProgressBar", test::AnyFunction(Original_CProgressBar_Destroy), ours.progressBar, {StringAt<CProgressBar>(offsetof(CProgressBar, text) + offsetof(CStaticText, text)), 0}},
        {"~CUpDown", test::AnyFunction(Original_CUpDown_Destroy), ours.upDown, {StringAt<CUpDown>(offsetof(CUpDown, text) + offsetof(CStaticText, text)), 0}},
        {"~CTextView", test::AnyFunction(Original_CTextView_Destroy), ours.textView, {StringAt<CTextView>(offsetof(CTextView, text)), 0}},
    };
    for (const Case& c : all) {
        CompareDestructor(ctx, c, cases);
    }
}

// Wrong: the scroll bar's buttons destroyed in the opposite order.
std::uint32_t __fastcall WrongScrollBarDestroy(ui::ElementThis<CVScrollBar>* self, void*) {
    auto* const bar = ObjectFromElement<CVScrollBar>(self);
    for (CVScrollBar::Button& entry : bar->buttons) {
        DestroyButton(entry.button);
    }
    DestroyGroupAndControl(bar);
    return 0;
}

// Wrong: the label's text released without the split (forgotten).
std::uint32_t __fastcall WrongProgressBarDestroy(ui::ElementThis<CProgressBar>* self, void*) {
    auto* const bar = ObjectFromElement<CProgressBar>(self);
    msvc6::detail::Clear(&bar->text.text);
    bar->text.CScreenElement::Destroy();
    DestroyGroupAndControl(bar);
    return 0;
}

}  // namespace

S3RE_TEST(UiControlDestructors_MatchOriginal) {
    CompareAll(ctx, Members{}, 1000);
}

S3RE_TEST(UiControlDestructors_ComparisonDetectsWrongImplementation) {
    Members wrong;
    wrong.scrollBar = test::AnyFunction(&WrongScrollBarDestroy);
    wrong.progressBar = test::AnyFunction(&WrongProgressBarDestroy);
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, wrong, 200);
    S3RE_EXPECT(probe.failures() >= 2);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
