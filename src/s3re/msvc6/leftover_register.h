#pragma once

// Documented exception (user decision 2026-12-19, standalone stage 4): a
// byte result in the low byte of a register whose upper bytes still hold a
// pointer.
//
// MSVC 6.0 returns a bool or a byte in AL (and passes a byte argument in a
// full register or stack slot) without clearing the rest of the register:
// `mov al, [flag]`, `sete al`, `sete cl` only write the low byte, so the
// upper three bytes are whatever the code had there last, often a pointer
// (`this`, an argument, a string's text). Callers that read all of EAX (or
// a callee that stores the whole argument) see those bytes, and our tests
// and emulator specs compare the full register, so our code builds the same
// word: the pointer's upper three bytes with the byte result below them.
// Taking bytes of a pointer's value needs a pointer-to-integer cast; that
// is the whole helper.
// docs/reimplementation_notes.md ("Documented exceptions") describes the
// idiom and lists where it is used; tools/idiomatic.py counts its calls as
// "documented exception".

#include <cstdint>

namespace s3re::msvc6 {

// Purpose: the register value the original leaves when it writes a byte
// result into the low byte of a register that still holds `leftover`.
__forceinline std::uint32_t ByteOverLeftover(const void* leftover, std::uint8_t low) noexcept {
    return (static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(leftover)) & 0xffffff00u) | low;
}

// Purpose: the same for a 16-bit result (`mov ax, [x]`): printf's wide
// character argument, read through the pointer that EAX still holds.
__forceinline std::uint32_t WordOverLeftover(const void* leftover, std::uint16_t low) noexcept {
    return (static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(leftover)) & 0xffff0000u) | low;
}

}  // namespace s3re::msvc6
