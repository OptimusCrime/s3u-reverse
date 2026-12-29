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
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacement called here (msvc6/crt_strings.cpp).
void* Crt_memmove(void* to, const void* from, std::size_t n);

}  // namespace s3re::msvc6
