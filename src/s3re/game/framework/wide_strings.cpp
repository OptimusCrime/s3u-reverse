// Texts of the edit fields (16 bits) and all other texts (8 bits), made from each other.

#include "game/strings.h"
#include "msvc6/characters.h"
#include "registration.h"

#include <string>
#include <string_view>

namespace s3re::game {

S3RE_FUNCTION(0x0060b6a0, WideToNarrowString);
S3RE_FUNCTION(0x0060b840, NarrowToWideString);

namespace {

// The characters of a string, up to a zero.
template <typename Char>
std::basic_string_view<Char> UpToZero(const std::basic_string<Char>& text) {
    const std::basic_string_view<Char> all(text);
    return all.substr(0, all.find(Char{}));
}

}  // namespace

// Purpose: Converts a 16-bit text (an edit field's) to an 8-bit string.
std::string WideToNarrowString(const std::u16string& source) { return msvc6::NarrowText(UpToZero(source)); }

// Purpose: Converts an 8-bit string to a 16-bit text (for an edit field).
std::u16string NarrowToWideString(const std::string& source) { return msvc6::WideText(UpToZero(source)); }

}  // namespace s3re::game
