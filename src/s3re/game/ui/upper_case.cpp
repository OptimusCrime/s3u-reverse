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
std::string UpperCase(const std::string& text) {
    std::string upper = text;
    for (char& c : upper) {
        c = msvc6::UpperCaseOf(c);
    }
    return upper;
}

}  // namespace s3re::game::ui
