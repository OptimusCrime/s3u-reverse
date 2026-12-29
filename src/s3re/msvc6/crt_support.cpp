// MSVC 6.0 C runtime: atexit, the CRT's own two atexit registrations, and
// the compiler support routines the game's code calls (libs-r13).
//
//   0x0061e812 atexit(function), cdecl -> 0, or -1 when _onexit 0x61e794
//              (platform: the table and its lock) returns null.
//   0x0061e6ca / 0x0061e6d6: `push function; call atexit; pop ecx; ret`,
//              the registrations behind the initializer-table entry
//              0x61e6a0 (two function-local statics with empty
//              destructors): DebugLog's `ret` 0x428720 and the `ret`
//              0x61e6e2. Return atexit's result.
//   0x0061f027 _CxxThrowException(object, throwInfo), stdcall: raises the
//              C++ exception 0xe06d7363 (noncontinuable) with the
//              parameters 0x19930520, object, throwInfo, from the CRT's
//              record template 0x65db90, through RaiseException.
//   0x00622c30 __EH_prolog: called first by functions with C++ unwinding,
//              EAX = their handler. Pushes the state -1, the handler and
//              the current SEH registration (fs:[0]), makes that the new
//              registration, puts the caller's EBP where the return
//              address was and points EBP at it, then returns: the caller
//              continues with the frame `EBP = old EBP slot, [EBP-4] state,
//              [EBP-8] handler, [EBP-12] next registration`.
//   0x0061ff50 _chkstk: EAX = the size of the caller's locals. Touches the
//              stack once per 4 KB page from the top down (the guard
//              page), moves ESP down by EAX and returns with ECX restored
//              and EAX = the return address.
//   0x00621fc0 _longjmp(buffer, value), cdecl, never returns: unwinds the
//              SEH frames registered since setjmp (__global_unwind2
//              0x61ee7c), then the frame's try levels (the buffer's unwind
//              function if its cookie 'VC20' checks out through 0x62a9c1,
//              otherwise __local_unwind2 0x61eebe), tells the debugger
//              (_NLG_Notify 0x61ef52), restores EBP EBX EDI ESI ESP and
//              jumps to the saved return address with EAX = value (1 if 0).
//              The callees are platform (the SEH runtime) and called at
//              their addresses.
// The last three work on the caller's registers and stack, so ours are
// assembly as well (S3RE_HOOK_NAKED), in the original's instruction order.

#include "common/word_size.h"
#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/exception_data.h"
#include "msvc6/exception_record.h"
#include "msvc6/not_in_64bit.h"

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uintptr_t __cdecl HostOnexit(std::uintptr_t function);  // host/game_start.cpp (_onexit, the host's)
std::int32_t __cdecl Crt_atexit(std::uintptr_t function);    // below

namespace {

const auto CrtOnexit = S3RE_CALL(0x0061e794, HostOnexit);  // _onexit
const auto Atexit = S3RE_CALL(0x0061e812, Crt_atexit);

S3RE_CODE_CONSTANT std::uintptr_t kDebugLogReturn = S3RE_CODE(0x00428720, Hooked_DebugLog);  // DebugLog: a bare `ret`
S3RE_CODE_CONSTANT std::uintptr_t kEmptyReturn = S3RE_CODE(0x0061e6e2, HostEmptyDestructor);  // a bare `ret` after 0x61e6d6

}  // namespace

using RegistrationFn = std::int32_t(__cdecl*)();
using NakedFn = void(__cdecl*)();
using LongjmpFn = void(__cdecl*)(void* buffer, std::int32_t value);

std::int32_t __cdecl Crt_atexit(std::uintptr_t function);
std::int32_t __cdecl AtexitReg_61e6ca();
std::int32_t __cdecl AtexitReg_61e6d6();
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);
void Crt_EH_prolog();
void Crt_chkstk();
void __cdecl Crt_longjmp(void* buffer, std::int32_t value);

using AtexitFn = decltype(&Crt_atexit);
S3RE_HOOK(0x0061e812, Crt_atexit, AtexitFn, Original_Crt_atexit, Crt_atexit);
S3RE_HOOK(0x0061e6ca, AtexitReg_61e6ca, decltype(&AtexitReg_61e6ca), Original_AtexitReg_61e6ca, AtexitReg_61e6ca);
S3RE_HOOK(0x0061e6d6, AtexitReg_61e6d6, decltype(&AtexitReg_61e6d6), Original_AtexitReg_61e6d6, AtexitReg_61e6d6);
using CxxThrowFn = decltype(&Crt_CxxThrowException);
S3RE_HOOK(0x0061f027, Crt_CxxThrowException, CxxThrowFn, Original_Crt_CxxThrowException, Crt_CxxThrowException);
S3RE_HOOK_NAKED(0x00622c30, Crt_EH_prolog, NakedFn, Original_Crt_EH_prolog, Crt_EH_prolog);
S3RE_HOOK_NAKED(0x0061ff50, Crt_chkstk, NakedFn, Original_Crt_chkstk, Crt_chkstk);
S3RE_HOOK_NAKED(0x00621fc0, Crt_longjmp, LongjmpFn, Original_Crt_longjmp, Crt_longjmp);

// Purpose: Registers a function to run when the program exits (C runtime
// atexit; the destructors of the game's globals).
std::int32_t __cdecl Crt_atexit(std::uintptr_t function) {
    return CrtOnexit(function) != 0 ? 0 : -1;
}

// Purpose: The C runtime's registration of a function-local static's
// (empty) destructor: DebugLog's `ret`.
std::int32_t __cdecl AtexitReg_61e6ca() {
    return Atexit(kDebugLogReturn);
}

// Purpose: The same for a second function-local static: a bare `ret`.
std::int32_t __cdecl AtexitReg_61e6d6() {
    return Atexit(kEmptyReturn);
}

// Purpose: Throws a C++ exception (`throw object;` compiles to this): raises
// the Microsoft C++ exception with the object and its type information.
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo) {
    static_cast<const ThrowInfo*>(throwInfo)->raise(object);  // a C++ throw of the object's type
}

// Purpose: Sets up the exception-handling frame of a function with C++
// objects to unwind (the compiler's prologue helper).
void Crt_EH_prolog() {
    NotIn64Bit("Crt_EH_prolog");
}

// Purpose: Reserves a function's large stack frame page by page (the
// compiler's stack probe), so that the stack's guard page grows it.
void Crt_chkstk() {
    NotIn64Bit("Crt_chkstk");
}

// Purpose: longjmp (libpng's png_error): unwinds to the frame of the
// setjmp that filled the buffer and returns there once more with a value.
// Buffer: +0x00 EBP, +0x04 EBX, +0x08 EDI, +0x0c ESI, +0x10 ESP, +0x14 the
// return address, +0x18 the SEH registration, +0x1c the try level, +0x20
// the cookie 'VC20', +0x24 the unwind function (crt_setjmp.cpp).
// (libpng uses the compiler's own setjmp and longjmp in 64 bits:
// thirdparty/png_create_read.cpp, png_error.cpp.)
void __cdecl Crt_longjmp(void* /*buffer*/, std::int32_t /*value*/) {
    NotIn64Bit("Crt_longjmp");
}

}  // namespace s3re::msvc6
