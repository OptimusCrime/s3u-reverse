// The upper-case copies the lobby compares names and commands with
// (0x444580).

#include "game/ui/upper_case.h"
#include "msvc6/characters.h"
#include "registration.h"

#include <cstdint>
#include <string>

namespace s3re::game::ui {

S3RE_FUNCTION(0x00444580, UpperCase);

// Purpose: A text in capital letters, to compare names and chat commands
// without regard to case.
msvc6::String UpperCase(const msvc6::String& text) {
    std::string upper(text.ptr != nullptr ? text.ptr : "", text.len);
    for (char& c : upper) {
        c = msvc6::UpperCaseOf(c);
    }
    msvc6::String result;
    result.FromChars(upper.data(), static_cast<std::uint32_t>(upper.size()));
    return result;
}

}  // namespace s3re::game::ui
