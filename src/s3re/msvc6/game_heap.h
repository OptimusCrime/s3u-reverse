#pragma once

// The game's own operator new (0x61efb9) and operator delete (0x61e4ef),
// statically linked MSVC 6.0 CRT code in S3.EXE. Replacements call them
// where the original does, so memory comes from (and goes back to) the
// game's heap; the emulator tests model them as a bump allocator and
// compare the calls.

#include "game/call.h"

#include <cstdint>

namespace s3re::msvc6 {

// Our replacements (msvc6/crt_heap.cpp); operator delete is a naked
// function, so it is called with an explicit type.
void* __cdecl Crt_OperatorNew(std::uint32_t size);
void Crt_OperatorDelete();

inline S3RE_CODE_CONSTANT std::uintptr_t kOperatorNew = S3RE_CODE(0x0061efb9, Crt_OperatorNew);
inline S3RE_CODE_CONSTANT std::uintptr_t kOperatorDelete = S3RE_CODE(0x0061e4ef, Crt_OperatorDelete);

inline void* GameOperatorNew(std::uint32_t size) {
    return S3RE_CALL(kOperatorNew, Crt_OperatorNew)(size);
}

// EAX after the call (some originals return it unchanged).
inline std::uint32_t GameOperatorDelete(void* block) {
    return S3RE_CALL_AS(kOperatorDelete, Crt_OperatorDelete, std::uint32_t(__cdecl*)(void*))(block);
}
inline std::uint32_t GameOperatorDelete(std::uintptr_t block) {
    return GameOperatorDelete(reinterpret_cast<void*>(block));
}

}  // namespace s3re::msvc6
