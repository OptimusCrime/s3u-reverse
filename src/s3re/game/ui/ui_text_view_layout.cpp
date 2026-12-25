// Layout of the text view and clicks on a list box (Dirk\dialog.cpp,
// wip/dialog-r8). All thiscall; layouts in re/ui_classes.md.
//
// CTextView::UpdateLayout (0x00420d90; this = the text view's start, vbptr
//   +4 to the element): with more lines (+0x408) than fit (+0x404; signed)
//   the client rect (+0x3f0) = the element's rect inset by 4 with right -
//   16 and the scroll bar (+0xc0, its element through vbptr +0xc4) shown
//   (CScreenGroup::ShowChild 0x417090 on +0x38 with (1, bar)); otherwise
//   inset by 4 on all sides and the bar hidden (0, bar). (The bar is a
//   member, so its null test is dead.) Then Reflow 0x420eb0, the bar's
//   CVScrollBar::SetRange 0x41e380(first line +0x400, lines, fitting), and
//   Invalidate. The rect is read and the client rect written in the
//   original's order. EAX = Invalidate's.
// CTextView::OnResized (0x00421bb0; slot 29 through a thunk; this = the
//   text view + 0x434): (rect*, size delta) ret 8: whether the view showed
//   its end before (lines - first < fitting, signed); client top = rect top
//   + 2, bottom = rect bottom - 2, fitting = (bottom - top - 1) / line
//   height (+0x40c; signed division); the bar placed at {right - 12, top,
//   right, bottom} of `rect` (SetRect 0x4156e0); its range set; UpdateLayout
//   0x420d90; if it showed its end and (lines - first < 3 or lines >= first
//   + fitting), ScrollTo 0x420d60(max(0, lines - fitting + 4)). EAX = the
//   ScrollTo's, the line count when it doesn't scroll, UpdateLayout's when it
//   didn't show its end.
// CListBox::OnLButtonDown (0x004203f0; slot 12; this = the list box's
//   element part, its fields before it): (message by value) ret 0x14:
//   CControl::OnLButtonDown 0x418380 (this - 0x408) with the message;
//   disabled (byte this - 0x438): AL = 0 over that call's EAX. Otherwise, if
//   the click (x, y: the words at message + 8 / + 10) is inside the item
//   rect (this - 0x48; PtInRect): the selection (this - 0x2c) = (y - item
//   top) / line height (this - 0x50) + first visible (this - 0x34), -1 if
//   not below the item count (this - 0x10, unsigned); the listener (this -
//   0x390) slot 0 with (the element (vbptr this - 0x440), selection);
//   Invalidate; AL = 1 over Invalidate's EAX. Outside: EAX = 0.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/ui_message.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CControl_OnLButtonDown(ui::ElementThis<ui::CControl>* self, void* edx, ui::Message message);  // ui/screen_element.cpp
// ui/screen_element.cpp
// ui/ui_dialog_setters.cpp
// ui/ui_group_members.cpp
// ui/ui_text_reflow.cpp
// ui/ui_text_view_layout.cpp
std::uint32_t __fastcall CTextView_UpdateLayout(ui::CTextView* self, void*);

namespace {

constexpr std::uintptr_t kGroupShowChild = 0x00417090;   // CScreenGroup::ShowChild (ours)
constexpr std::uintptr_t kReflow = 0x00420eb0;           // CTextView::Reflow
constexpr std::uintptr_t kScrollSetRange = 0x0041e380;   // CVScrollBar::SetRange (ours)
constexpr std::uintptr_t kElementSetRect = 0x004156e0;   // CScreenElement::SetRect (ours)
constexpr std::uintptr_t kUpdateLayout = 0x00420d90;     // CTextView::UpdateLayout (ours)
constexpr std::uintptr_t kTextViewScrollTo = 0x00420d60;  // CTextView::ScrollTo (ours)
constexpr std::uintptr_t kControlOnLButtonDown = 0x00418380;  // CControl::OnLButtonDown (ours)

constexpr std::int32_t kClientInset = 4;
constexpr std::int32_t kClientRightWithBar = 16;
constexpr std::int32_t kScrollBarWidth = 12;
constexpr std::int32_t kResizeInset = 2;          // OnResized's client top/bottom inset
constexpr std::int32_t kEndMargin = 3;    // fewer lines below the first than this: scroll to the end
constexpr std::int32_t kEndOvershoot = 4;  // the end scroll leaves this many lines of room

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);

