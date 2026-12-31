#pragma once

// Numbers and texts put into a text by a format ("%u", "%s", "%02x"), and read from one.

#include <cstdarg>
#include <cstdint>
#include <string>
#include <type_traits>

namespace s3re::msvc6 {

// sprintf as the game's texts need it, whose formats come from its files and from players (names): %d %i %u %x %X %c %s
// and %f, with flags, width, precision, `h`, `l` and "I64". Any other letter after a % writes nothing. A null text
// is "(null)", the decimal sign the user's. Returns the length.
std::int32_t FormatText(char* buffer, const char* format, std::va_list arguments);

std::int32_t FormatArguments(char* buffer, const char* format, ...);

template <typename... Args>
int Sprintf(char* buffer, const char* format, Args... args) {
    static_assert((... && std::is_scalar_v<Args>), "pass numbers and plain pointers");
    return FormatArguments(buffer, format, args...);
}

// The number a text starts with, after spaces: false (and `number` as it was) without one. Too large a number wraps at 32 bits.
bool ReadNumber(const char* text, std::int32_t* number);
// The same, 0 without one (atoi).
std::int32_t NumberOf(const char* text);

std::string HexText(std::uint32_t number);  // small letters, no zeros in front

}  // namespace s3re::msvc6
