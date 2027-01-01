// The layout of the text view, and clicks on a list box.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/ui_message.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::int32_t kClientInset = 4;
constexpr std::int32_t kClientRightWithBar = 16;
constexpr std::int32_t kScrollBarWidth = 12;
constexpr std::int32_t kResizeInset = 2;   // OnResized's client top/bottom inset
constexpr std::int32_t kEndMargin = 3;     // fewer lines below the first than this: scroll to the end
constexpr std::int32_t kEndOvershoot = 4;  // the end scroll leaves this many lines of room

using Message = ui::Message;

void SetScrollRange(ui::CTextView* view) {
    view->scroll_bar.SetRange(view->first_line, view->line_count, view->visible_lines);
}

}  // namespace

// Fits a text view's client area and scroll bar to its rectangle (the bar only when the text is longer than the view)
// and rewraps the text.
void ui::CTextView::UpdateLayout() {
    // (the element is looked up for every field, as in the original)
    const bool showBar = line_count > visible_lines;
    PixelRect& client = this->client;
    client.left = Element()->rect.left + kClientInset;
    client.top = Element()->rect.top + kClientInset;
    client.right = Element()->rect.right - (showBar ? kClientRightWithBar : kClientInset);
    client.bottom = Element()->rect.bottom - kClientInset;
    ShowChild(showBar, scroll_bar.Element());
    Reflow();
    SetScrollRange(this);
    Element()->Invalidate();
}

// Lays a text view out for its new size; a view that showed the end of its text (a chat) keeps showing it.
void ui::CTextView::OnResized(const PixelRect& rect) {
    const bool showedEnd = line_count - first_line < visible_lines;
    PixelRect& client = this->client;
    client.top = rect.top + kResizeInset;
    client.bottom = rect.bottom - kResizeInset;
    visible_lines = (client.bottom - client.top - 1) / line_height;
    const PixelRect bar{rect.right - kScrollBarWidth, rect.top, rect.right, rect.bottom};
    scroll_bar.Element()->SetRect(bar);
    SetScrollRange(this);
    UpdateLayout();
    if (!showedEnd) {
        return;
    }
    const std::int32_t lines = line_count;
    const std::int32_t first = first_line;
    if (lines - first >= kEndMargin && lines < visible_lines + first) {
        return;
    }
    const std::int32_t target = lines - visible_lines + kEndOvershoot;
    ScrollTo(target < 0 ? 0u : static_cast<std::uint32_t>(target));
}

// Selects the list box item that was clicked and tells the listener.
bool ui::CListBox::OnLButtonDown(Message message) {
    const auto x = static_cast<std::int32_t>(message.x);
    const auto y = static_cast<std::int32_t>(message.y);
    CControl::OnLButtonDown(message);
    if (disabled != 0) {
        return false;
    }
    if (!PointInside(text_rect, PixelPoint{x, y})) {
        return false;
    }
    std::int32_t& selection = this->selection;
    selection = (y - text_rect.top) / static_cast<std::int32_t>(line_height) + first_visible;
    if (static_cast<std::uint32_t>(selection) >= items.size()) {
        selection = -1;
    }
    if (listener != nullptr) {
        listener->Invoke(Element(), static_cast<std::uint32_t>(selection));
    }
    Element()->Invalidate();
    return true;
}

S3RE_METHOD(0x00420d90, ui::CTextView::UpdateLayout);
S3RE_METHOD(0x00421bb0, ui::CTextView::OnResized);
S3RE_METHOD(0x004203f0, ui::CListBox::OnLButtonDown);

}  // namespace s3re::game
