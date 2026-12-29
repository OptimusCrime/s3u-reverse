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
// assembly as well, in the original's instruction order.

#include "common/word_size.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "registration.h"
#include "msvc6/exception_data.h"
#include "msvc6/exception_record.h"
#include "msvc6/not_in_64bit.h"

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// The destructor of the C runtime's two function-local statics: empty.
static void DestroyNothing() {}

// Our replacements called here.
std::uintptr_t HostOnexit(std::uintptr_t function);  // host/game_start.cpp (_onexit, the host's)
std::int32_t Crt_atexit(std::uintptr_t function);    // below

std::int32_t Crt_atexit(std::uintptr_t function);
std::int32_t AtexitReg_61e6ca();
std::int32_t AtexitReg_61e6d6();
void Crt_CxxThrowException(void* object, const void* throwInfo);

S3RE_FUNCTION(0x0061e812, Crt_atexit);
S3RE_FUNCTION(0x0061e6ca, AtexitReg_61e6ca);
S3RE_FUNCTION(0x0061e6d6, AtexitReg_61e6d6);
S3RE_FUNCTION(0x0061f027, Crt_CxxThrowException);

// Purpose: Registers a function to run when the program exits (C runtime
// atexit; the destructors of the game's globals).
std::int32_t Crt_atexit(std::uintptr_t function) {
    return HostOnexit(function) != 0 ? 0 : -1;
}

// Purpose: The C runtime's registration of a function-local static's
// (empty) destructor.
std::int32_t AtexitReg_61e6ca() {
    return Crt_atexit(CallAddress(&DestroyNothing));
}

// Purpose: The same for a second function-local static.
std::int32_t AtexitReg_61e6d6() {
    return Crt_atexit(CallAddress(&DestroyNothing));
}

// Purpose: Throws a C++ exception (`throw object;` compiles to this): raises
// the Microsoft C++ exception with the object and its type information.
void Crt_CxxThrowException(void* object, const void* throwInfo) {
    static_cast<const ThrowInfo*>(throwInfo)->raise(object);  // a C++ throw of the object's type
}

}  // namespace s3re::msvc6
