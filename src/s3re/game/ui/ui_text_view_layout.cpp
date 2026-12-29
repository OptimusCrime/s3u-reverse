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
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"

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

}  // namespace s3re::game
