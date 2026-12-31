#pragma once

// The game's texts are std::string (bytes in the system's code page) and std::u16string.

#include "msvc6/string.h"
#include "msvc6/wstring.h"

namespace s3re::game {

// A C text that may be missing: then the empty one.
template <class Char>
const Char* OrEmpty(const Char* text) {
    static constexpr Char kEmpty[1] = {};
    return text != nullptr ? text : kEmpty;
}

// Between 8-bit and 16-bit texts, as the C library converts them (framework/wide_strings.cpp). A 0 character inside a
// text would never end.
msvc6::String WideToNarrowString(const msvc6::WString& source);
msvc6::WString NarrowToWideString(const msvc6::String& source);

// Without the spaces at its start and end.
inline void TrimSpaces(msvc6::String& text) {
    while (!text.empty() && text.front() == ' ') {
        text.erase(0, 1);
    }
    while (!text.empty() && text.back() == ' ') {
        text.pop_back();
    }
}

// At most four spaces in a row.
inline void ShortenSpaceRuns(msvc6::String& text) {
    for (;;) {
        const std::size_t at = text.find("     ");
        if (at == msvc6::String::npos) {
            return;
        }
        text = text.substr(0, at) + text.substr(at + 1);
    }
}

}  // namespace s3re::game
