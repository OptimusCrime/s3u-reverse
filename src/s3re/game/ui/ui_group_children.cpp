// Adding and removing the children of a CScreenGroup, its modal push, and
// CScreenElement::PostCommand (Dirk\dialog.cpp, wip/dialog-r9). All
// thiscall; layouts in re/ui_classes.md and game/ui/screen_element_layout.h.
// The group members get the group itself (its vtable at +0, vbptr +4 to the
// CScreenElement part); the children vector at +0xc is a Watcom pointer
// vector (watcom/ptr_vector.h) whose insert and remove are inlined. The
// library's empty error hook 0x59f200 is left out.
//
// CScreenGroup::AddChild (0x00416f10; group slot 0): (child) ret 4: the
//   inlined insertAt(length, child): the index = length, 0 if negative; a
//   full vector (length == capacity) grows by its step (+0x18; step 0 or
//   PtrVector::resize 0x429a00 failing: nothing inserted), length clamped
//   to the new capacity (unsigned). At the end: data[index] = child
//   (unless the slot's address is null); otherwise the last pointer is
//   copied one up (null-checked), data[k + 1] = data[k] for k = length - 2
//   down to index (data re-read), data[index] = child; length and filled
//   grow by one. Then the child's SetParent (slot 1) with the group, and
//   the group's element part's Invalidate (slot 7). EAX = Invalidate's.
// CScreenGroup::RemoveChild (0x00416fe0; group slot 1): (child) ret 4: the
//   focused child (+0x28) gets KillFocus (slot 4) and the element part
//   SetFocus(0) (slot 3). With a non-empty vector: its slot 3 (find) with
//   (&child, 1, &index; index 0 before); found: the pointers after it
//   move one down (length re-read), length and filled shrink by one. Then
//   the child's SetParent(0), the element part's Invalidate. EAX =
//   Invalidate's.
// CScreenGroup::PushModal (0x00417920): (child) ret 4: the focus (+0x28)
//   and the captured child (+0x30) pushed on their lists (+0x4c, +0x34:
//   WCPtrListBase::base_new_link 0x463b50(&value), then WCIsvList::insert
//   0x60b430(link); no link: nothing). With a non-empty vector and the
//   child found in it (slot 3 with (&child, 0, &index)): a false pushed on
//   the bool list (+0x64; WCValSList<bool>::NewLink 0x4298d0(&value),
//   insert). Otherwise the group's AddChild (group slot 0) and a true.
//   Then the child's SetFocus (slot 3) with the focus (+0x28) of
//   dynamic_cast<CScreenGroup*>(child) (__RTDynamicCast, no null check)
//   and captured = child. EAX = child.
// CScreenElement::PostCommand (0x00416140): (a, b) ret 8: the element's
//   PostMessage (slot 31) with a command message (type 0x40) whose dwords
//   3 and 4 are a and b; bytes 1..11 are left uninitialized (the
//   original's stack). EAX = PostMessage's.

#include "watcom/isv_slist.h"
#include "msvc6/dynamic_cast.h"
#include "game/call.h"
#include "watcom/ptr_vector.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/isv_slist.cpp
SLink* __fastcall WCPtrListBase_NewLink(IsvSList* self, void*, void* const* value);
// watcom/ptr_vector.cpp
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_rtti.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall WCIsvList_Insert(s3re::watcom::IsvSList* self, void*, s3re::watcom::SLink* node);
// ui/ui_dialog_setters.cpp
watcom::SLink* __fastcall WCValSList_bool_NewLink(watcom::IsvSList* self, void*, const std::uint8_t* value);

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kPtrListNewLink = S3RE_CODE(0x00463b50, WCPtrListBase_NewLink);   // WCPtrListBase::base_new_link (ours)
constexpr std::uintptr_t kIsvListInsert = 0x0060b430;    // WCIsvList::insert (ours)
S3RE_CODE_CONSTANT std::uintptr_t kBoolListNewLink = S3RE_CODE(0x004298d0, WCValSList_bool_NewLink);  // WCValSList<bool>::NewLink (ours)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;      // __RTDynamicCast (CRT)

std::uint32_t FindChild(ui::CScreenGroup* group, ui::CScreenElement* const* child, watcom::FindMode mode,
                        std::int32_t* index) {
    return group->children->Find(child, mode, index);
}

// WCPtrSList<CScreenElement>'s NewLink: folded with every pointer list's.
watcom::SLink* __fastcall ElementList_NewLink(watcom::IsvSList* self, void*, ui::CScreenElement* const* element) {
    void* const value = *element;
    return watcom::WCPtrListBase_NewLink(self, nullptr, &value);
}
S3RE_FOLDED(0x00463b50, watcom::WCPtrListBase_NewLink, ElementList_NewLink);

// A new link for the value pushed on the stack (none: nothing).
void Push(watcom::IsvSList& stack, watcom::SLink* link) {
    if (link != nullptr) {
        stack.Insert(link);
    }
}
void PushElement(watcom::IsvSList& stack, ui::CScreenElement* const& element) {
    Push(stack, S3RE_CALL(kPtrListNewLink, ElementList_NewLink)(&stack, nullptr, &element));
}
void PushFlag(watcom::IsvSList& stack, std::uint8_t flag) {
    Push(stack, S3RE_CALL(kBoolListNewLink, WCValSList_bool_NewLink)(&stack, nullptr, &flag));
}

}  // namespace

