// Members of CButton, CVScrollBar and CDropdown (Dirk\dialog.cpp; layouts
// in re/ui_classes.md and control.cpp). All thiscall. "element" below is
// the object's CScreenElement part, reached through its vbptr at +4
// (this + 4 + vbtable[1]); the original computes it with a null check of
// the object first (`this ? element : 0`), kept here.
//
// CButton (this = the button unless noted; fields from its start):
// CButton::IsPressed (0x0041a990): () -> AL = pressed (+0x49).
// CButton::Click (0x0041a9b0): a toggle button (+0x48) flips checked
//   (+0x4a); the click functor (+0x38) slot 0 with the element; with a
//   command id (+0x44) a message posted (element slot 31): type 0x40 in
//   byte 0, the id at +0xc (the other 15 bytes are an uninitialized local
//   in the original; ours zero them). EAX = PostMessage's, or 0 (no id).
// CButton::SetChecked (0x0041aa20): (bool) ret 4: a toggle button whose
//   checked byte differs from the argument's low byte: Click. EAX: Click's,
//   or AL = the byte last loaded (toggle or checked; the rest is the
//   caller's in the original, zero in ours).
// CButton::KillFocus (0x0041aa40; this = the element part, button + 0x50):
//   if IsPressed: pressed = 0, the state functor (+0x40) with the element,
//   element Invalidate (slot 7); then CScreenElement::KillFocus 0x415bd0 on
//   the element. EAX = its.
// CButton::OnLButtonDown (0x0041aaa0; this = button + 0x50): (message by
//   value) ret 0x14: CControl::OnLButtonDown 0x418380 (button + 0x3c) with
//   the message; disabled (+0x0c): AL = 0; else pressed = 1, the functor at
//   +0x3c with the element, Invalidate, AL = 1.
// CButton::OnLButtonUp (0x0041ab10; this = button + 0x50): (message) ret
//   0x14: disabled: AL = 0; pressed: Click, pressed = 0, the state functor
//   (+0x40), Invalidate; AL = 1.
// CButton::OnMouseLeave (0x0041ab70; this = button + 0x50): (message) ret
//   0x14: CControl::OnMouseLeave 0x4184e0 (button + 0x3c) with it; pressed:
//   pressed = 0 (no click), the state functor, Invalidate; AL = 1.
//
// CVScrollBar (this = the scroll bar; position +0x2e4 in [0, range +0x2e0 -
// page +0x2e8], the scroll functor +0xb4 gets (element, position)):
// CVScrollBar::ScrollBy (0x0041e290): (delta) ret 4: unless delta > 0 with
//   the position already at the end: position += delta, clamped to the end
//   and then to 0 (each step stored), the functor, Invalidate. EAX =
//   Invalidate's, or delta.
// CVScrollBar::SetPosition (0x0041e330): (position) ret 4: if it changes:
//   stored, the functor, Invalidate. EAX: Invalidate's, or the caller's
//   (every caller overwrites it).
// CVScrollBar::SetRange (0x0041e380): (position, range, page) ret 0xc: if
//   any differs: page, range, position stored, the functor, Invalidate.
//   EAX = Invalidate's, or range.
// CVScrollBar::GetPosition (0x0041e400): () -> the position.
//
// CDropdown (this = the dropdown; its group part +0x38 (vtable: AddChild,
// RemoveChild), the drop list +0x1c8 (vbptr +0x1cc), open +0x660, the list
// height +0x664):
// CDropdown::OnArrowClicked (0x00422590): (button) ret 4, the argument
//   unused: the element rect; closed: the list's element gets {left - 4,
//   bottom + 2, right - 10, bottom + height + 8} (SetRect 0x4156e0), is
//   added to the group, open = 1, g_openDropdown = this; open: the list is
//   removed from the group, open = 0. EAX = AddChild's / RemoveChild's.
// CDropdown::OnFocusChanged (0x00422770; this = the element, dropdown +
//   0x66c): (bool) ret 4: an open list of a dropdown other than
//   g_openDropdown is closed (OnArrowClicked with the element); then
//   CScreenElement::vf25 0x415c90 (`xor al, al`) on the element. AL = 0
//   (the rest of EAX is the vbtable address in the original; callers use
//   AL only).
// CDropdown::Draw (0x004227d0; this = dropdown + 0x66c): (surface, a, b)
//   ret 0xc: the same close, then CScreenGroup::Draw 0x417480 of the group
//   (this - 0x5b4). EAX = Draw's.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/ui_message.h"
#include "game/globals.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CControl_OnLButtonDown(ui::ElementThis<ui::CControl>* self, void* edx, ui::Message message);  // ui/screen_element.cpp
std::uint32_t __fastcall CControl_OnMouseLeave(ui::ElementThis<ui::CControl>* self, void* edx, ui::Message message);  // ui/screen_element.cpp
// ui/screen_element.cpp
std::uint32_t __fastcall CScreenElement_KillFocus(ui::CScreenElement* self, void*);
std::uint32_t __fastcall CScreenElement_SetRect(ui::CScreenElement* self, void*, const PixelRect* rect);
std::uint32_t __fastcall CScreenGroup_Draw(ui::ElementThis<ui::CScreenGroup>* self, void*, framework::CSurface* surface, const PixelRect* rectA,
                                           const PixelRect* rectB);
