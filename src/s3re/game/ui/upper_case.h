#pragma once

#include "msvc6/string.h"

namespace s3re::game::ui {

// The text in capital letters (each byte by itself, in the code page).
msvc6::String UpperCase(const msvc6::String& text);  // 0x444580

}  // namespace s3re::game::ui
