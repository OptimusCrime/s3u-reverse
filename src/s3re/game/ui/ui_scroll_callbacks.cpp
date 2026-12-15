// The scroll callbacks of the controls with a scroll bar (Dirk\dialog.cpp,
// wip/dialog-r11): four function starts Ghidra's analysis missed (added to
// re/extra_functions.tsv); the controls' constructors store their addresses
// in the callback objects (CFunctor2 members, see re/ui_classes.md
// "Listener / callback pattern"). All thiscall on the control.
//
// CVScrollBar::OnButtonClicked (0x0041e410): (sender element) ret 4: the
//   up button's element (this+0xb8, behind its vbptr +0xbc; the compiler's
//   null test of the member's address kept) -> ScrollBy(-1) 0x41e290; the
//   down button's (+0x138 / +0x13c) -> ScrollBy(1). EAX: ScrollBy's, or the
//   down button's element when neither matched.
// CListBox::OnScrollBarMoved (0x0041f6b0): (sender, position) ret 8: when
//   the position (+0x410) changes: stored, the listener (+0xb8, a CFunctor2)
//   slot 0 with (this's element or 0 for a null this, position), then
//   Invalidate (the element's slot 7). EAX: Invalidate's; unchanged when the
//   position is the same (its only caller, CFunctor2::Invoke 0x4281a0,
//   returns it to the scroll bar's ScrollBy / SetPosition / SetRange, which
//   call Invalidate right after: nobody reads it).
// CTextView::OnScrollBarMoved (0x00421260): the same with the first line
//   (+0x400) and the listener at +0xb4.
// CListView::OnScrollBarMoved (0x004271e0): (sender, top line) ret 8: top
//   line +0x190 = it, LayoutLines 0x4252c0, LayoutCells 0x4258f0; the
//   listener (+0xbc) slot 0 with (element or 0, top line re-read). EAX: the
//   listener's, or LayoutCells' without a listener.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/list_view_access.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/ui_list_view_lines.cpp
// ui/ui_list_view_setters.cpp

namespace {

using namespace ui::list_view;  // NOLINT: Field, VirtualBase, CallAt, Slot, Thiscall*

S3RE_CODE_CONSTANT std::uintptr_t kScrollBy = S3RE_CODE(0x0041e290, CVScrollBar_ScrollBy);    // CVScrollBar::ScrollBy (ours)
constexpr std::uintptr_t kLayoutLines = 0x004252c0;  // CListView::LayoutLines (ours)
constexpr std::uintptr_t kLayoutCells = 0x004258f0;  // CListView::LayoutCells (ours)

constexpr std::int32_t kUpButton = 0xb8;
constexpr std::int32_t kDownButton = 0x138;
constexpr std::int32_t kButtonVbPtr = 4;  // in a CImageButton
constexpr std::uint32_t kInvalidateSlot = 0x1c;
constexpr std::uint32_t kNotifySlot = 0x00;
constexpr std::int32_t kLineUp = -1;
constexpr std::int32_t kLineDown = 1;

constexpr std::int32_t kListBoxPosition = 0x410;
constexpr std::int32_t kListBoxListener = 0xb8;
constexpr std::int32_t kTextViewFirstLine = 0x400;
constexpr std::int32_t kTextViewListener = 0xb4;

// A member button's element (0 when the member's address is 0, as the
// compiler tests it).
std::uint32_t ButtonElement(std::uintptr_t self, std::int32_t button) {
    const std::uintptr_t member = self + button;
    return member == 0 ? 0 : static_cast<std::uint32_t>(VirtualBase(member, kButtonVbPtr));
}

std::uint32_t ElementOrNull(std::uintptr_t self) {
    return self == 0 ? 0 : static_cast<std::uint32_t>(ElementOf(self));
}

// The listener (a CFunctor2 or none) gets (element, value).
std::uint32_t Notify(std::uintptr_t self, std::int32_t listenerAt, std::uint32_t value, std::uint32_t fallback) {
    const std::uint32_t listener = Field<std::uint32_t>(self, listenerAt);
    if (listener == 0) {
        return fallback;
    }
    return Slot<Thiscall2>(listener, kNotifySlot)(listener, nullptr, ElementOrNull(self), value);
}

std::uint32_t Invalidate(std::uintptr_t self) {
    const std::uintptr_t element = ElementOf(self);
    return Slot<Thiscall0>(element, kInvalidateSlot)(element, nullptr);
}

// The list box's and text view's callback.
std::uint32_t OnScrolled(std::uintptr_t self, std::int32_t valueAt, std::int32_t listenerAt, std::uint32_t value) {
    if (Field<std::uint32_t>(self, valueAt) == value) {
        return 0;  // EAX unchanged in the original (unread, see the header)
    }
    Field<std::uint32_t>(self, valueAt) = value;
    Notify(self, listenerAt, value, 0);
    return Invalidate(self);
}

}  // namespace

