// Enabling a group of controls and the dialog's Tab / Enter / Escape keys
// (Dirk\dialog.cpp, wip/dialog-r12). Layouts in re/ui_classes.md.
//
// Both walk a CScreenGroup's children (WCValOrderedVector<CScreenElement*>,
// +0x44 of the group: data +8, capacity +0xc, filled +0x10, length +0x14)
// through two inlined variants of its checked operator[] (the library's
// error hook calls of the empty 0x59f200 are left out):
// - "called resize": as list_view_access.h's bare variant, with the pointer
//   vector's resize 0x429a00;
// - "inlined resize": the same, except that an empty vector without
//   capacity is resized inline: n = filled clamped to at most 1 (signed),
//   operator new(4) (null: index 0 at once, no slot call), the first n
//   pointers copied, operator delete(old data), filled = n, data = the
//   block, capacity = 1, a length above 1 clamped to 1 (dead: the vector is
//   empty here); then the vector's slot 1 with 0, length 1, index 0.
//
// CGroupControl::SetEnabled (0x0041a680; vtable 0x655e64 slot 0): thiscall
//   (bool, as a dword) ret 4: CControl::SetEnabled 0x418810, then for each
//   child (index i < length, re-read, unsigned): when dynamic_cast<CControl*>
//   (__RTDynamicCast 0x61f9f0 from CScreenElement 0x6976a0 to CControl
//   0x697cb8) of child [i] ("called resize") is not null, the cast is made
//   again on child [i] ("inlined resize") and that control's slot 0
//   (SetEnabled) gets the dword. EAX: left over, the callers are virtual
//   calls that ignore it.
// CDialog::OnKeyDown (0x00427940; slot 17 through CDialog::vf17_subc4_thunk;
//   this = the dialog + 0xc4): (message by value, 5 dwords) ret 14h; the key
//   is the byte at +4. Escape (0x1b) clicks the cancel button (this - 8,
//   CButton::Click 0x41a9b0) and Enter (0x0d) the default button (this -
//   0xc) when there is one; AL = 1. Tab (9): with children (length this -
//   0x6c), the focused child's index: when there is a focused child (this -
//   0x64) the vector's slot 3 (find: &focus pointer, 1, &index) gives it
//   (0 from it: -1), otherwise -1. Then from that start, forwards (the
//   message's byte +1 bit 0 clear) or backwards, index = (index + 1) or
//   (length + index - 1), modulo the length (unsigned; the length re-read
//   each step); reaching the last index with a start of -1 makes the start
//   0. Each child [index] ("called resize") is asked by its slot 5 (accepts
//   the focus, AL); the first that does gets the focus (slot 3 with 0) on
//   child [index] ("inlined resize") unless it is the start; back at the
//   start without one, nothing. AL = 1 for Tab, Enter and Escape, 0 for any
//   other key (upper bytes left over: mask 0xff).

#include "watcom/vector_base.h"
#include "game/call.h"
#include "game/ui/controls_layout.h"
#include "game/ui/list_view_access.h"
#include "game/ui/ui_message.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::list_view;  // NOLINT: Field, Slot, Thiscall0/1, InlineIndex, DynamicCast

S3RE_CODE_CONSTANT std::uintptr_t kControlSetEnabled = S3RE_CODE(0x00418810, CControl_SetEnabled);  // CControl::SetEnabled (ours)
S3RE_CODE_CONSTANT std::uintptr_t kPtrVectorResize = S3RE_CODE(0x00429a00, PtrVector_Resize);    // watcom::PtrVector::resize (ours)
S3RE_CODE_CONSTANT std::uintptr_t kButtonClick = S3RE_CODE(0x0041a9b0, CButton_Click);        // CButton::Click (ours)

constexpr std::uint8_t kKeyTab = 9;
constexpr std::uint8_t kKeyEnter = 0x0d;
constexpr std::uint8_t kKeyEscape = 0x1b;

