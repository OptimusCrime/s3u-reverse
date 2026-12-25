#pragma once

// Documented exceptions (docs/reimplementation_notes.md, "Documented
// exceptions"): the C runtime functions that hand a Win32 handle on as a
// number (_findfirst's search handle, _spawnv's process, _beginthreadex's
// thread) and its multibyte text type (unsigned char). Each helper does one
// conversion and nothing else; tools/idiomatic.py counts their calls as "documented exception".

#include <cstdint>

namespace s3re::msvc6 {

// Purpose: a Win32 handle (a pointer type) as the C runtime's number.
__forceinline std::intptr_t CrtHandleNumber(void* handle) noexcept {
    return reinterpret_cast<std::intptr_t>(handle);
}

// Purpose: the Win32 handle behind the C runtime's number.
__forceinline void* HandleOfCrtNumber(std::intptr_t number) noexcept {
    return reinterpret_cast<void*>(number);
}

// Purpose: a text as the C runtime's multibyte functions (_mbsrchr,
// _mbsnbcnt) take it.
__forceinline const unsigned char* MultibyteText(const char* text) noexcept {
    return reinterpret_cast<const unsigned char*>(text);
}

}  // namespace s3re::msvc6
