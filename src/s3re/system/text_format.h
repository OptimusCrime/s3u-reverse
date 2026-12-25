#pragma once

// The system's own printf (at most 1024 characters), which the game uses for
// the player's commands.

#include "game/globals.h"

namespace s3re {

// Returns how many characters it wrote, without the zero.
template <typename... Values>
int FormatShortText(char* text, const char* format, Values... values) {
    return game::g_importWsprintfA.get()(text, format, values...);
}

}  // namespace s3re
