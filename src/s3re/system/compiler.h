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

#define S3RE_RETURN_ADDRESS() __builtin_return_address(0)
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