using ChildFn = std::uint32_t(__fastcall*)(ui::CScreenGroup* self, void* edx, ui::CScreenElement* child);
using PostCommandFn = std::uint32_t(__fastcall*)(ui::CScreenElement* self, void* edx, std::uint32_t a, std::uint32_t b);

// Purpose: Adds a child element (control, dialog) to a UI group at the end
// of its children and redraws the group.
std::uint32_t __fastcall CScreenGroup_AddChild(ui::CScreenGroup* self, void*, ui::CScreenElement* child) {
    ui::ChildVector& children = *self->children;
    auto index = static_cast<std::int32_t>(children.length);
    if (index < 0) {
        index = 0;
    }
    bool room = true;
    if (children.length == children.capacity) {
        room = false;
        if (children.grow != 0) {
            const std::uint32_t capacity = children.capacity + children.grow;
            if (children.Plain()->Resize(capacity) != 0) {
                if (children.length > capacity) {
                    children.length = capacity;
                }
                room = true;
            }
        }
    }
    if (room) {
        const auto at = static_cast<std::uint32_t>(index);
        ui::CScreenElement** const data = children.Elements();
        if (at == children.length) {
            if (data + at != nullptr) {
                data[at] = child;
            }
        } else {
            ui::CScreenElement** const end = data + children.length;
            if (end != nullptr) {
                end[0] = end[-1];
            }
            for (std::int32_t k = static_cast<std::int32_t>(children.length) - 2; k >= index; --k) {
                data[k + 1] = data[k];
            }
            data[at] = child;
        }
        ++children.length;
        ++children.filled;
    }
    child->SetParent(self);
    return self->Element()->Invalidate();
}

// Purpose: Takes a child element out of a UI group (dropping the focus if
// it had it) and redraws the group.
std::uint32_t __fastcall CScreenGroup_RemoveChild(ui::CScreenGroup* self, void*, ui::CScreenElement* child) {
    if (self->focus == child) {
        child->KillFocus();
        self->Element()->SetFocus(nullptr);
    }
    ui::ChildVector& children = *self->children;
    std::int32_t index = 0;
    if (children.length != 0 && FindChild(self, &child, ui::kFindChildMode, &index) != 0) {
        // The inlined removeAt(index).
        for (std::int32_t i = index; i < static_cast<std::int32_t>(children.length - 1); ++i) {
            children[static_cast<std::uint32_t>(i)] = children[static_cast<std::uint32_t>(i + 1)];
        }
        --children.length;
        --children.filled;
    }
    child->SetParent(0);
    return self->Element()->Invalidate();
}

// Purpose: Makes a child (a dialog) modal: saves the focus and capture for
// PopModal, adds the child if needed, gives it the focus and the input.
void __fastcall CScreenGroup_PushModal(ui::CScreenGroup* self, void*, ui::CScreenElement* element) {
    PushElement(*self->saved_focus.get(), self->focus);
    PushElement(*self->saved_captured.get(), self->captured);
    const ui::ChildVector& children = *self->children;
    std::int32_t index = 0;
    std::uint8_t added;
    if (children.length != 0 && FindChild(self, &element, watcom::FindMode::First, &index) != 0) {
        added = 0;
    } else {
        self->AddChild(element);
        added = 1;
    }
    PushFlag(*self->saved_added.get(), added);
    const auto* const group = msvc6::DynamicCast<ui::CScreenGroup>(element, type_descriptor::kCScreenElement, type_descriptor::kCScreenGroup);
    element->SetFocus(group->focus);
    self->captured = element;
}

// Purpose: Sends a command notification (a type 0x40 message with two
// values) up to the screen's message queue.
std::uint32_t __fastcall CScreenElement_PostCommand(ui::CScreenElement* self, void*, std::uint32_t a, std::uint32_t b) {
    ui::Message message;  // bytes 1..11 uninitialized, as in the original
    message.type = ui::message_type::kCommand;
    message.command = a;
    message.argument = b;
    return self->QueueMessage(message);
}

S3RE_HOOK(0x00416f10, CScreenGroup_AddChild, decltype(&CScreenGroup_AddChild), Original_CScreenGroup_AddChild, CScreenGroup_AddChild);
S3RE_HOOK(0x00416fe0, CScreenGroup_RemoveChild, decltype(&CScreenGroup_RemoveChild), Original_CScreenGroup_RemoveChild, CScreenGroup_RemoveChild);
S3RE_HOOK(0x00417920, CScreenGroup_PushModal,decltype(&CScreenGroup_PushModal), Original_CScreenGroup_PushModal, CScreenGroup_PushModal);
S3RE_HOOK(0x00416140, CScreenElement_PostCommand, decltype(&CScreenElement_PostCommand), Original_CScreenElement_PostCommand,
          CScreenElement_PostCommand);

}  // namespace s3re::game
