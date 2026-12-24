#pragma once

// Documented exceptions (docs/reimplementation_notes.md, "Documented
// exceptions"): EXCEPTION_RECORD::ExceptionInformation is an array of
// numbers, in which a C++ throw passes two pointers (the thrown object and
// its throw info), and the registers of a CONTEXT are numbers, also those
// that hold an address. Each helper does one conversion and nothing else; tools/idiomatic.py counts their calls as "documented exception".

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

// Purpose: the memory a register of a CONTEXT points at (Eip, Esp).
__forceinline const std::uint8_t* ContextPointer(std::uint32_t registerValue) noexcept {
    return reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(registerValue));
}

}  // namespace s3re::msvc6
