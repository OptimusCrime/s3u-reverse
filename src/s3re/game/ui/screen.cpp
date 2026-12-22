// CScreen's construction and its message queue's insert (Dirk\dialog.cpp;
// layouts in re/ui_classes.md and screen_element_layout.h).
// All thiscall; a real C++ class with the virtual base CScreenElement
// (msvc6/virtual_base.h).
//
// CScreen::CScreen (0x00417d10): (most derived) ret 4: most derived: vbptr
//   = 0x655c98, CScreenElement() on +0x98. CScreenGroup({0, 0, 800, 600},
//   0); the message queue at +0x7c (+0x80..+0x90 = 0, vtable 0x655c8c);
//   vtables 0x655c80 / 0x655bfc, vtordisp vbtable[1] - 0x94; then the
//   queue's +4 (+0x80) = 127. EAX = this.
// WCValSList<MsgConsole>::NewLink (0x00429900): (const message*) ret 4: a
//   0x18-byte link from the list's allocator (+0x10, called with ECX =
//   0x18) or operator new; next = 0, the 5 message dwords copied. EAX = the
//   link (0 when out of memory).
// CScreen::PostMessage (0x00417fa0, vtable slot 31): (message by value) ret
//   0x14: the queue is at this - 0x1c: NewLink, WCIsvList::insert 0x60b430
//   and the queue's last link (+8) = the new link; EAX = insert's. Out of
//   memory: the queue's error handler 0x59f200 (an empty function); EAX =
//   0.
//
// Unwinding (b2-part4): when a callee throws, the original's EH frames
// destroy what was built, newest first, and the virtual base (~CScreenElement
// 0x4156b0) only when this constructor built it (most derived). Here: only
// the base.

#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/vtables.h"
#include "hooks.h"
#include "game/ui/screen_message_link.h"
#include "game/ui/ui_message.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "watcom/error_hook.h"
#include "watcom/isv_slist.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kAllExceptions = 127;
constexpr LONG kScreenWidth = 800;   // a screen's rect: the menu resolution
constexpr LONG kScreenHeight = 600;
constexpr std::uint32_t kLinkBytes = sizeof(ui::MessageLink);
constexpr std::uintptr_t kNewLink = 0x00429900;               // WCValSList<MsgConsole>::NewLink (ours)

}  // namespace

using ui::Message;      // by value: five words (game/ui/ui_message.h)
using ui::MessageLink;

namespace {

constexpr RECT kWholeScreen{0, 0, kScreenWidth, kScreenHeight};

}  // namespace

// Builds a screen: an 800 x 600 group with an empty message queue.
ui::CScreen::CScreen()
    : CScreenElement(S3RE_ORIGINAL_VBTABLE(this, kVbptrOffset, kCScreen)), CScreenGroup(&kWholeScreen) {
    S3RE_PART_FUNCTION("@CScreen_ConstructPart@12");
    auto* const queue = ::new (messages.get()) watcom::WCQueue<Message>();
    S3RE_ORIGINAL_VTABLE(this, kCScreen);
    S3RE_ORIGINAL_VTABLE(Element(), kCScreen_element);
    queue->exceptions = kAllExceptions;
}

extern "C" ui::CScreen* __fastcall CScreen_ConstructPart(ui::CScreen* self, void* edx, std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds a screen (a whole menu page): an 800 x 600 group with an
// empty message queue.
s3re::game::ui::CScreen* __fastcall CScreen_Construct(ui::CScreen* screen, void*, std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(screen, mostDerived, KeptWords::kAll,
                                      [&] { return CScreen_ConstructPart(screen, nullptr, mostDerived); });
}

// Purpose: Allocates a link of a screen's message queue holding a copy of
// the message.
MessageLink* __fastcall MsgConsoleList_NewLink(watcom::IsvSList* self, void*, const Message* message) {
    MessageLink* link = self->allocator != nullptr
                            ? static_cast<MessageLink*>(self->allocator(kLinkBytes))
                            : static_cast<MessageLink*>(msvc6::GameOperatorNew(kLinkBytes));
    if (link != nullptr) {
        link->next = nullptr;
        std::memcpy(link->message, message, sizeof(link->message));
    }
    return link;
}

// Purpose: Queues a UI message on a screen (handled on its next update).
std::uint32_t __fastcall CScreen_PostMessage(ui::ElementThis<ui::CScreen>* self, void*, Message message) {
    auto* const screen = ui::ObjectFromElement<ui::CScreen>(self);
    watcom::IsvSList* const queue = screen->messages.get();
    MessageLink* const added = S3RE_CALL(kNewLink, MsgConsoleList_NewLink)(queue, nullptr, &message);
    if (added == nullptr) {
        watcom::ErrorHook(queue);
        return 0;
    }
    auto* const link = reinterpret_cast<watcom::SLink*>(added);  // (its next is a link's)
    const std::uint32_t result = queue->Insert(link);
    queue->last = link;
    return result;
}

using ScreenConstructFn = decltype(&CScreen_Construct);
S3RE_HOOK(0x00417d10, CScreen_Construct, ScreenConstructFn, Original_CScreen_Construct, CScreen_Construct);
using NewLinkFn = decltype(&MsgConsoleList_NewLink);
S3RE_HOOK(0x00429900, MsgConsoleList_NewLink, NewLinkFn, Original_MsgConsoleList_NewLink, MsgConsoleList_NewLink);
using PostMessageFn = decltype(&CScreen_PostMessage);
S3RE_HOOK(0x00417fa0, CScreen_PostMessage, PostMessageFn, Original_CScreen_PostMessage, CScreen_PostMessage);

}  // namespace s3re::game
