#pragma once

// Documented exceptions (docs/reimplementation_notes.md, "Documented
// exceptions"): EXCEPTION_RECORD::ExceptionInformation is an array of
// numbers, in which a C++ throw passes two pointers (the thrown object and
// its throw info), and the registers of a CONTEXT are numbers, also those
// that hold an address. Each helper does one conversion and nothing else; tools/idiomatic.py counts their calls as "documented exception".

#include "common/word_size.h"

#include <cstdint>

namespace s3re::msvc6 {

// Purpose: a pointer read back from an exception record's parameters.
template <typename T>
__forceinline T* ExceptionPointer(std::uintptr_t parameter) noexcept {
    return reinterpret_cast<T*>(parameter);
}

// Purpose: a pointer as a parameter of an exception record.
__forceinline std::uintptr_t ExceptionParameterOf(const void* pointer) noexcept {
    return reinterpret_cast<std::uintptr_t>(pointer);
}

// A C++ exception's parameters (_CxxThrowException): the magic number, the
// thrown object, its throw info and, in 64 bits, where the program that threw
// is loaded.
#if S3RE_64BIT()
inline constexpr std::uint32_t kCxxParameterCount = 4;
#else
inline constexpr std::uint32_t kCxxParameterCount = 3;
#endif

// Purpose: the base of the offsets in a C++ exception's throw info
// (msvc6/exception_data.h; `parameters`: the record's ExceptionInformation).
// 0 in 32 bits, where the throw info holds plain pointers.
template <typename Parameter>
__forceinline std::uintptr_t ThrowImageBase([[maybe_unused]] const Parameter* parameters) noexcept {
#if S3RE_64BIT()
    return parameters[3];
#else
    return 0;
#endif
}

// Purpose: the memory a register of a CONTEXT points at (Eip, Esp).
__forceinline const std::uint8_t* ContextPointer(std::uintptr_t registerValue) noexcept {
    return reinterpret_cast<const std::uint8_t*>(registerValue);
}

}  // namespace s3re::msvc6