// Purpose: The scroll bar's up and down buttons scroll by one line.
std::uint32_t __fastcall CVScrollBar_OnButtonClicked(std::uintptr_t self, void*, std::uint32_t sender) {
    if (sender == ButtonElement(self, kUpButton)) {
        return CallAt(kScrollBy)(self, nullptr, static_cast<std::uint32_t>(kLineUp));
    }
    const std::uint32_t down = ButtonElement(self, kDownButton);
    if (sender == down) {
        return CallAt(kScrollBy)(self, nullptr, static_cast<std::uint32_t>(kLineDown));
    }
    return down;
}

// Purpose: A list box follows its scroll bar: the new first visible item,
// its listener told, redrawn.
std::uint32_t __fastcall CListBox_OnScrollBarMoved(ui::CListBox* self, void*, std::uint32_t, std::uint32_t position) {
    return OnScrolled(reinterpret_cast<std::uintptr_t>(self), kListBoxPosition, kListBoxListener, position);
}

// Purpose: A text view follows its scroll bar: the new first visible line,
// its listener told, redrawn.
std::uint32_t __fastcall CTextView_OnScrollBarMoved(ui::CTextView* self, void*, std::uint32_t, std::uint32_t line) {
    return OnScrolled(reinterpret_cast<std::uintptr_t>(self), kTextViewFirstLine, kTextViewListener, line);
}

// Purpose: A list view follows its scroll bar: the new top line, the lines
// and cells laid out again, its listener told.
std::uint32_t __fastcall CListView_OnScrollBarMoved(ui::CListView* self, void*, std::uint32_t, std::uint32_t top) {
    Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), off::kTopLine) = top;
    self->LayoutLines();
    const std::uint32_t laidOut = self->LayoutCells();
    return Notify(reinterpret_cast<std::uintptr_t>(self), off::kScrollListener, Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), off::kTopLine), laidOut);
}

using ButtonClickedFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t sender);
using ScrolledFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t sender,
                                              std::uint32_t value);

S3RE_HOOK(0x0041e410, CVScrollBar_OnButtonClicked, ButtonClickedFn, Original_CVScrollBar_OnButtonClicked,
          CVScrollBar_OnButtonClicked);
S3RE_HOOK(0x0041f6b0, CListBox_OnScrollBarMoved, decltype(&CListBox_OnScrollBarMoved), Original_CListBox_OnScrollBarMoved,
          CListBox_OnScrollBarMoved);
S3RE_HOOK(0x00421260, CTextView_OnScrollBarMoved, decltype(&CTextView_OnScrollBarMoved), Original_CTextView_OnScrollBarMoved,
          CTextView_OnScrollBarMoved);
S3RE_HOOK(0x004271e0, CListView_OnScrollBarMoved, decltype(&CListView_OnScrollBarMoved), Original_CListView_OnScrollBarMoved,
          CListView_OnScrollBarMoved);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): `this` at kThis, the element and the
// buttons' elements behind vbptrs in the buffer, the listener a fake object
// or none; ScrollBy and the layouts are recording stubs. The sender is one
// of the buttons' elements or something else, the value often the stored
// one. EAX is compared except for the list box's and text view's unchanged
// EAX (masked there: the cases with an equal value compare 0 & 0).
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uint32_t kListenerId = 0xb1000000u;
constexpr std::size_t kListenerVtable = 0x0300;

// A listener's slot 0: thiscall (element, value).
std::uint32_t __fastcall ListenerStub(std::uint32_t self, void*, std::uint32_t element, std::uint32_t value) {
    const std::uint32_t args[2] = {element, value};
    return kit::Record(kListenerId, self, args, 2, false);
}

// The scroll bar's buttons (their vbptrs overlap the other controls' listeners).
void SetUpButtons(test::Rng&, std::uint8_t* b) {
    kit::VbPtr(b, kThis + kUpButton + 4, 0x40, 4);
    kit::VbPtr(b, kThis + kDownButton + 4, 0x40, 5);
}

void SetUp(test::Rng& r, std::uint8_t* b) {
    kit::VbPtr(b, kThis + 4, 0x600, 3);
    kit::Put(b, kListenerVtable, reinterpret_cast<std::uint32_t>(&ListenerStub));
    for (const std::size_t at : {std::size_t{kListBoxListener}, std::size_t{kTextViewListener},
                                 static_cast<std::size_t>(off::kScrollListener)}) {
        if (r.Chance(1, 4)) {
            kit::Put(b, kThis + at, 0);
        } else {
            kit::Link(b, 0x0400 + at, kListenerVtable);
            kit::Link(b, kThis + at, 0x0400 + at);
        }
    }
    const std::uint32_t value = r.Below(4);
    for (const std::size_t at : {std::size_t{kListBoxPosition}, std::size_t{kTextViewFirstLine}}) {
        kit::Put(b, kThis + at, value);
    }
}

