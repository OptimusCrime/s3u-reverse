// Members of the container controls: showing and hiding a child, the list box's layout, the image button's mouse
// handlers, a dialog's parent.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/ui_message.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ui;

namespace {

using Message = ui::Message;

constexpr std::int32_t kNoHoverImage = -1;
constexpr std::int32_t kTextInset = 4;        // the list box's text rectangle inside its frame
constexpr std::int32_t kScrollBarSpace = 16;  // right inset with the scroll bar shown
constexpr std::int32_t kResizedMargin = 2;    // OnResized's vertical margin

}  // namespace

S3RE_METHOD(0x00417090, ui::CScreenGroup::ShowChild);
S3RE_METHOD(0x0041f550, ui::CListBox::UpdateLayout);
S3RE_METHOD(0x0041f1e0, ui::CListBox::Clear);
S3RE_METHOD(0x004204d0, ui::CListBox::OnResized);
S3RE_METHOD(0x0041acf0, ui::CImageButton::OnMouseEnter);
S3RE_METHOD(0x0041ad30, ui::CImageButton::OnMouseLeave);
S3RE_METHOD(0x00427d20, ui::CDialog::SetParent);

// Takes every child out.
// 0x416da0
ui::CScreenGroup::~CScreenGroup() noexcept(false) {
    while (!children.empty()) {
        RemoveChild(children[0]);
    }
}

// Shows or hides an element in a container: adds it as a child unless it is one already, or removes it.
void ui::CScreenGroup::ShowChild(bool show, ui::CScreenElement* child) {
    if (show != 0) {
        if (children.Contains(child)) {
            return;
        }
        AddChild(child);
        return;
    }
    if (!children.Contains(child)) {
        return;
    }
    RemoveChild(child);
}

// Lays out a list box: the text area inside its frame, with the scroll bar shown only when the items don't fit.
void ui::CListBox::UpdateLayout() {
    CScreenElement* const scrollBar = scroll_bar.Element();
    if (children.Contains(scrollBar)) {
        RemoveChild(scrollBar);
    }
    const bool scrollBarShown = scroll_bar_allowed != 0 && items.size() > static_cast<std::uint32_t>(visible);
    // (the element is looked up for every field, as in the original)
    text_rect.left = Element()->rect.left + kTextInset;
    text_rect.top = Element()->rect.top + kTextInset;
    text_rect.right = Element()->rect.right - (scrollBarShown ? kScrollBarSpace : kTextInset);
    text_rect.bottom = Element()->rect.bottom - kTextInset;
    if (scrollBarShown) {
        AddChild(scrollBar);
    }
}

// Removes all items of a list box.
void ui::CListBox::Clear() {
    selection = -1;  // no selection
    items.Clear();
    if (fixed_range == 0) {
        range = items.size();
    }
    scroll_bar.SetRange(0, range, visible);
    UpdateLayout();
}

// Reacts to a list box's new size: how many lines fit, then the layout.
void ui::CListBox::OnResized(const PixelRect& rect) {
    text_rect.top = rect.top + kResizedMargin;
    text_rect.bottom = rect.bottom - kResizedMargin;
    const auto height = static_cast<std::int32_t>(static_cast<std::uint32_t>(text_rect.bottom) -
                                                  static_cast<std::uint32_t>(text_rect.top) - 1);
    visible = height / static_cast<std::int32_t>(line_height);
    UpdateLayout();
}

namespace {

// The image buttons' hover redraw: unless there is no hover image.
void InvalidateIfHoverImage(CImageButton* button) {
    if (static_cast<std::int32_t>(button->hover) != kNoHoverImage) {
        button->Element()->Invalidate();
    }
}

}  // namespace

// The mouse moves onto an image button: redraw it (for the hover image), then the control's handling (tooltip timer).
void ui::CImageButton::OnMouseEnter(Message message) {
    InvalidateIfHoverImage(this);
    CControl::OnMouseEnter(message);
}

// The mouse leaves an image button: redraw it, then the button's handling.
void ui::CImageButton::OnMouseLeave(Message message) {
    InvalidateIfHoverImage(this);
    CButton::OnMouseLeave(message);
}

// Attaches a dialog to its parent, then gives the focus to its default control (probably).
void ui::CDialog::SetParent(ui::CScreenGroup* parent) {
    Element()->CScreenElement::SetParent(parent);
    Element()->SetFocus(focus);
}

}  // namespace s3re::game
