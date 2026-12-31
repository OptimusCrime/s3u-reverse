// Texts of the edit fields (16 bits) and all other texts (8 bits), made from each other.

#include "game/call.h"
#include "msvc6/characters.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include "registration.h"

#include <cstdint>
#include <string>
#include <string_view>

namespace s3re::game {

msvc6::String* WideToNarrowString(msvc6::String* result, const msvc6::WString* source);
msvc6::WString* NarrowToWideString(msvc6::WString* result, const msvc6::String* source);

S3RE_FUNCTION(0x0060b6a0, WideToNarrowString);
S3RE_FUNCTION(0x0060b840, NarrowToWideString);

namespace {

// The characters of a string, up to a zero.
template <typename Char>
std::basic_string_view<Char> TextOf(const Char* text, std::uint32_t length) {
    const std::basic_string_view<Char> all(text, text != nullptr ? length : 0);
    return all.substr(0, all.find(Char{}));
}

}  // namespace

// Purpose: Converts a 16-bit text (an edit field's) to an 8-bit string.
msvc6::String* WideToNarrowString(msvc6::String* result, const msvc6::WString* source) {
    const msvc6::String text = msvc6::NarrowText(TextOf(source->ptr, source->len)).c_str();
    msvc6::detail::Clear(result);
    *result = text;
    return result;
}

// Purpose: Converts an 8-bit string to a 16-bit text (for an edit field).
msvc6::WString* NarrowToWideString(msvc6::WString* result, const msvc6::String* source) {
    const std::u16string wide = msvc6::WideText(TextOf(source->ptr, source->len));
    result->ptr = nullptr;
    result->len = 0;
    result->res = 0;
    result->AssignChars(wide.c_str(), static_cast<std::uint32_t>(wide.size()));
    return result;
}

}  // namespace s3re::game