struct Members {
    ButtonClickedFn clicked = &CVScrollBar_OnButtonClicked;
    ScrolledFn listBox = reinterpret_cast<ScrolledFn>(&CListBox_OnScrollBarMoved);
    ScrolledFn textView = reinterpret_cast<ScrolledFn>(&CTextView_OnScrollBarMoved);
    ScrolledFn listView = reinterpret_cast<ScrolledFn>(&CListView_OnScrollBarMoved);
};

Members OriginalMembers() {
    Members m;
    m.clicked = Original_CVScrollBar_OnButtonClicked;
    m.listBox = reinterpret_cast<ScrolledFn>(Original_CListBox_OnScrollBarMoved);
    m.textView = reinterpret_cast<ScrolledFn>(Original_CTextView_OnScrollBarMoved);
    m.listView = reinterpret_cast<ScrolledFn>(Original_CListView_OnScrollBarMoved);
    return m;
}

void CompareAll(test::Context& ctx, const Members& ours, const Members& original, int cases) {
    kit::Stubs stubs;
    stubs.This<kScrollBy, 1>().This<kLayoutLines, 0>().This<kLayoutCells, 0>();
    auto clicked = [](ButtonClickedFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            const std::uintptr_t self = base + kThis;
            const std::uint32_t pick = r.Below(3);
            const std::uint32_t sender = pick == 0   ? ButtonElement(self, kUpButton)
                                         : pick == 1 ? ButtonElement(self, kDownButton)
                                                     : r.Next32();
            return fn(self, nullptr, sender);
        };
    };
    kit::Compare(ctx, "CVScrollBar::OnButtonClicked", cases, &SetUpButtons, clicked(original.clicked), clicked(ours.clicked));
    auto scrolled = [](ScrolledFn fn, bool maskEqual, std::int32_t valueAt) {
        return [=](std::uintptr_t base, test::Rng& r) {
            const std::uintptr_t self = base + kThis;
            const std::uint32_t sender = r.Next32(), value = r.Below(4);
            const bool same = Field<std::uint32_t>(self, valueAt) == value;
            const std::uint32_t eax = fn(self, nullptr, sender, value);
            return maskEqual && same ? 0 : eax;
        };
    };
    kit::Compare(ctx, "CListBox::OnScrollBarMoved", cases, &SetUp,
                 scrolled(original.listBox, true, kListBoxPosition), scrolled(ours.listBox, true, kListBoxPosition));
    kit::Compare(ctx, "CTextView::OnScrollBarMoved", cases, &SetUp,
                 scrolled(original.textView, true, kTextViewFirstLine),
                 scrolled(ours.textView, true, kTextViewFirstLine));
    kit::Compare(ctx, "CListView::OnScrollBarMoved", cases, &SetUp, scrolled(original.listView, false, 0),
                 scrolled(ours.listView, false, 0));
}

std::uint32_t __fastcall WrongClicked(std::uintptr_t self, void*, std::uint32_t sender) {
    return CVScrollBar_OnButtonClicked(self, nullptr, sender == ButtonElement(self, kUpButton)
                                                          ? ButtonElement(self, kDownButton)
                                                          : sender);
}
std::uint32_t __fastcall WrongListBox(std::uintptr_t self, void*, std::uint32_t, std::uint32_t position) {
    Field<std::uint32_t>(self, kListBoxPosition) = position;  // always stored, never notifies
    return Invalidate(self);
}
std::uint32_t __fastcall WrongTextView(std::uintptr_t self, void* edx, std::uint32_t sender, std::uint32_t line) {
    return CListBox_OnScrollBarMoved(reinterpret_cast<ui::CListBox*>(self), edx, sender, line);
}
std::uint32_t __fastcall WrongListView(std::uintptr_t self, void*, std::uint32_t, std::uint32_t top) {
    Field<std::uint32_t>(self, off::kTopLine) = top;
    CallAt<Thiscall0>(kLayoutCells)(self, nullptr);
    CallAt<Thiscall0>(kLayoutLines)(self, nullptr);  // the layouts swapped
    return Notify(self, off::kScrollListener, top, 0);
}

}  // namespace

S3RE_TEST(UiScrollCallbacks_MatchOriginal) {
    CompareAll(ctx, Members{}, OriginalMembers(), 2000);
}

S3RE_TEST(UiScrollCallbacks_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 4; ++k) {
        Members wrong;
        switch (k) {
        case 0: wrong.clicked = &WrongClicked; break;
        case 1: wrong.listBox = &WrongListBox; break;
        case 2: wrong.textView = &WrongTextView; break;
        default: wrong.listView = &WrongListView; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, OriginalMembers(), 300);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong callback %d not caught", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
