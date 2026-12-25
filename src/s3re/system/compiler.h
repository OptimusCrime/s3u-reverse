#pragma once

// What the game's code needs of the compiler beyond standard C++, under our own names: one half
// for Microsoft's compiler (the builds for Windows), one for the others (GCC's words, which clang
// has too). The portable program takes the second half, also where clang compiles it for Windows.
//
// Not here: the calling conventions and __forceinline, which stand in the declarations themselves
// (src/portable/compiler_words.h defines them away for other systems).

#include <cstddef>
#include <cstdint>
#include <cstring>

#if defined(_MSC_VER) && !defined(S3RE_PORTABLE)

extern "C" {
void* _ReturnAddress(void);
void* _AddressOfReturnAddress(void);
void __movsb(unsigned char*, unsigned char const*, size_t);
void __movsd(unsigned long*, unsigned long const*, size_t);
__declspec(noreturn) void __fastfail(unsigned int);
}
#pragma intrinsic(_ReturnAddress, _AddressOfReturnAddress, __movsb, __movsd, __fastfail)

// Where the running function goes back to, and the address of the stack word that says so (macros,
// because a function of ours would ask about itself).
#define S3RE_RETURN_ADDRESS() _ReturnAddress()
#define S3RE_RETURN_ADDRESS_SLOT() _AddressOfReturnAddress()

// This place is never reached; this is always true.
#define S3RE_UNREACHABLE() __assume(0)
#define S3RE_ASSUME(condition) __assume(condition)

#define S3RE_NOINLINE __declspec(noinline)
// Ends the program where it stands, with nothing more run (7: "fatal program exit").
#define S3RE_STOP_AT_ONCE() __fastfail(7)
// Before the name of a class that only exists as the part of another: its constructor stores no vtable.
#define S3RE_NO_VTABLE __declspec(novtable)

namespace s3re {

// The processor's own copying (rep movsd, rep movsb): upwards, piece after piece, so where the two
// overlap the bytes just written are read again.
inline void CopyDwordsUpwards(void* to, const void* from, std::size_t dwords) {
    __movsd(static_cast<unsigned long*>(to), static_cast<const unsigned long*>(from), dwords);
}
inline void CopyBytesUpwards(void* to, const void* from, std::size_t bytes) {
    __movsb(static_cast<unsigned char*>(to), static_cast<const unsigned char*>(from), bytes);
}

}  // namespace s3re

#else

#define S3RE_RETURN_ADDRESS() __builtin_return_address(0)
// (Only for the leftover bytes that the original's empty allocators keep, which nothing reads.)
#define S3RE_RETURN_ADDRESS_SLOT() static_cast<void*>(static_cast<char*>(__builtin_frame_address(0)) + sizeof(void*))
#define S3RE_UNREACHABLE() __builtin_unreachable()
#define S3RE_ASSUME(condition) ((condition) ? static_cast<void>(0) : __builtin_unreachable())
#define S3RE_NOINLINE __attribute__((noinline))
#define S3RE_STOP_AT_ONCE() __builtin_trap()
#define S3RE_NO_VTABLE

namespace s3re {

template <typename Piece>
inline void CopyPiecesUpwards(void* to, const void* from, std::size_t count) {
    auto* const target = static_cast<unsigned char*>(to);
    const auto* const source = static_cast<const unsigned char*>(from);
    const auto ahead = reinterpret_cast<std::uintptr_t>(target) - reinterpret_cast<std::uintptr_t>(source);
    if (ahead >= count * sizeof(Piece)) {  // (also when the target is below the source)
        std::memmove(target, source, count * sizeof(Piece));
        return;
    }
    for (std::size_t at = 0; at < count * sizeof(Piece); at += sizeof(Piece)) {
        Piece piece;
        std::memcpy(&piece, source + at, sizeof(Piece));
        std::memcpy(target + at, &piece, sizeof(Piece));
    }
}
inline void CopyDwordsUpwards(void* to, const void* from, std::size_t dwords) {
    CopyPiecesUpwards<std::uint32_t>(to, from, dwords);
}
inline void CopyBytesUpwards(void* to, const void* from, std::size_t bytes) {
    CopyPiecesUpwards<std::uint8_t>(to, from, bytes);
}

}  // namespace s3re

#endif
