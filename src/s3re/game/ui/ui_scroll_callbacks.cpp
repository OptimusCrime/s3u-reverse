// What the controls with a scroll bar do when it moves.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/list_view_access.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: Field, VirtualBase, CallAt, Slot, Thiscall*

constexpr std::int32_t kLineUp = -1;
constexpr std::int32_t kLineDown = 1;

// The element of one of the scroll bar's buttons.
const ui::CScreenElement* ButtonElement(CVScrollBar* bar, int button) { return bar->buttons[button].button.Element(); }
constexpr int kUpButton = 0;
constexpr int kDownButton = 1;

// The list box's and text view's callback: the new first line, the listener
// told, the control redrawn.
template <typename Control>
std::uint32_t OnScrolled(Control* control, std::int32_t& first, std::uint32_t value) {
    if (static_cast<std::uint32_t>(first) == value) {
        return 0;
    }
    first = static_cast<std::int32_t>(value);
    if (control->scroll_listener != nullptr) {
        control->scroll_listener->Invoke(control->Element(), value);
    }
    return control->Element()->Invalidate();
}

}  // namespace

// The scroll bar's up and down buttons scroll by one line.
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

// A list box follows its scroll bar: the new first visible item, its listener told, redrawn.
std::uint32_t ui::CListBox::OnScrollBarMoved(ui::CScreenElement*, std::uint32_t position) {
    return OnScrolled(this, first_visible, position);
}

// A text view follows its scroll bar: the new first visible line, its listener told, redrawn.
std::uint32_t ui::CTextView::OnScrollBarMoved(ui::CScreenElement*, std::uint32_t line) {
    return OnScrolled(this, first_line, line);
}

// A list view follows its scroll bar: the new top line, the lines and cells laid out again, its listener told.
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
