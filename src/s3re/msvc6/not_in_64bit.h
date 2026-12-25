#pragma once

// Functions the 64-bit build never runs: S3.EXE's code around the 32-bit
// calling conventions (thunks that adjust ECX, the compiler's stack and
// exception-frame helpers, the C runtime's register routines). The real C++
// classes and the compiler do their work there. The functions stay
// registered under their S3.EXE addresses, so a mistake would reach one
// of these bodies: it ends the program and says which, never returns.

#include "log.h"
#include "system/compiler.h"

namespace s3re::msvc6 {

// Purpose: ends the 64-bit build when a function without a 64-bit version is
// called after all.
[[noreturn]] __declspec(noinline) inline void NotIn64Bit(const char* function) {
    S3RE_LOG("64-bit: %s was called, which has no 64-bit version (from %p)", function, _ReturnAddress());
    constexpr unsigned kFatalAppExit = 7;  // FAST_FAIL_FATAL_APP_EXIT
    __fastfail(kFatalAppExit);
}

}  // namespace s3re::msvc6
