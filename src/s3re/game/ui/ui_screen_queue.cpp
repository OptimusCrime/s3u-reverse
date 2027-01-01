// The message queue of a CScreen and the modal stack of a CScreenGroup
// (Dirk\dialog.cpp, wip/dialog-r8). All thiscall; layouts in
// re/ui_classes.md. The queues are Watcom intrusive lists: get(0)
// (WCIsvSListBase 0x60b500) unlinks and returns the first link, the list's
// own vtable slot 1 deletes it.
//
// CScreen::ProcessQueuedMessage (0x00417df0; this = the screen): if
//   HasQueuedMessages 0x417f50: the first message (20 bytes at link + 4)
//   of the queue at +0x7c taken out (the link deleted) and handed to
//   CScreenElement::OnMessage 0x415850 of the element part (vbptr +4). A
//   null link (impossible after HasQueuedMessages) would hand over an
//   uninitialized message. EAX = OnMessage's, else HasQueuedMessages'.
// CScreen::OnMessage (0x00417e70; slot 2 of the element part, this - 0x98
//   = the screen): (message by value) ret 0x14: first every queued
//   message (as above; queue at this - 0x1c; a null link hands over the
//   argument), then the argument itself, each through OnMessage 0x415850
//   of the element (vbptr this - 0x94). EAX = the last OnMessage's.
// CScreenGroup::PopModal (0x00417a30; this = the group): (child) ret 4:
//   restores what PushModal 0x417920 saved, each from the front of its
//   list: the captured child (+0x30 = the link's value, or 0 when the list
//   at +0x34 is empty); from the bool list (+0x64): when set, the group's
//   own slot 1 (RemoveChild) with `child`; from the list at +0x4c: the
//   saved focus element, whose slot 3 (SetFocus) gets 0. EAX = the last
//   call's (SetFocus's; the delete's when the saved focus is null; 0 when
//   the list was empty).

#include "game/call.h"
#include "game/ui/ui_message.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

// The message as five words (by value): game/ui/ui_message.h.
using Message = ui::Message;

// Takes the message that waits longest out of the queue.
Message TakeMessage(ui::CScreen* screen) {
    const Message message = screen->messages.front();
    screen->messages.pop_front();
    return message;
}

// Takes the value pushed last off a stack; `none` when it is empty.
template <typename T>
T Pop(std::vector<T>& stack, T none) {
    if (stack.empty()) {
        return none;
    }
    const T last = stack.back();
    stack.pop_back();
    return last;
}

std::uint32_t Dispatch(ui::CScreenElement* element, const Message& message) {
    return element->CScreenElement::OnMessage(ui::AsMessage(message));
}

}  // namespace

// Purpose: Handles one message the screen's elements posted (one per call
// from the UI loop).
void ui::CScreen::ProcessQueuedMessage() {
    if (HasQueuedMessages() == 0) {
        return;
    }
    Dispatch(Element(), TakeMessage(this));
}

// Purpose: A screen's message handler: first the messages its elements
// posted, then the new one.
std::uint32_t ui::CScreen::OnMessage(Message message) {
    while (HasQueuedMessages() != 0) {
        Dispatch(Element(), TakeMessage(this));
    }
    return Dispatch(Element(), message);
}

// Purpose: Ends a modal child (dialog): restores the input capture and
// focus saved by PushModal and removes the child if PushModal added it.
void ui::CScreenGroup::PopModal(s3re::game::ui::CScreenElement* child) {
    this->captured = Pop<ui::CScreenElement*>(this->saved_captured, nullptr);
    if (Pop(this->saved_added, false)) {
        RemoveChild(child);
    }
    if (ui::CScreenElement* const focus = Pop<ui::CScreenElement*>(this->saved_focus, nullptr); focus != nullptr) {
        focus->SetFocus(nullptr);
    }
}

S3RE_METHOD(0x00417df0, ui::CScreen::ProcessQueuedMessage);
S3RE_METHOD(0x00417e70, ui::CScreen::OnMessage);
S3RE_METHOD(0x00417a30, ui::CScreenGroup::PopModal);

}  // namespace s3re::game
