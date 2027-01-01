// Adding and removing the children of a CScreenGroup, its modal push, and
// CScreenElement::PostCommand (Dirk\dialog.cpp, wip/dialog-r9). All
// thiscall; layouts in re/ui_classes.md and game/ui/screen_element_layout.h.
// The group members get the group itself (its vtable at +0, vbptr +4 to the
// CScreenElement part); the children vector at +0xc is a
// containers::Vector.
//
// CScreenGroup::AddChild (0x00416f10; group slot 0): (child) ret 4: the
//   child at the end of the vector. Then the child's SetParent (slot 1) with the group, and
//   the group's element part's Invalidate (slot 7). EAX = Invalidate's.
// CScreenGroup::RemoveChild (0x00416fe0; group slot 1): (child) ret 4: the
//   focused child (+0x28) gets KillFocus (slot 4) and the element part
//   SetFocus(0) (slot 3). The child out of the
//   vector, if it is there. Then the child's SetParent(0), the element part's Invalidate. EAX =
//   Invalidate's.
// CScreenGroup::PushModal (0x00417920): (child) ret 4: the focus (+0x28)
//   and the captured child (+0x30) pushed on their stacks (+0x4c, +0x34).
//   With the child in the vector a false pushed on the third (+0x64).
//   Otherwise the group's AddChild (group slot 0) and a true.
//   Then the child's SetFocus (slot 3) with the focus (+0x28) of
//   dynamic_cast<CScreenGroup*>(child) (__RTDynamicCast, no null check)
//   and captured = child. EAX = child.
// CScreenElement::PostCommand (0x00416140): (a, b) ret 8: the element's
//   PostMessage (slot 31) with a command message (type 0x40) whose dwords
//   3 and 4 are a and b; bytes 1..11 are left uninitialized (the
//   original's stack). EAX = PostMessage's.

#include "game/call.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Purpose: Adds a child element (control, dialog) to a UI group at the end
// of its children and redraws the group.
std::uint32_t ui::CScreenGroup::AddChild(ui::CScreenElement* child) {
    children.Append(child);
    child->SetParent(this);
    return Element()->Invalidate();
}

// Purpose: Takes a child element out of a UI group (dropping the focus if
// it had it) and redraws the group.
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

// Purpose: Makes a child (a dialog) modal: saves the focus and capture for
// PopModal, adds the child if needed, gives it the focus and the input.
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

// Purpose: Sends a command notification (a type 0x40 message with two
// values) up to the screen's message queue.
std::uint32_t ui::CScreenElement::PostCommand(std::uint32_t a, std::uint32_t b) {
    ui::Message message;  // bytes 1..11 uninitialized, as in the original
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
