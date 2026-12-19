#pragma once

// The game's own sprintf (0x61f27e, statically linked MSVC 6.0 CRT).

#include "game/call.h"

#include <type_traits>

namespace s3re::msvc6 {

std::int32_t __cdecl Crt_sprintf(char* buffer, const char* format, ...);  // msvc6/crt_format.cpp (naked, passes its arguments on)

template <typename... Args>
int Sprintf(char* buffer, const char* format, Args... args) {
    static_assert((... && std::is_scalar_v<Args>), "pass numbers and plain pointers");
    return S3RE_CALL(0x0061f27e, Crt_sprintf)(buffer, format, args...);
}

}  // namespace s3re::msvc6
