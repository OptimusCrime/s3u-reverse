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

#include "watcom/isv_slist.h"
#include "game/call.h"
#include "game/ui/ui_message.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
struct IsvSList;
struct SLink;
// watcom/isv_slist.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).

namespace {

constexpr std::uintptr_t kHasQueuedMessages = 0x00417f50;  // CScreen::HasQueuedMessages (ours)
constexpr std::uintptr_t kListGet = 0x0060b500;            // WCIsvSListBase::get(index)
constexpr std::uintptr_t kElementOnMessage = 0x00415850;   // CScreenElement::OnMessage (ours)

using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);

// The message as five words (by value): game/ui/ui_message.h.
using Message = ui::Message;

watcom::SLink* TakeFirst(watcom::IsvSList& list) {
    return list.Get(0);
}

std::uint32_t DeleteLink(watcom::IsvSList& list, watcom::SLink* link) {
    return list.DestroyLink(link);
}

std::uint8_t HasQueued(const ui::CScreen* screen) {
    return static_cast<std::uint8_t>(  // the callers read AL only
        screen->HasQueuedMessages());
}

// Takes the first queued message out into `message`; false (message
// untouched) when the queue had no link.
bool TakeMessage(watcom::IsvSList& queue, Message& message) {
    watcom::SLink* const link = TakeFirst(queue);
    if (link == nullptr) {
        return false;
    }
    std::memcpy(&message, &link->data, sizeof(message));
    DeleteLink(queue, link);
    return true;
}

std::uint32_t Dispatch(ui::CScreenElement* element, const Message& message) {
    return element->CScreenElement::OnMessage(ui::AsMessage(message));
}

}  // namespace

using ProcessFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using PopModalFn = std::uint32_t(__fastcall*)(ui::CScreenGroup* self, void* edx, std::uint32_t child);

// Purpose: Handles one message the screen's elements posted (one per call
// from the UI loop).
void __fastcall CScreen_ProcessQueuedMessage(ui::CScreen* self, void*) {
    const std::uint32_t queued =
        self->HasQueuedMessages();
    if (static_cast<std::uint8_t>(queued) == 0) {
        return;
    }
    Message message;  // uninitialized when the queue has no link (as the original; can't happen)
    TakeMessage(*self->messages.get(), message);
    Dispatch(self->Element(), message);
}

// Purpose: A screen's message handler: first the messages its elements
// posted, then the new one.
std::uintptr_t __fastcall CScreen_OnMessage(ui::ElementThis<ui::CScreen>* self, void*, Message message) {
    ui::CScreen* const screen = ui::ObjectFromElement(self);  // the element place - 0x98
    std::uint32_t result = 0;
    while (HasQueued(screen) != 0) {
        Message queued = message;  // a null link hands over the argument
        TakeMessage(*screen->messages.get(), queued);
        result = Dispatch(screen->Element(), queued);
    }
    result = Dispatch(screen->Element(), message);
    return result;
}

// Purpose: Ends a modal child (dialog): restores the input capture and
// focus saved by PushModal and removes the child if PushModal added it.
void __fastcall CScreenGroup_PopModal(ui::CScreenGroup* self, void*, s3re::game::ui::CScreenElement* child) {
    ui::CScreenElement* captured = nullptr;
    if (watcom::SLink* const link = TakeFirst(*self->saved_captured.get()); link != nullptr) {
        captured = static_cast<ui::CScreenElement*>(link->element);
        DeleteLink(*self->saved_captured.get(), link);
    }
    self->captured = captured;

    if (watcom::SLink* const link = TakeFirst(*self->saved_added.get()); link != nullptr) {
        const auto added = static_cast<std::uint8_t>(link->data);
        DeleteLink(*self->saved_added.get(), link);
        if (added != 0) {
            self->RemoveChild(child);
        }
    }

    watcom::SLink* const link = TakeFirst(*self->saved_focus.get());
    if (link == nullptr) {
        return;
    }
    auto* const focus = static_cast<ui::CScreenElement*>(link->element);
    DeleteLink(*self->saved_focus.get(), link);
    if (focus == nullptr) {
        return;
    }
    focus->SetFocus(nullptr);
}

S3RE_HOOK(0x00417df0, CScreen_ProcessQueuedMessage, decltype(&CScreen_ProcessQueuedMessage), Original_CScreen_ProcessQueuedMessage,
          CScreen_ProcessQueuedMessage);
using OnMessageFn = decltype(&CScreen_OnMessage);
S3RE_HOOK(0x00417e70, CScreen_OnMessage, OnMessageFn, Original_CScreen_OnMessage, CScreen_OnMessage);
S3RE_HOOK(0x00417a30, CScreenGroup_PopModal,decltype(&CScreenGroup_PopModal), Original_CScreenGroup_PopModal, CScreenGroup_PopModal);

}  // namespace s3re::game
