#pragma once

// The game's own sprintf (0x61f27e, statically linked MSVC 6.0 CRT).

#include "game/call.h"

#include <type_traits>

namespace s3re::msvc6 {

void __cdecl Crt_sprintf();  // msvc6/crt_format.cpp (naked, passes its arguments on)

template <typename... Args>
int Sprintf(char* buffer, const char* format, Args... args) {
    static_assert((... && std::is_scalar_v<Args>), "pass numbers and plain pointers");
    return S3RE_CALL_AS(0x0061f27e, Crt_sprintf, int(__cdecl*)(char*, const char*, ...))(buffer, format, args...);
}

}  // namespace s3re::msvc6
