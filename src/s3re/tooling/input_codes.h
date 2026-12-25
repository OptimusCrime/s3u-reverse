#pragma once

// The numbers of the window messages and keys that scripted input sends (input_inject.h).

#include <cstdint>

namespace s3re::tooling {

// Messages.
constexpr unsigned kKeyDownMessage = 0x100;
constexpr unsigned kKeyUpMessage = 0x101;
constexpr unsigned kCharacterMessage = 0x102;
constexpr unsigned kMouseMoveMessage = 0x200;
constexpr unsigned kLeftDownMessage = 0x201;
constexpr unsigned kLeftUpMessage = 0x202;
constexpr unsigned kLeftDoubleMessage = 0x203;
constexpr unsigned kRightDownMessage = 0x204;
constexpr unsigned kRightUpMessage = 0x205;

// The buttons held, in a mouse message.
constexpr std::uint32_t kLeftHeld = 1;
constexpr std::uint32_t kRightHeld = 2;

// Keys; letters and digits have their character's number.
constexpr unsigned kBackspaceKey = 8;
constexpr unsigned kTabKey = 9;
constexpr unsigned kEnterKey = 13;
constexpr unsigned kShiftKey = 16;
constexpr unsigned kControlKey = 17;
constexpr unsigned kAltKey = 18;
constexpr unsigned kEscapeKey = 27;
constexpr unsigned kSpaceKey = 32;
constexpr unsigned kEndKey = 35;
constexpr unsigned kHomeKey = 36;
constexpr unsigned kLeftKey = 37;
constexpr unsigned kUpKey = 38;
constexpr unsigned kRightKey = 39;
constexpr unsigned kDownKey = 40;
constexpr unsigned kDeleteKey = 46;
constexpr unsigned kAddKey = 107;
constexpr unsigned kSubtractKey = 109;
constexpr unsigned kF1Key = 112;

}  // namespace s3re::tooling
