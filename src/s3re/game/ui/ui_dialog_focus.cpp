// Enabling a group of controls, and the dialog's Tab, Enter and Escape keys.

#include "game/call.h"
#include "game/ui/controls_layout.h"
#include "game/ui/list_view_access.h"
#include "game/ui/ui_message.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: Field, Slot, Thiscall0/1, InlineIndex, DynamicCast

constexpr std::uint8_t kKeyTab = 9;
constexpr std::uint8_t kKeyEnter = 0x0d;
constexpr std::uint8_t kKeyEscape = 0x1b;

ui::CScreenElement* ChildAt(ui::ChildVector& children, std::uint32_t index) {
    return children.At(static_cast<std::int32_t>(index));
}

ui::CControl* AsControl(ui::CScreenElement* element) { return dynamic_cast<ui::CControl*>(element); }

}  // namespace

// Enables or disables a control group (a list, a dropdown) together with every control in it.
std::uint32_t ui::CGroupControl::SetEnabled(std::uint32_t enabled) {
    CControl::SetEnabled(enabled);
    for (std::uint32_t i = 0; i < children.size(); ++i) {
        if (AsControl(ChildAt(this->children, i)) != nullptr) {
            AsControl(ChildAt(this->children, i))->SetEnabled(enabled);
        }
    }
    return 0;
}

namespace {

// Tab: the focus to the next (or previous) child that takes it
// (0x427989..0x427b74).
void MoveFocus(ui::CDialog* self, bool backwards) {
    ui::ChildVector& children = self->children;
    if (children.empty()) {
        return;
    }
    std::uint32_t start = 0xffffffffu;
    if (self->focus != nullptr) {
        start = static_cast<std::uint32_t>(children.IndexOf(self->focus));  // (none: 0xffffffff)
    }
    std::uint32_t index = start;
    for (;;) {
        const std::uint32_t count = children.size();
        index = (backwards ? count + index - 1 : index + 1) % count;
        if (index == count - 1 && start == 0xffffffffu) {
            start = 0;
        }
        if (static_cast<std::uint8_t>(ChildAt(children, index)->AcceptsFocus()) != 0) {
            break;
        }
        if (index == start) {
            return;
        }
    }
    if (index == start) {
        return;
    }
    ChildAt(children, index)->SetFocus(nullptr);
}

void ClickIfSet(CButton* button) {
    if (button != nullptr) {
        button->Click();
    }
}

}  // namespace

// A dialog's keys: Tab moves the focus between its controls (Shift probably backwards), Enter presses the default
// button, Escape the cancel button.
std::uint32_t ui::CDialog::OnKeyDown(ui::Message message) {
    switch (message.key) {
    case kKeyTab: MoveFocus(this, (message.flags & 1) != 0); return 1;
    case kKeyEnter: ClickIfSet(default_button); return 1;
    case kKeyEscape: ClickIfSet(cancel_button); return 1;
    default: return 0;
    }
}

S3RE_METHOD(0x0041a680, ui::CGroupControl::SetEnabled);
S3RE_METHOD(0x00427940, ui::CDialog::OnKeyDown);

}  // namespace s3re::game
