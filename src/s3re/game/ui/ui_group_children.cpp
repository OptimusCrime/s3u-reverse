// The children of a CScreenGroup, its modal child, and commands sent to the screen.

#include "game/call.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Adds a child element (control, dialog) to a UI group at the end of its children and redraws the group.
std::uint32_t ui::CScreenGroup::AddChild(ui::CScreenElement* child) {
    children.Append(child);
    child->SetParent(this);
    return Element()->Invalidate();
}

// Takes a child element out of a UI group (dropping the focus if it had it) and redraws the group.
std::uint32_t ui::CScreenGroup::RemoveChild(ui::CScreenElement* child) {
    if (focus == child) {
        child->KillFocus();
        Element()->SetFocus(nullptr);
    }
    if (const std::int32_t index = children.IndexOf(child); index >= 0) {
        children.RemoveAt(index);
    }
    child->SetParent(nullptr);
    return Element()->Invalidate();
}

// Makes a child (a dialog) modal: saves the focus and capture for PopModal, adds the child if needed, gives it the
// focus and the input.
void ui::CScreenGroup::PushModal(ui::CScreenElement* element) {
    this->saved_focus.push_back(focus);
    this->saved_captured.push_back(captured);
    const bool added = !children.Contains(element);
    if (added) {
        AddChild(element);
    }
    this->saved_added.push_back(added);
    const auto* const group = dynamic_cast<ui::CScreenGroup*>(element);
    element->SetFocus(group->focus);
    captured = element;
}

// Sends a command notification (a type 0x40 message with two values) up to the screen's message queue.
std::uint32_t ui::CScreenElement::PostCommand(std::uint32_t a, std::uint32_t b) {
    ui::Message message;
    message.type = ui::message_type::kCommand;
    message.command = a;
    message.argument = b;
    return QueueMessage(message);
}

S3RE_METHOD(0x00416f10, ui::CScreenGroup::AddChild);
S3RE_METHOD(0x00416fe0, ui::CScreenGroup::RemoveChild);
S3RE_METHOD(0x00417920, ui::CScreenGroup::PushModal);
S3RE_METHOD(0x00416140, ui::CScreenElement::PostCommand);

}  // namespace s3re::game
