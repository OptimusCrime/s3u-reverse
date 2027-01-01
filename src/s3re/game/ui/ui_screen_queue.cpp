// The message queue of a CScreen and the modal child of a CScreenGroup.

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

using Message = ui::Message;

// Takes the message that waits longest out of the queue.
Message TakeMessage(ui::CScreen* screen) {
    const Message message = screen->messages.front();
    screen->messages.pop_front();
    return message;
}

// Takes the value pushed last; `none` when there is none.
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

// Handles one message the screen's elements posted (one per call from the UI loop).
void ui::CScreen::ProcessQueuedMessage() {
    if (HasQueuedMessages() == 0) {
        return;
    }
    Dispatch(Element(), TakeMessage(this));
}

// A screen's message handler: first the messages its elements posted, then the new one.
std::uint32_t ui::CScreen::OnMessage(Message message) {
    while (HasQueuedMessages() != 0) {
        Dispatch(Element(), TakeMessage(this));
    }
    return Dispatch(Element(), message);
}

// Ends a modal child (dialog): restores the input capture and focus saved by PushModal and removes the child if
// PushModal added it.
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
