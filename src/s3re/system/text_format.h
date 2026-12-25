#pragma once

// The system's own printf (at most 1024 characters), which the game uses for
// the player's commands.

#ifndef S3RE_PORTABLE
#include "game/globals.h"
#endif

namespace s3re {

// Returns how many characters it wrote, without the zero.
#ifdef S3RE_PORTABLE
int FormatShortText(char* text, const char* format, ...);  // portable/system/text_format.cpp
#else
template <typename... Values>
int FormatShortText(char* text, const char* format, Values... values) {
    return game::g_importWsprintfA.get()(text, format, values...);
}
#endif

}  // namespace s3re