// The message as five words (by value): game/ui/ui_message.h.
using Message = ui::Message;

void SetScrollRange(ui::CTextView* view) {
    view->scroll_bar.SetRange(view->first_line, view->line_count, view->visible_lines);
}

}  // namespace

using UpdateLayoutFn = std::uint32_t(__fastcall*)(ui::CTextView* self, void* edx);

// Purpose: Fits a text view's client area and scroll bar to its rectangle
// (the bar only when the text is longer than the view) and rewraps the text.
std::uint32_t __fastcall CTextView_UpdateLayout(ui::CTextView* self, void*) {
    // (the element is looked up for every field, as in the original)
    const bool showBar = self->line_count > self->visible_lines;
    PixelRect& client = self->client;
    client.left = self->Element()->rect.left + kClientInset;
    client.top = self->Element()->rect.top + kClientInset;
    client.right = self->Element()->rect.right - (showBar ? kClientRightWithBar : kClientInset);
    client.bottom = self->Element()->rect.bottom - kClientInset;
    self->ShowChild(showBar ? 1 : 0, self->scroll_bar.Element());
    self->Reflow();
    SetScrollRange(self);
    return self->Element()->Invalidate();
}

// Purpose: Lays a text view out for its new size; a view that showed the
// end of its text (a chat) keeps showing it.
std::uint32_t __fastcall CTextView_OnResized(ui::ElementThis<ui::CTextView>* self, void*, const PixelRect* rect, const std::int32_t* /*delta*/) {
    auto* const view = ui::ObjectFromElement<ui::CTextView>(self);
    const bool showedEnd = view->line_count - view->first_line < view->visible_lines;
    PixelRect& client = view->client;
    client.top = rect->top + kResizeInset;
    client.bottom = rect->bottom - kResizeInset;
    view->visible_lines = (client.bottom - client.top - 1) / view->line_height;
    const PixelRect bar{rect->right - kScrollBarWidth, rect->top, rect->right, rect->bottom};
    view->scroll_bar.Element()->SetRect(&bar);
    SetScrollRange(view);
    const std::uint32_t laidOut = view->UpdateLayout();
    if (!showedEnd) {
        return laidOut;
    }
    const std::int32_t lines = view->line_count;
    const std::int32_t first = view->first_line;
    if (lines - first >= kEndMargin && lines < view->visible_lines + first) {
        return static_cast<std::uint32_t>(lines);
    }
    const std::int32_t target = lines - view->visible_lines + kEndOvershoot;
    return view->ScrollTo(target < 0 ? 0u : static_cast<std::uint32_t>(target));
}

// Purpose: Selects the list box item that was clicked and tells the listener.
std::uint32_t __fastcall CListBox_OnLButtonDown(ui::ElementThis<ui::CListBox>* self, void*, Message message) {
    auto* const list = ui::ObjectFromElement<ui::CListBox>(self);
    const auto x = static_cast<std::int32_t>(message.x);
    const auto y = static_cast<std::int32_t>(message.y);
    const std::uint32_t handled = list->CControl::OnLButtonDown(message);
    if (list->disabled != 0) {
        return handled & 0xffffff00u;  // xor al, al over the handler's EAX
    }
    if (!PointInside(list->text_rect, PixelPoint{x, y})) {
        return 0;
    }
    std::int32_t& selection = list->selection;
    selection = (y - list->text_rect.top) / static_cast<std::int32_t>(list->line_height) + list->first_visible;
    if (static_cast<std::uint32_t>(selection) >= list->items.length) {
        selection = -1;
    }
    if (list->listener != nullptr) {
        list->listener->Invoke(list->Element(), static_cast<std::uint32_t>(selection));
    }
    return (list->Element()->Invalidate() & 0xffffff00u) | 1;
}

