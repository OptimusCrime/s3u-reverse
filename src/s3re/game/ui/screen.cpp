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
// CScreen::QueueMessage (0x00417fa0, vtable slot 31): (message by value) ret
//   0x14: the message goes to the end of the queue. EAX = how many wait.
//
// Unwinding (b2-part4): when a callee throws, the original's EH frames
// destroy what was built, newest first, and the virtual base (~CScreenElement
// 0x4156b0) only when this constructor built it (most derived). Here: only
// the base.

#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/strings.h"
#include "registration.h"
#include "game/ui/ui_message.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::int32_t kScreenWidth = 800;  // a screen's rect: the menu resolution
constexpr std::int32_t kScreenHeight = 600;

}  // namespace

using ui::Message;  // by value: five words (game/ui/ui_message.h)

namespace {

constexpr PixelRect kWholeScreen{0, 0, kScreenWidth, kScreenHeight};

}  // namespace

// Builds a screen: an 800 x 600 group with an empty message queue.
ui::CScreen::CScreen() : CScreenGroup(&kWholeScreen) {}

// Purpose: Queues a UI message on a screen (handled on its next update).
std::uint32_t ui::CScreen::QueueMessage(Message message) {
    messages.push_back(message);
    return static_cast<std::uint32_t>(messages.size());
}

S3RE_METHOD(0x00417d10, ui::CScreen::CScreen);
S3RE_METHOD(0x00417fa0, ui::CScreen::QueueMessage);

}  // namespace s3re::game
