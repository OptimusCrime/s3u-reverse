// CScreen: construction and its message queue's insert (the rest: ui_screen_queue.cpp).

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

// Queues a UI message on a screen (handled on its next update).
std::uint32_t ui::CScreen::QueueMessage(Message message) {
    messages.push_back(message);
    return static_cast<std::uint32_t>(messages.size());
}

S3RE_METHOD(0x00417d10, ui::CScreen::CScreen);
S3RE_METHOD(0x00417fa0, ui::CScreen::QueueMessage);

}  // namespace s3re::game
