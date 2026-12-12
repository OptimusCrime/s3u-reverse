#pragma once

// Calls of other replaced functions: stage 3, step 1 of the standalone plan
// (docs/standalone_plan.md, "Stage 3: delinking").
//
//   S3RE_CALL(0x004feb70, CGameData_Random)(world, nullptr)
//
// names the original function's address and our replacement of it. The
// function's type is taken from our replacement, so a call can no longer
// use a hand-written function type that disagrees with it.
//
// - The injected build (default) calls the original address, exactly as
//   before: in the game the hook sends the call to our replacement; the
//   in-process tests can still put a recording stub on the callee
//   (test/callee_stub.h), and the emulator (tools/emutest) still sees a
//   call of the original address (its probes, DebugLog and the heap are
//   keyed by address). Machine code is unchanged.
// - With S3RE_DIRECT_CALLS (CMake option of the same name) every such
//   call is a direct call of our replacement: the build that no longer
//   needs S3.EXE's code addresses for these calls.
//
//   S3RE_CALL_AS(0x0061e4ef, Crt_OperatorDelete, DeleteFn)(block)
//
// is the same with an explicit function type, for replacements whose C++
// type is not the one they are called with (naked functions declared
// without parameters, variadic thunks).
//
// `tools/call_lint.py` (part of `inventory.py check`) checks every
// S3RE_CALL: the address must be one that `function` is registered for
// (S3RE_HOOK*, S3RE_HOST_CRT). Tests that call an original on purpose
// keep calling it by address (or through its Original_* trampoline).

#include <cstdint>

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
#define S3RE_CALL(address, function) (&function)
#define S3RE_CALL_AS(address, function, FnType) (reinterpret_cast<FnType>(&function))
#else
#define S3RE_CALL(address, function) \
    (reinterpret_cast<decltype(&function)>(static_cast<std::uintptr_t>(address)))
#define S3RE_CALL_AS(address, function, FnType) (reinterpret_cast<FnType>(static_cast<std::uintptr_t>(address)))
#endif

namespace s3re {

// The address a call goes to, as an integer: for local helpers that take
// the function as an address (Call(address, self, ...)):
//   Call(CallAddress(S3RE_CALL(0x0049dec0, GetMemberDword70)), self)
template <typename Fn>
inline std::uintptr_t CallAddress(Fn function) {
    return reinterpret_cast<std::uintptr_t>(function);
}

}  // namespace s3re