// ui/ui_constant_slots.cpp
std::uint32_t __fastcall CScreenElement_OnFocusChanged(ui::CScreenElement* self, void* edx, std::uint32_t focused);

using ui::ObjectFromElement;

namespace {

// The message as five words (by value): game/ui/ui_message.h.
using Message = ui::Message;

S3RE_CODE_CONSTANT std::uintptr_t kElementSetRect = S3RE_CODE(0x004156e0, CScreenElement_SetRect);     // CScreenElement::SetRect (ours)
S3RE_CODE_CONSTANT std::uintptr_t kElementKillFocus = S3RE_CODE(0x00415bd0, CScreenElement_KillFocus);   // CScreenElement::KillFocus (ours)
constexpr std::uintptr_t kElementSlot25 = 0x00415c90;      // CScreenElement::vf25 (`xor al, al`)
S3RE_CODE_CONSTANT std::uintptr_t kGroupDraw = S3RE_CODE(0x00417480, CScreenGroup_Draw);          // CScreenGroup::Draw (ours)
S3RE_CODE_CONSTANT std::uintptr_t kControlOnLButtonDown = S3RE_CODE(0x00418380, CControl_OnLButtonDown);  // CControl::OnLButtonDown (ours)
S3RE_CODE_CONSTANT std::uintptr_t kControlOnMouseLeave = S3RE_CODE(0x004184e0, CControl_OnMouseLeave);   // CControl::OnMouseLeave (ours)

constexpr std::uint8_t kCommandMessage = 0x40;  // message type of a button's command
constexpr std::int32_t kListLeftOverhang = 4;
constexpr std::int32_t kListGap = 2;
constexpr std::int32_t kListRightInset = 10;
constexpr std::int32_t kListExtra = 8;

using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
// 0x41aa4f..0x41aa7f (and the same in OnLButtonUp / OnMouseLeave): a
// pressed button is released: pressed = 0, the state functor, Invalidate.
std::uint32_t Release(CButton& button) {
    button.pressed = 0;
    if (button.state_functor != 0) {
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

// Purpose: Whether a button is being held down.
std::uint32_t __fastcall CButton_IsPressed(const CButton* self, void*) {
    return self->pressed;
}

// Purpose: A button was clicked: toggles a toggle button, tells its click
// listener and posts its command to the screen.
void __fastcall CButton_Click(CButton* self, void*) {
    if (self->toggle != 0) {
        self->checked = self->checked == 0 ? 1 : 0;
    }
    if (self->click_functor != 0) {
        self->click_functor->Invoke(self->Element());
    }
    if (self->command_id == 0) {
        return;
    }
    Message message{};  // (only the type byte and the id are set in the original)
    message.type = kCommandMessage;
    message.command = self->command_id;
    self->Element()->QueueMessage(message);
}

// Purpose: Sets a toggle button's checked state (clicking it if it changes).
void __fastcall CButton_SetChecked(CButton* self, void*, std::uint32_t checked) {
    if (self->toggle == 0) {
        return;
    }
    if (self->checked == static_cast<std::uint8_t>(checked)) {
        return;
    }
    self->Click();
}

// Purpose: A button loses the focus: a held button is released without a
// click.
std::uint32_t __fastcall CButton_KillFocus(ui::ElementThis<CButton>* self, void*) {
    CButton& button = *ObjectFromElement<CButton>(self);
    if (static_cast<std::uint8_t>(button.IsPressed()) != 0) {
        Release(button);
    }
    return button.Element()->CScreenElement::KillFocus();
}

// Purpose: The mouse button goes down on a button: it is pressed (unless
// disabled).
std::uint32_t __fastcall CButton_OnLButtonDown(ui::ElementThis<CButton>* self, void*, Message message) {
    CButton& button = *ObjectFromElement<CButton>(self);
    button.ui::CControl::OnLButtonDown(message);
    if (button.disabled != 0) {
        return 0;
    }
    button.pressed = 1;
    if (button.press_functor != 0) {
        button.press_functor->Invoke(button.Element());
    }
    button.Element()->Invalidate();
    return 1;
}

// Purpose: The mouse button is released over a button: a pressed button is
// clicked and released.
std::uint32_t __fastcall CButton_OnLButtonUp(ui::ElementThis<CButton>* self, void*, Message) {
    CButton& button = *ObjectFromElement<CButton>(self);
    if (button.disabled != 0) {
        return 0;
    }
    if (button.pressed != 0) {
        button.Click();
        Release(button);
    }
    return 1;
}

// Purpose: The mouse leaves a button: a pressed button is released without
// a click.
std::uint32_t __fastcall CButton_OnMouseLeave(ui::ElementThis<CButton>* self, void*, Message message) {
    CButton& button = *ObjectFromElement<CButton>(self);
    button.ui::CControl::OnMouseLeave(message);
    if (button.pressed != 0) {
        Release(button);
    }
    return 1;
}

namespace {

// The scroll functor with the new position, then Invalidate.
std::uint32_t ScrollChanged(CVScrollBar* bar, std::int32_t position) {
    if (bar->scroll_functor != 0) {
        bar->scroll_functor->Invoke(bar->Element(), static_cast<std::uint32_t>(position));
    }
    return bar->Element()->Invalidate();
}

}  // namespace

// Purpose: Scrolls a scroll bar by some steps, kept inside its range.
std::uint32_t __fastcall CVScrollBar_ScrollBy(CVScrollBar* self, void*, std::int32_t delta) {
    if (delta > 0 && self->position >= self->range - self->page) {
        return static_cast<std::uint32_t>(delta);
    }
    self->position += delta;
    const std::int32_t end = self->range - self->page;
    std::int32_t position = self->position < end ? self->position : end;
    self->position = position;
    if (position <= 0) {
        position = 0;
    }
    self->position = position;
    return ScrollChanged(self, position);
}

// Purpose: Moves a scroll bar to a position (no clamping).
void __fastcall CVScrollBar_SetPosition(CVScrollBar* self, void*, std::int32_t position) {
    if (self->position == position) {
        return;
    }
    self->position = position;
    ScrollChanged(self, position);
}

// Purpose: Sets a scroll bar's position, range and page size (after the
// list's contents changed).
void __fastcall CVScrollBar_SetRange(CVScrollBar* self, void*, std::int32_t position, std::int32_t range,
                                              std::int32_t page) {
    if (self->range == range && self->position == position && self->page == page) {
        return;
    }
    self->page = page;
    self->range = range;
    self->position = position;
    ScrollChanged(self, position);
}

// Purpose: A scroll bar's position.
std::uint32_t __fastcall CVScrollBar_GetPosition(const CVScrollBar* self, void*) {
    return static_cast<std::uint32_t>(self->position);
}

// Purpose: The dropdown's arrow was clicked: opens the list below the field
// or closes it.
void __fastcall CDropdown_OnArrowClicked(CDropdown* self, void*, ui::CScreenElement*) {
    const PixelRect field = *self->Element()->Rect();
    if (self->open == 0) {
        const PixelRect list{field.left - kListLeftOverhang, field.bottom + kListGap, field.right - kListRightInset,
                             self->list_height + field.bottom + kListExtra};
        self->list.Element()->SetRect(&list);
        self->AddChild(self->list.Element());
        self->open = 1;
        g_openDropdown.get() = self;
        return;
    }
    self->RemoveChild(self->list.Element());
    self->open = 0;
}

// Purpose: A dropdown gains or loses the focus: an open list of another
// dropdown is closed first.
std::uint32_t __fastcall CDropdown_OnFocusChanged(ui::ElementThis<CDropdown>* self, void*, std::uint32_t focused) {
    auto* const dropdown = ObjectFromElement<CDropdown>(self);
    CloseIfNotCurrent(dropdown);
    return S3RE_CALL(kElementSlot25, CScreenElement_OnFocusChanged)(dropdown->Element(), nullptr, focused);
}

// Purpose: Draws a dropdown (closing a stale open list first).
std::uint32_t __fastcall CDropdown_Draw(ui::ElementThis<CDropdown>* self, void*, framework::CSurface* surface, const PixelRect* a,
                                        const PixelRect* b) {
    auto* const dropdown = ObjectFromElement<CDropdown>(self);
    CloseIfNotCurrent(dropdown);
    return dropdown->CScreenGroup::Draw(surface, a, b);
}

using ButtonClickFn = std::uint32_t(__fastcall*)(CButton* self, void* edx);
using ButtonSetFn = std::uint32_t(__fastcall*)(CButton* self, void* edx, std::uint32_t value);
using ElementMessageFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, Message message);
using ScrollRangeFn = std::uint32_t(__fastcall*)(CVScrollBar* self, void* edx, std::int32_t position,
                                                 std::int32_t range, std::int32_t page);
using ArrowFn = std::uint32_t(__fastcall*)(CDropdown* self, void* edx, std::uint32_t button);

using ButtonGetFn = decltype(&CButton_IsPressed);
S3RE_HOOK(0x0041a990, CButton_IsPressed, ButtonGetFn, Original_CButton_IsPressed, CButton_IsPressed);
S3RE_HOOK(0x0041a9b0, CButton_Click, decltype(&CButton_Click), Original_CButton_Click, CButton_Click);
S3RE_HOOK(0x0041aa20, CButton_SetChecked, decltype(&CButton_SetChecked), Original_CButton_SetChecked, CButton_SetChecked);
using ElementFn = decltype(&CButton_KillFocus);
S3RE_HOOK(0x0041aa40, CButton_KillFocus, ElementFn, Original_CButton_KillFocus, CButton_KillFocus);
S3RE_HOOK(0x0041aaa0, CButton_OnLButtonDown, decltype(&CButton_OnLButtonDown), Original_CButton_OnLButtonDown, CButton_OnLButtonDown);
S3RE_HOOK(0x0041ab10, CButton_OnLButtonUp, decltype(&CButton_OnLButtonUp), Original_CButton_OnLButtonUp, CButton_OnLButtonUp);
S3RE_HOOK(0x0041ab70, CButton_OnMouseLeave, decltype(&CButton_OnMouseLeave), Original_CButton_OnMouseLeave, CButton_OnMouseLeave);
using ScrollByFn = decltype(&CVScrollBar_ScrollBy);
S3RE_HOOK(0x0041e290, CVScrollBar_ScrollBy, ScrollByFn, Original_CVScrollBar_ScrollBy, CVScrollBar_ScrollBy);
S3RE_HOOK(0x0041e330, CVScrollBar_SetPosition, decltype(&CVScrollBar_SetPosition), Original_CVScrollBar_SetPosition, CVScrollBar_SetPosition);
S3RE_HOOK(0x0041e380, CVScrollBar_SetRange, decltype(&CVScrollBar_SetRange), Original_CVScrollBar_SetRange, CVScrollBar_SetRange);
using ScrollGetFn = decltype(&CVScrollBar_GetPosition);
S3RE_HOOK(0x0041e400, CVScrollBar_GetPosition, ScrollGetFn, Original_CVScrollBar_GetPosition, CVScrollBar_GetPosition);
S3RE_HOOK(0x00422590, CDropdown_OnArrowClicked, decltype(&CDropdown_OnArrowClicked), Original_CDropdown_OnArrowClicked, CDropdown_OnArrowClicked);
using ElementArgFn = decltype(&CDropdown_OnFocusChanged);
S3RE_HOOK(0x00422770, CDropdown_OnFocusChanged, ElementArgFn, Original_CDropdown_OnFocusChanged,
          CDropdown_OnFocusChanged);
using ElementDrawFn = decltype(&CDropdown_Draw);
S3RE_HOOK(0x004227d0, CDropdown_Draw, ElementDrawFn, Original_CDropdown_Draw, CDropdown_Draw);

}  // namespace s3re::game
