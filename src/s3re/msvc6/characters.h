#pragma once

// Characters and texts of 8 bits (the system's code page, 1252 in the portable program) and of 16.

#include <string>
#include <string_view>

namespace s3re::msvc6 {

char16_t WideCharacter(char c);
std::u16string WideText(std::string_view text);
std::string NarrowText(std::u16string_view text);  // '?' for a character the code page doesn't have

char UpperCaseOf(char c);

// Whether a key types something into a text.
bool IsPrintable(char16_t c);

}  // namespace s3re::msvc6