S3RE_HOOK(0x00420d90, CTextView_UpdateLayout, decltype(&CTextView_UpdateLayout), Original_CTextView_UpdateLayout, CTextView_UpdateLayout);
using OnResizedFn = decltype(&CTextView_OnResized);
S3RE_HOOK(0x00421bb0, CTextView_OnResized, OnResizedFn, Original_CTextView_OnResized, CTextView_OnResized);
using OnLButtonDownFn = decltype(&CListBox_OnLButtonDown);
S3RE_HOOK(0x004203f0, CListBox_OnLButtonDown, OnLButtonDownFn, Original_CListBox_OnLButtonDown, CListBox_OnLButtonDown);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h)
// ---------------------------------------------------------------------------

namespace {

namespace off {  // CTextView, from its start
constexpr std::int32_t kScrollBarVbPtr = 0xc4;
constexpr std::int32_t kFirstLine = 0x400;
constexpr std::int32_t kFitting = 0x404;
constexpr std::int32_t kLines = 0x408;
constexpr std::int32_t kLineHeight = 0x40c;
constexpr std::int32_t kFromResized = -0x434;  // OnResized's this -> the text view
}  // namespace off

namespace lb {  // CListBox, from its element part
constexpr std::int32_t kDisabled = -0x438;
constexpr std::int32_t kVbPtr = -0x440;
constexpr std::int32_t kListener = -0x390;
constexpr std::int32_t kLineHeight = -0x50;
constexpr std::int32_t kItemRect = -0x48;
constexpr std::int32_t kFirstVisible = -0x34;
constexpr std::int32_t kItemCount = -0x10;
}  // namespace lb

namespace kit = ui::kit;
using kit::kThis;

std::int32_t Small(test::Rng& r) {
    return r.Chance(1, 10) ? static_cast<std::int32_t>(r.Next32() >> 1) : r.Range(-3, 14);
}

// The text view (`this` - kFromResized for OnResized): element and bar
// behind their vbptrs, small counts, a line height 1..16 (or negative).
void TextView(test::Rng& r, std::uint8_t* b, std::size_t view) {
    const std::size_t element = kit::VbPtr(b, view + 4, 0x600, 0);
    kit::VbPtr(b, view + off::kScrollBarVbPtr, 0x700, 1);
    for (int k = 0; k < 4; ++k) {
        kit::Put(b, element + 8 + 4 * k, static_cast<std::uint32_t>(r.Range(-20, 300)));
    }
    for (std::int32_t field : {off::kFirstLine, off::kFitting, off::kLines}) {
        kit::Put(b, view + field, static_cast<std::uint32_t>(Small(r)));
    }
    kit::Put(b, view + off::kLineHeight, static_cast<std::uint32_t>(r.Chance(1, 8) ? -r.Range(1, 9) : r.Range(1, 16)));
}

constexpr std::size_t kResizedView = kThis - 0x434 + 0x400;  // the view for OnResized; `this` = view + 0x434

struct Members {
    UpdateLayoutFn update = &CTextView_UpdateLayout;
    OnResizedFn resized = &CTextView_OnResized;
    OnLButtonDownFn click = &CListBox_OnLButtonDown;
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kGroupShowChild, 2>()
        .This<kReflow, 0>()
        .This<kScrollSetRange, 3>()
        .This<kElementSetRect, 1>()
        .This<kUpdateLayout, 0>()
        .This<kTextViewScrollTo, 1>()
        .This<kControlOnLButtonDown, 5>();
    kit::Compare(
        ctx, "UpdateLayout", cases, [](test::Rng& r, std::uint8_t* b) { TextView(r, b, kThis); },
        [](std::uintptr_t base, test::Rng&) { return Original_CTextView_UpdateLayout(reinterpret_cast<ui::CTextView*>(base + kThis), nullptr); },
        [&](std::uintptr_t base, test::Rng&) { return ours.update(reinterpret_cast<ui::CTextView*>(base + kThis), nullptr); });
    // OnResized: `this` = kResizedView + 0x434; the rect in the buffer.
    auto resized = [](OnResizedFn fn) {
        return [fn](std::uintptr_t base, test::Rng&) {
            return fn(reinterpret_cast<ui::ElementThis<ui::CTextView>*>(base + kResizedView + 0x434), nullptr, reinterpret_cast<const PixelRect*>(base + 0x80), nullptr);
        };
    };
    kit::Compare(
        ctx, "TextViewOnResized", cases,
        [](test::Rng& r, std::uint8_t* b) {
            TextView(r, b, kResizedView);
            for (int k = 0; k < 4; ++k) {
                kit::Put(b, 0x80 + 4 * k, static_cast<std::uint32_t>(r.Range(-20, 200)));
            }
        },
        resized(Original_CTextView_OnResized), resized(ours.resized));
    // OnLButtonDown: the item rect and counts small; the listener none or a
    // fake object; the click near the rect.
    auto click = [](OnLButtonDownFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            Message m{};
            for (auto& w : ui::MessageWords(m)) {
                w = r.Next32();
            }
            ui::MessageWords(m)[2] = static_cast<std::uint32_t>(r.Range(-5, 120)) & 0xffff;
            ui::MessageWords(m)[2] |= (static_cast<std::uint32_t>(r.Range(-5, 120)) & 0xffff) << 16;
            return fn(reinterpret_cast<ui::ElementThis<ui::CListBox>*>(base + kThis), nullptr, m);
        };
    };
    kit::Compare(
        ctx, "ListBoxOnLButtonDown", cases,
        [](test::Rng& r, std::uint8_t* b) {
            kit::VbPtr(b, kThis + lb::kVbPtr, 0x500, 0);
            b[kThis + lb::kDisabled] = static_cast<std::uint8_t>(r.Chance(1, 4) ? 1 : 0);
            const std::int32_t rect[4] = {r.Range(-5, 20), r.Range(-5, 20), r.Range(20, 120), r.Range(20, 120)};
            std::memcpy(b + kThis + lb::kItemRect, rect, sizeof(rect));
            kit::Put(b, kThis + lb::kLineHeight, static_cast<std::uint32_t>(r.Chance(1, 8) ? -r.Range(1, 9) : r.Range(1, 16)));
            kit::Put(b, kThis + lb::kFirstVisible, static_cast<std::uint32_t>(r.Range(-3, 10)));
            kit::Put(b, kThis + lb::kItemCount, r.Below(20));
            if (r.Chance(1, 3)) {
                kit::Put(b, kThis + lb::kListener, 0);
            } else {
                kit::Link(b, kThis + lb::kListener, 0x2400);
            }
            // The listener (0x2400): its vtable (0x2500) has a 2-argument
            // recording stub (the fake vtable's slot 11) in slot 0.
            std::uint32_t twoArgs = 0;
            std::memcpy(&twoArgs, b + kit::kVtable + 4 * 11, 4);
            kit::Link(b, 0x2400, 0x2500);
            kit::Put(b, 0x2500, twoArgs);
        },
        click(Original_CListBox_OnLButtonDown), click(ours.click));
}

std::uint32_t __fastcall WrongUpdate(ui::CTextView* self, void* edx) {
    const std::uint32_t result = CTextView_UpdateLayout(self, edx);
    self->client.bottom += 1;
    return result;
}
std::uint32_t __fastcall WrongResized(ui::ElementThis<ui::CTextView>* self, void* edx, const PixelRect* rect, const std::int32_t* delta) {
    PixelRect shifted = *rect;
    shifted.bottom += 1;  // one more pixel: the fitting count differs now and then
    return CTextView_OnResized(self, edx, &shifted, delta);
}
std::uint32_t __fastcall WrongClick(ui::ElementThis<ui::CListBox>* self, void* edx, Message message) {
    ui::MessageWords(message)[2] += 0x10000;  // one pixel lower
    return CListBox_OnLButtonDown(self, edx, message);
}

}  // namespace

S3RE_TEST(UiTextViewLayout_MatchOriginal) {
    CompareAll(ctx, Members{}, 800);
}

S3RE_TEST(UiTextViewLayout_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 3; ++k) {
        Members wrong;
        if (k == 0) {
            wrong.update = &WrongUpdate;
        } else if (k == 1) {
            wrong.resized = &WrongResized;
        } else {
            wrong.click = &WrongClick;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 300);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
