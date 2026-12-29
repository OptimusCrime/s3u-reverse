#pragma once

// The game's own operator new (0x61efb9) and operator delete (0x61e4ef),
// statically linked MSVC 6.0 CRT code in S3.EXE. Replacements call them
// where the original does, so memory comes from (and goes back to) the
// game's heap; the emulator tests model them as a bump allocator and
// compare the calls.

#include "game/call.h"

#include <cstdint>

namespace s3re::msvc6 {

// Our replacements (msvc6/crt_heap.cpp; operator delete is a naked
// function with its real type).
void* Crt_OperatorNew(std::uint32_t size);
std::uint32_t Crt_OperatorDelete(void* block);

inline void* GameOperatorNew(std::uint32_t size) {
    return Crt_OperatorNew(size);
}

// EAX after the call (some originals return it unchanged).
inline std::uint32_t GameOperatorDelete(void* block) {
    return Crt_OperatorDelete(block);
}

}  // namespace s3re::msvc6
