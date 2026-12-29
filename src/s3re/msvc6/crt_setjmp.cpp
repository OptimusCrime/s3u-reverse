// The MSVC 6.0 C runtime's _setjmp3 (libs-r12), cdecl; called only by
// libpng's png_create_read_struct 0x5a5030 (setjmp(png_ptr->jmpbuf), count
// 0).
//
//   0x00621d18 _setjmp3(jmp_buf, count, ...) -> 0. Saves EBP, EBX, EDI,
//              ESI, ESP and the return address (+0x00..+0x14), the SEH
//              registration fs:[0] (+0x18), the cookie 'VC20' (+0x20) and
//              the unwind function (+0x24, 0 unless given). The try level
//              (+0x1c): -1 without a registration; with count 0 the
//              registration's own (+0x0c); otherwise the unwind function is
//              the first extra argument, the try level the second, and up
//              to six more extra arguments are copied to +0x28. With count
//              1 the original reads the try level from the unwind
//              function's +0x0c (EAX was reused): kept.
// It works on the caller's registers and stack, so ours is assembly as
// well (S3RE_HOOK_NAKED).

#include "common/word_size.h"
#include "hooks.h"
#include "msvc6/not_in_64bit.h"

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

using SetjmpFn = std::int32_t(__cdecl*)(std::uint32_t* buffer, std::uint32_t count, ...);

void Crt_setjmp3();

S3RE_HOOK_NAKED(0x00621d18, Crt_setjmp3, SetjmpFn, Original_Crt_setjmp3, Crt_setjmp3);

// Purpose: setjmp (libpng's error recovery point): saves the caller's
// registers, stack and exception registration into a jump buffer.
// (libpng uses the compiler's own setjmp in 64 bits.)
void Crt_setjmp3() {
    NotIn64Bit("Crt_setjmp3");
}

}  // namespace s3re::msvc6
