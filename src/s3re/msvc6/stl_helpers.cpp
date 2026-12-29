// Two small MSVC 6.0 STL helpers compiled into S3.EXE (libs-r11):
//
//   0x00459650 std::char_traits<char>::move(dst, src, n) cdecl: memmove
//              0x61e860 (dst, src, n); EAX = memmove's (dst). Called by the
//              inlined ~string / erase in 0x459550.
//   0x00596650 std::_Construct(dst, const src*) fastcall: if dst is set, a
//              placement copy of the 8-byte element (two dwords); the vector
//              growth code of 0x5935b0 (the AI's 8-byte element vectors).
// The callers don't use EAX of _Construct (asm_tools eax-use).

#include "game/call.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacement called here (S3RE_CALL, game/call.h; msvc6/crt_strings.cpp).
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);

namespace {

const auto GameMemmove = S3RE_CALL(0x0061e860, Crt_memmove);

}  // namespace

void* __cdecl CharTraits_Move(void* to, const void* from, std::size_t n);
void __fastcall Construct8(std::uint32_t* to, const std::uint32_t* from);

using TraitsMoveFn = decltype(&CharTraits_Move);
S3RE_HOOK(0x00459650, CharTraits_Move, TraitsMoveFn, Original_CharTraits_Move, CharTraits_Move);
using ConstructFn = decltype(&Construct8);
S3RE_HOOK(0x00596650, Construct8, ConstructFn, Original_Construct8, Construct8);

// Purpose: Moves characters of a string within its buffer (overlap-safe).
void* __cdecl CharTraits_Move(void* to, const void* from, std::size_t n) {
    return GameMemmove(to, from, n);
}

// Purpose: Copies an 8-byte element into new vector storage (placement
// copy construction).
void __fastcall Construct8(std::uint32_t* to, const std::uint32_t* from) {
    if (to != nullptr) {
        to[0] = from[0];
        to[1] = from[1];
    }
}

}  // namespace s3re::msvc6
