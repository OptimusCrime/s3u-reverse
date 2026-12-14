#pragma once

// The UI's input message (CScreenElement's message handlers take it by
// value, 20 bytes): the type screen_element.cpp's handlers (CControl::
// OnLButtonDown 0x418380, OnMouseEnter/Leave, CScreenElement::OnMessage,
// ...) are declared with, in a header so that other files can call them
// (S3RE_CALL, game/call.h). It is in namespace ui because several ui files
// have their own `Message` view of the same 20 bytes (five dwords) in an
// anonymous namespace; AsMessage converts such a view.

#include <bit>
#include <cstddef>
#include <cstdint>

namespace s3re::game::ui {

struct Message {
    std::uint8_t type;       // +0x00 (1, 2, 3, 0x20, 0x30, 0x40: mouse messages, see WantsMessage)
    std::uint8_t unk01[7];
    std::uint16_t x;         // +0x08
    std::uint16_t y;         // +0x0a
    std::uint32_t unk0c[2];
};
static_assert(sizeof(Message) == 20);
static_assert(offsetof(Message, x) == 8 && offsetof(Message, y) == 0xa);

// The same 20 bytes from another file's view of the message.
template <typename View>
Message AsMessage(const View& view) {
    static_assert(sizeof(View) == sizeof(Message));
    return std::bit_cast<Message>(view);
}

}  // namespace s3re::game::ui
