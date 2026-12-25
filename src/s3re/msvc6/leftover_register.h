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

#include "common/word_size.h"

#include <cstdint>

namespace s3re::msvc6 {

// Purpose: an address as the 32-bit number the original has there. In 64
// bits the low half without its top bit: in the original's address space
// (2 GB) such a number is never negative, and a few places compare it.
__forceinline std::uint32_t AddressBits(const void* address) noexcept {
#if S3RE_64BIT()
    // x64-ok: a number, never made a pointer again
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(address)) & 0x7fffffffu;  // x64-ok: only its low bits, a register
#else
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(address));
#endif
}

// Purpose: the register value the original leaves when it writes a byte
// result into the low byte of a register that still holds `leftover`.
__forceinline std::uint32_t ByteOverLeftover(const void* leftover, std::uint8_t low) noexcept {
    return (AddressBits(leftover) & 0xffffff00u) | low;
}

// Purpose: the same for a 16-bit result (`mov ax, [x]`): printf's wide
// character argument, read through the pointer that EAX still holds.
__forceinline std::uint32_t WordOverLeftover(const void* leftover, std::uint16_t low) noexcept {
    return (AddressBits(leftover) & 0xffff0000u) | low;
}

// Purpose: a whole register (or a stack slot the original reuses) that still
// holds a pointer where a number is returned, stored or read: `return` with
// EAX not set, an out argument's local in the slot of `this` or an argument
// (what an API that fails without writing it leaves there).
__forceinline std::uint32_t PointerLeftover(const void* leftover) noexcept {
    return AddressBits(leftover);
}

// Purpose: the other way round: a pointer variable that starts in a slot or
// register which still holds something else, another pointer or a number.
template <typename T>
__forceinline T* LeftoverAs(const void* leftover) noexcept {
    return static_cast<T*>(const_cast<void*>(leftover));
}
template <typename T>
__forceinline T* LeftoverAs(std::uint32_t leftover) noexcept {
    return reinterpret_cast<T*>(static_cast<std::uintptr_t>(leftover));
}

// Purpose: an address the original calculates with as a number: whether it
// is aligned (the pixel loops).
__forceinline std::uint32_t AddressNumber(const void* address) noexcept {
    return AddressBits(address);
}

// Purpose: `(int)module > 0`: a module handle that is neither null nor
// above 2 GB (in 64 bits no address is negative).
__forceinline bool IsPositiveAddress(const void* address) noexcept {
    return static_cast<std::intptr_t>(reinterpret_cast<std::uintptr_t>(address)) > 0;
}

}  // namespace s3re::msvc6
