#pragma once

// Views of the UI's 20-byte input message (game/ui/ui_message.h) that some
// message handlers are declared with, taken by value. In a header so that
// other files can declare those handlers (the this-adjusting thunks name
// them through S3RE_CALL, standalone stage 3 step 2; msvc6/thunk_callees.h).
// Each keeps the name and fields of the file it came from.

#include <cstddef>
#include <cstdint>

namespace s3re::game {

#pragma pack(push, 1)
// A key message as CDialog::OnKeyDown (0x427940) reads it
// (ui/ui_dialog_focus.cpp).
struct DialogKeyMessage {
    std::uint8_t type;     // 0x00
    std::uint8_t flags;    // 0x01 bit 0: backwards (probably Shift)
    std::uint8_t pad02[2];
    std::uint8_t key;      // 0x04 the virtual key
    std::uint8_t pad05[3];
    std::uint32_t rest[3];
};

// A key message as CEditControl::OnKeyDown / OnChar read it
// (ui/ui_edit_text.cpp).
struct KeyMessage {
    std::uint8_t type;  // 0x00
    std::uint8_t pad01[3];
    std::int8_t key;    // 0x04 the virtual key
    std::uint8_t pad05[3];
    std::uint32_t rest[3];
};
#pragma pack(pop)
static_assert(sizeof(DialogKeyMessage) == 0x14);
static_assert(sizeof(KeyMessage) == 0x14);

// A mouse message as the list view's handlers read it
// (ui/ui_list_view_setters.cpp).
struct ListMessage {
    std::uint32_t unk00[2];
    std::uint16_t x;  // +0x08
    std::uint16_t y;  // +0x0a
    std::uint32_t unk0c[2];
};
static_assert(sizeof(ListMessage) == 20);

// The message as five words, as the control classes pass it on
// (ui/controls.cpp, where it is called Message).
struct ControlMessage {
    std::uint32_t words[5];
};
static_assert(sizeof(ControlMessage) == 20);

}  // namespace s3re::game
