#pragma once

// The arguments after a "..." on their way through the C runtime's formatting code, which hands them
// on by value and by address. In S3.EXE (and in Windows' 64-bit programs) such a list is a pointer
// into the arguments. Other systems have a structure or an array instead, which can't be handed on
// like that; there it travels inside a struct. The portable program uses the struct on Windows too.

#include <cstdarg>
#include <cstdint>
#include <type_traits>

namespace s3re::msvc6 {

#ifdef S3RE_PORTABLE
struct ArgumentList {
    std::va_list list;
};

inline ArgumentList ListOf(std::va_list arguments) {
    ArgumentList copy;
    va_copy(copy.list, arguments);
    return copy;
}
inline std::va_list& Inside(ArgumentList& arguments) { return arguments.list; }
#else
using ArgumentList = char*;

inline ArgumentList ListOf(std::va_list arguments) { return arguments; }
inline std::va_list& Inside(ArgumentList& arguments) { return arguments; }
#endif

// The next argument. Smaller integers were passed as int.
template <typename T>
T NextArgument(ArgumentList& arguments) {
    if constexpr (std::is_integral_v<T> && sizeof(T) < sizeof(int)) {
        return static_cast<T>(va_arg(Inside(arguments), int));
    } else {
        return va_arg(Inside(arguments), T);
    }
}

}  // namespace s3re::msvc6