// The child at `index`, the index checked in the "called resize" and the
// "inlined resize" variant (see the header).
ui::CScreenElement* ChildCalled(ui::ChildVector& children, std::uint32_t index) {
    const std::uint32_t at = InlineIndex(*children.Plain(), static_cast<std::int32_t>(index),
                                         watcom::PointerVectorResize(), Resize::kBare);
    return children[at];
}
ui::CScreenElement* ChildInlined(ui::ChildVector& children, std::uint32_t index) {
    const std::uint32_t at = InlineIndexNewBlock(children, static_cast<std::int32_t>(index));
    return children[at];
}

ui::CControl* AsControl(ui::CScreenElement* element) {
    return msvc6::DynamicCast<ui::CControl>(element, type_descriptor::kCScreenElement, type_descriptor::kCControl);
}

}  // namespace

// Purpose: Enables or disables a control group (a list, a dropdown) together
// with every control in it.
void __fastcall CGroupControl_SetEnabled(ui::CGroupControl* self, void*, std::uint32_t enabled) {
    self->CControl::SetEnabled(enabled);
    for (std::uint32_t i = 0; i < self->children->length; ++i) {
        if (AsControl(ChildCalled(*self->children, i)) != nullptr) {
            AsControl(ChildInlined(*self->children, i))->SetEnabled(enabled);
        }
    }
}

// ui::Message: game/ui/ui_message.h.

namespace {

// Tab: the focus to the next (or previous) child that takes it
// (0x427989..0x427b74).
void MoveFocus(ui::CDialog* self, bool backwards) {
    ui::ChildVector& children = *self->children;
    if (children.length == 0) {
        return;
    }
    std::uint32_t start = 0xffffffffu;
    if (self->focus != 0 && children.length > 0) {
        std::int32_t found = 0;
        if (children.Find(&self->focus, ui::kFindChildMode, &found) != 0) {
            start = static_cast<std::uint32_t>(found);
        }
    }
    std::uint32_t index = start;
    for (;;) {
        const std::uint32_t count = children.length;
        index = (backwards ? count + index - 1 : index + 1) % count;
        if (index == count - 1 && start == 0xffffffffu) {
            start = 0;
        }
        if (static_cast<std::uint8_t>(ChildCalled(children, index)->AcceptsFocus()) != 0) {
            break;
        }
        if (index == start) {
            return;
        }
    }
    if (index == start) {
        return;
    }
    ChildInlined(children, index)->SetFocus(nullptr);
}

void ClickIfSet(CButton* button) {
    if (button != nullptr) {
        button->Click();
    }
}

}  // namespace

// Purpose: A dialog's keys: Tab moves the focus between its controls (Shift
// probably backwards), Enter presses the default button, Escape the cancel
// button.
std::uint32_t __fastcall CDialog_OnKeyDown(ui::ElementThis<ui::CDialog>* self, void*, ui::Message message) {
    auto* const dialog = ui::ObjectFromElement<ui::CDialog>(self);
    switch (message.key) {
    case kKeyTab:
        MoveFocus(dialog, (message.flags & 1) != 0);
        return 1;
    case kKeyEnter:
        ClickIfSet(dialog->default_button);
        return 1;
    case kKeyEscape:
        ClickIfSet(dialog->cancel_button);
        return 1;
    default:
        return 0;
    }
}

using SetEnabledFn = void(__fastcall*)(ui::CGroupControl* self, void* edx, std::uint32_t enabled);

S3RE_HOOK(0x0041a680, CGroupControl_SetEnabled, decltype(&CGroupControl_SetEnabled), Original_CGroupControl_SetEnabled,
          CGroupControl_SetEnabled);
using DialogKeyFn = decltype(&CDialog_OnKeyDown);
S3RE_HOOK(0x00427940, CDialog_OnKeyDown, DialogKeyFn, Original_CDialog_OnKeyDown, CDialog_OnKeyDown);

}  // namespace s3re::game
