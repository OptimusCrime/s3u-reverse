#pragma once

// The game's own C++ throw (_CxxThrowException, 0x61f027, statically linked
// MSVC 6.0 CRT). `object` is the address of the thrown value (for a thrown
// pointer: of the variable holding it), `throwInfo` the type's record
// (throw_info in game/vtables.h). Does not return; a test's stand-in may.

#include "game/call.h"

#include <cstdint>

namespace s3re::msvc6 {

struct ThrowInfo;  // msvc6/exception_data.h

void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp

inline void ThrowObject(void* object, const ThrowInfo* throwInfo) {
    S3RE_CALL(0x0061f027, Crt_CxxThrowException)(object, throwInfo);
}

}  // namespace s3re::msvc6
