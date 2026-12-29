// The scroll callbacks of the controls with a scroll bar (Dirk\dialog.cpp,
// wip/dialog-r11): four function starts Ghidra's analysis missed (added to
// re/extra_functions.tsv); the controls' constructors store their addresses
// in the callback objects (CFunctor2 members, see re/ui_classes.md
// "Listener / callback pattern"). All thiscall on the control.
//
// CVScrollBar::OnButtonClicked (0x0041e410): (sender element) ret 4: the
//   up button's element (this+0xb8, behind its vbptr +0xbc; the compiler's
//   null test of the member's address kept) -> ScrollBy(-1) 0x41e290; the
//   down button's (+0x138 / +0x13c) -> ScrollBy(1). No result: the buttons'
//   click functor is the only caller, and CButton::Click 0x41a9e5 writes
//   EAX before it reads it.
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
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Our replacements called here.
// ui/ui_list_view_lines.cpp
// ui/ui_list_view_setters.cpp

namespace {

using namespace ui::list_view;  // NOLINT: Field, VirtualBase, CallAt, Slot, Thiscall*

constexpr std::int32_t kLineUp = -1;
constexpr std::int32_t kLineDown = 1;

// The element of one of the scroll bar's buttons.
const ui::CScreenElement* ButtonElement(CVScrollBar* bar, int button) {
    return bar->buttons[button].button.Element();
}
constexpr int kUpButton = 0;
constexpr int kDownButton = 1;

// The list box's and text view's callback: the new first line, the listener
// told, the control redrawn.
template <typename Control>
std::uint32_t OnScrolled(Control* control, std::int32_t& first, std::uint32_t value) {
    if (static_cast<std::uint32_t>(first) == value) {
        return 0;  // EAX unchanged in the original (unread, see the header)
    }
    first = static_cast<std::int32_t>(value);
    if (control->scroll_listener != nullptr) {
        control->scroll_listener->Invoke(control->Element(), value);
    }
    return control->Element()->Invalidate();
}

}  // namespace

// Purpose: The scroll bar's up and down buttons scroll by one line.
void CVScrollBar::OnButtonClicked(const ui::CScreenElement* sender) {
    if (sender == ButtonElement(this, kUpButton)) {
        ScrollBy(kLineUp);
        return;
    }
    const ui::CScreenElement* const down = ButtonElement(this, kDownButton);
    if (sender == down) {
        ScrollBy(kLineDown);
    }
}

// Purpose: A list box follows its scroll bar: the new first visible item,
// its listener told, redrawn.
std::uint32_t ui::CListBox::OnScrollBarMoved(ui::CScreenElement*, std::uint32_t position) {
    return OnScrolled(this, first_visible, position);
}

// Purpose: A text view follows its scroll bar: the new first visible line,
// its listener told, redrawn.
std::uint32_t ui::CTextView::OnScrollBarMoved(ui::CScreenElement*, std::uint32_t line) {
    return OnScrolled(this, first_line, line);
}

// Purpose: A list view follows its scroll bar: the new top line, the lines
// and cells laid out again, its listener told.
std::uint32_t ui::CListView::OnScrollBarMoved(ui::CScreenElement*, std::uint32_t top) {
    top_line = static_cast<std::int32_t>(top);
    LayoutLines();
    const std::uint32_t laidOut = LayoutCells();
    if (scroll_listener == nullptr) {
        return laidOut;
    }
    return scroll_listener->Invoke(Element(), static_cast<std::uint32_t>(top_line));
}

S3RE_METHOD(0x0041e410, CVScrollBar::OnButtonClicked);
S3RE_METHOD(0x0041f6b0, ui::CListBox::OnScrollBarMoved);
S3RE_METHOD(0x00421260, ui::CTextView::OnScrollBarMoved);
S3RE_METHOD(0x004271e0, ui::CListView::OnScrollBarMoved);

}  // namespace s3re::game
