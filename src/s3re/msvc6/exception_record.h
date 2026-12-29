#pragma once

// Documented exceptions (docs/reimplementation_notes.md, "Documented
// exceptions"): the registers of a CONTEXT are numbers, also those that hold
// an address. The helper does one conversion and nothing else; tools/idiomatic.py counts their calls as "documented exception".

#include "common/word_size.h"

#include <cstdint>

namespace s3re::msvc6 {

// Purpose: the memory a register of a CONTEXT points at (Eip, Esp).
__forceinline const std::uint8_t* ContextPointer(std::uintptr_t registerValue) noexcept {
    return reinterpret_cast<const std::uint8_t*>(registerValue);
}

}  // namespace s3re::msvc6
