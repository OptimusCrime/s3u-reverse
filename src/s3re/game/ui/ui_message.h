#pragma once

// The UI's input message (CScreenElement's message handlers take it by
// value, 20 bytes): the type screen_element.cpp's handlers (CControl::
// OnLButtonDown 0x418380, OnMouseEnter/Leave, CScreenElement::OnMessage,
// ...) are declared with.

#include <bit>
#include <cstddef>
#include <cstdint>

namespace s3re::game::ui {

struct Message {
    std::uint8_t type;       // +0x00 ui::message_type
    std::uint8_t flags;      // +0x01 a key message: bit 0 backwards (probably Shift)
    std::uint8_t unk02[2];
    std::uint8_t key;        // +0x04 a key message: the virtual key or the character
    std::uint8_t unk05[3];
    std::uint16_t x;         // +0x08 a mouse message: the position
    std::uint16_t y;         // +0x0a
    std::uint32_t command;   // +0x0c a command message: its id
    std::uint32_t argument;  // +0x10 and its argument
};
static_assert(sizeof(Message) == 20);
static_assert(offsetof(Message, x) == 8 && offsetof(Message, y) == 0xa);

#if S3RE_WITH_TESTS
// The tests fill and log messages as five dwords.
using MessageDwords = std::uint32_t[5];
inline MessageDwords& MessageWords(Message& message) { return reinterpret_cast<MessageDwords&>(message); }
inline const MessageDwords& MessageWords(const Message& message) {
    return reinterpret_cast<const MessageDwords&>(message);
}
#endif

// The same 20 bytes from another file's view of the message.
template <typename View>
Message AsMessage(const View& view) {
    static_assert(sizeof(View) == sizeof(Message));
    return std::bit_cast<Message>(view);
}

}  // namespace s3re::game::ui
