#pragma once

// Documented exception (user decision 2026-12-19, standalone stage 4): the
// allocator byte of an MSVC 6.0 string taken from a leftover register or a
// reused stack slot.
//
// Byte +0 of a std::string (msvc6::String::allocator) is its empty
// allocator object. The original never reads it, but MSVC 6.0 fills it from
// wherever the allocator argument happens to live: a register or stack slot
// that still holds a pointer (the low byte of an argument's slot, the high
// byte left by a `push ecx` of `this`, ...). The byte is part of the
// game's memory (copied, compared by our tests and the emulator specs), so
// our code stores the same byte, which means taking one byte of a pointer's
// value. That is the only thing this helper does; the cast it needs is
// forced by the original's memory, not unfinished typing.
// docs/reimplementation_notes.md ("Allocator bytes of MSVC 6.0 strings",
// "Documented exceptions") describes the idiom and lists where it is used;
// tools/idiomatic.py counts its calls as "documented exception".

#include <cstdint>

namespace s3re::msvc6 {

// Which byte of the leftover pointer the original's code reads.
enum class LeftoverByte : std::uint32_t {
    Low = 0,   // the slot or register itself (`mov [esp+N], al`, a byte read of the argument's slot)
    High = 3,  // [slot+3]: the top byte of the pointer (e.g. the frame byte filled by `push ecx`)
};

// Purpose: the allocator byte an MSVC 6.0 string gets from a leftover
// pointer: one byte of the pointer's value.
__forceinline std::uint8_t AllocatorByteFrom(const void* leftover, LeftoverByte byte = LeftoverByte::Low) noexcept {
    return static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(leftover) >> (8 * static_cast<std::uint32_t>(byte)));
}

}  // namespace s3re::msvc6
