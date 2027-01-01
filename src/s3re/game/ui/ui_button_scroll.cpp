// Members of CButton, CVScrollBar and CDropdown.

#include "game/ui/ui_constant_slots.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/ui_message.h"
#include "game/globals.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <vector>

namespace s3re::game {

namespace {

using Message = ui::Message;

constexpr std::uint8_t kCommandMessage = 0x40;  // message type of a button's command
constexpr std::int32_t kListLeftOverhang = 4;
constexpr std::int32_t kListGap = 2;
constexpr std::int32_t kListRightInset = 10;
constexpr std::int32_t kListExtra = 8;

using Thiscall1 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a);
// 0x41aa4f..0x41aa7f (and the same in OnLButtonUp / OnMouseLeave): a
// pressed button is released: pressed = 0, the state functor, Invalidate.
std::uint32_t Release(CButton& button) {
    button.pressed = 0;
    if (button.state_functor != nullptr) {
        button.state_functor->Invoke(button.Element());
    }
    return button.Element()->Invalidate();
}

// 0x42277a..0x4227a5: closes the open list of a dropdown that is not the
// global open one.
void CloseIfNotCurrent(CDropdown* dropdown) {
    if (dropdown->open != 0 && g_openDropdown.get() != dropdown) {
        dropdown->OnArrowClicked(dropdown->Element());
    }
}

}  // namespace

// Whether a button is being held down.
std::uint32_t CButton::IsPressed() const { return pressed; }

// A button was clicked: toggles a toggle button, tells its click listener and posts its command to the screen.
void CButton::Click() {
    if (toggle != 0) {
        checked = checked == 0 ? 1 : 0;
    }
    if (click_functor != nullptr) {
        click_functor->Invoke(Element());
    }
    if (command_id == 0) {
        return;
    }
    Message message{};  // (only the type byte and the id are set in the original)
    message.type = kCommandMessage;
    message.command = command_id;
    Element()->QueueMessage(message);
}

// Sets a toggle button's checked state (clicking it if it changes).
void CButton::SetChecked(std::uint32_t checked) {
    if (toggle == 0) {
        return;
    }
    if (this->checked == static_cast<std::uint8_t>(checked)) {
        return;
    }
    Click();
}

// A button loses the focus: a held button is released without a click.
std::uint32_t CButton::KillFocus() {
    if (static_cast<std::uint8_t>(IsPressed()) != 0) {
        Release(*this);
    }
    return Element()->CScreenElement::KillFocus();
}

// The mouse button goes down on a button: it is pressed (unless disabled).
std::uint32_t CButton::OnLButtonDown(Message message) {
    ui::CControl::OnLButtonDown(message);
    if (disabled != 0) {
        return 0;
    }
    pressed = 1;
    if (press_functor != nullptr) {
        press_functor->Invoke(Element());
    }
    Element()->Invalidate();
    return 1;
}

// The mouse button is released over a button: a pressed button is clicked and released.
std::uint32_t CButton::OnLButtonUp(Message) {
    if (disabled != 0) {
        return 0;
    }
    if (pressed != 0) {
        Click();
        Release(*this);
    }
    return 1;
}

// The mouse leaves a button: a pressed button is released without a click.
std::uint32_t CButton::OnMouseLeave(Message message) {
    ui::CControl::OnMouseLeave(message);
    if (pressed != 0) {
        Release(*this);
    }
    return 1;
}

namespace {

// The scroll functor with the new position, then Invalidate.
std::uint32_t ScrollChanged(CVScrollBar* bar, std::int32_t position) {
    if (bar->scroll_functor != nullptr) {
        bar->scroll_functor->Invoke(bar->Element(), static_cast<std::uint32_t>(position));
    }
    return bar->Element()->Invalidate();
}

}  // namespace

// Scrolls a scroll bar by some steps, kept inside its range.
std::uint32_t CVScrollBar::ScrollBy(std::int32_t delta) {
    if (delta > 0 && this->position >= range - page) {
        return static_cast<std::uint32_t>(delta);
    }
    this->position += delta;
    const std::int32_t end = range - page;
    std::int32_t position = this->position < end ? this->position : end;
    this->position = position;
    if (position <= 0) {
        position = 0;
    }
    this->position = position;
    return ScrollChanged(this, position);
}

// Moves a scroll bar to a position (no clamping).
void CVScrollBar::SetPosition(std::int32_t position) {
    if (this->position == position) {
        return;
    }
    this->position = position;
    ScrollChanged(this, position);
}

// Sets a scroll bar's position, range and page size (after the list's contents changed).
void CVScrollBar::SetRange(std::int32_t position, std::int32_t range, std::int32_t page) {
    if (this->range == range && this->position == position && this->page == page) {
        return;
    }
    this->page = page;
    this->range = range;
    this->position = position;
    ScrollChanged(this, position);
}

// A scroll bar's position.
std::uint32_t CVScrollBar::GetPosition() const { return static_cast<std::uint32_t>(position); }

// The dropdown's arrow was clicked: opens the list below the field or closes it.
void CDropdown::OnArrowClicked(ui::CScreenElement*) {
    const PixelRect field = *this->Element()->Rect();
    if (open == 0) {
        const PixelRect list{field.left - kListLeftOverhang, field.bottom + kListGap, field.right - kListRightInset,
                             list_height + field.bottom + kListExtra};
        this->list.Element()->SetRect(&list);
        AddChild(this->list.Element());
        open = 1;
        g_openDropdown.get() = this;
        return;
    }
    RemoveChild(this->list.Element());
    open = 0;
}

// A dropdown gains or loses the focus: an open list of another dropdown is closed first.
std::uint32_t CDropdown::OnFocusChanged(std::uint32_t focused) {
    CloseIfNotCurrent(this);
    return CScreenElement_OnFocusChanged(Element(), focused);
}

// Draws a dropdown (closing a stale open list first).
std::uint32_t CDropdown::Draw(framework::CSurface* surface, const PixelRect* a, const PixelRect* b) {
    CloseIfNotCurrent(this);
    return CScreenGroup::Draw(surface, a, b);
}

S3RE_METHOD(0x0041a990, CButton::IsPressed);
S3RE_METHOD(0x0041a9b0, CButton::Click);
S3RE_METHOD(0x0041aa20, CButton::SetChecked);
S3RE_METHOD(0x0041aa40, CButton::KillFocus);
S3RE_METHOD(0x0041aaa0, CButton::OnLButtonDown);
S3RE_METHOD(0x0041ab10, CButton::OnLButtonUp);
S3RE_METHOD(0x0041ab70, CButton::OnMouseLeave);
S3RE_METHOD(0x0041e290, CVScrollBar::ScrollBy);
S3RE_METHOD(0x0041e330, CVScrollBar::SetPosition);
S3RE_METHOD(0x0041e380, CVScrollBar::SetRange);
S3RE_METHOD(0x0041e400, CVScrollBar::GetPosition);
S3RE_METHOD(0x00422590, CDropdown::OnArrowClicked);
S3RE_METHOD(0x00422770, CDropdown::OnFocusChanged);
S3RE_METHOD(0x004227d0, CDropdown::Draw);

}  // namespace s3re::game
