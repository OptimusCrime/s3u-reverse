#pragma once

// The system's own printf (at most 1024 characters), which the game uses for
// the player's commands.

namespace s3re {

// Returns how many characters it wrote, without the zero.
int FormatShortText(char* text, const char* format, ...);  // portable/system/text_format.cpp

}  // namespace s3re
