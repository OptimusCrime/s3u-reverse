#pragma once

// Calls of other replaced functions: stage 3, step 1 of the standalone plan
// (docs/standalone_plan.md, "Stage 3: delinking").
//
//   world->Random()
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
//   S3RE_CALL_TOOLED(0x004309c0, Hooked_MessageQueue_Push, PushFn)(queue, ...)
//
// calls a function that our tooling wraps (S3RE_HOOK_ALWAYS) through its
// wrapper, which needs no declaration here (as S3RE_CODE below). An
// S3RE_CALL of the plain function would skip the tooling in the direct
// build only; call_lint.py refuses that.
//
// An original function's address used as a value (a destructor on a cleanup
// stack, a callback, a table of functions):
//
//   S3RE_CODE_CONSTANT std::uintptr_t kDestroyString = S3RE_CODE(0x00401b60, String_Destroy);
//
// The injected build keeps the address, a constant expression as before.
// In the direct build it is our replacement's address, read from the
// variable its registration defines (S3RE_EXPORT_CODE below), so the
// function needs no declaration here; its name is for the reader and
// checked by call_lint.py. The variables are declared in the generated
// game/code_addresses.h (`python tools/code_addresses.py gen`, run after
// adding an S3RE_CODE of a new address). They are constant-initialized, so
// constants and tables made from them are right in any initialization order.
// A template that takes such a constant as an argument declares the
// parameter `S3RE_CODE_PARAM Address`: the value in the injected build, a
// reference to the constant in the direct build, where it is no constant
// expression. (Not a reference in both: for a constexpr variable MSVC then
// casts the variable's address instead of its value to the function type.)
//
// `tools/call_lint.py` (part of `inventory.py check`) checks every
// S3RE_CALL: the address must be one that `function` is registered for
// (S3RE_HOOK*, S3RE_HOST_CRT). Tests that call an original on purpose
// keep calling it by address (or through its Original_* trampoline).

// A folded function under one of its other types (user decision
// 2026-12-19). The linker merged identical code, so one original address
// serves callers with different C++ types: the empty functions (`NoOp`,
// `NoOp_retN`), the jump and adjustor thunks, the shared field getters.
// Each signature gets an alias: a function of its own, with that type and
// the trivial body the shared code amounts to for it, registered for the
// same address:
//
//   void __fastcall Container_ErrorHook(const VectorBase* self, void* edx) {}
//   S3RE_FOLDED(0x0059f200, NoOp, Container_ErrorHook);
//   ...
//   S3RE_CALL(0x0059f200, Container_ErrorHook)(&list, nullptr);
//
// The registration names the shared function (the one hooked at the
// address) and the alias; `tools/call_lint.py` then accepts S3RE_CALL of
// that address under the alias's name. The injected build calls the
// original address with the alias's type, as the original does (in the
// game the shared function's hook runs; the tests' stubs and the emulator
// still see the address). The direct build calls the alias. No cast at
// the call: the compiler checks every argument against the alias. An
// alias that more than one file needs is declared in a header and defined
// once, next to the shared function. A jump thunk (`jmp T`, msvc6/thunks.h)
// needs no alias of its own: its target is one, registered with the thunk
// (S3RE_FOLDED(thunk address, JmpThunk_..., T)), so
// `S3RE_CALL(thunk address, T)(object, nullptr)` calls the thunk in the
// injected build and T in the direct build, which is what the thunk does.
// (The registration takes both functions' addresses: the shared function
// must be declared there, and an alias in an anonymous namespace counts as
// used in the injected build too.)
#define S3RE_FOLDED(address, function, alias)                                   \
    [[maybe_unused]] static constexpr auto S3RE_DETAIL_FOLDED_NAME(__COUNTER__) = \
        (static_cast<void>(&function), &alias)
#define S3RE_DETAIL_FOLDED_NAME(counter) S3RE_DETAIL_FOLDED_NAME2(counter)
#define S3RE_DETAIL_FOLDED_NAME2(counter) s3re_folded_##counter

#include <cstdint>

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
#include "game/code_addresses.h"
#define S3RE_CODE_CONSTANT const
#define S3RE_CODE_PARAM const std::uintptr_t&
#define S3RE_CODE(address, function) (s3re_code_##address)
// In the registration macros (hooks.h, host/host_mode.h). GCC would give one inside an anonymous
// namespace a name of its own, although it is extern "C": there the name is said.
#if defined(__GNUC__) && !defined(__clang__)
#define S3RE_DETAIL_CODE_NAME(address) __asm__("s3re_code_" #address)
#else
#define S3RE_DETAIL_CODE_NAME(address)
#endif
#define S3RE_EXPORT_CODE(address, pointer) \
    extern "C" const std::uintptr_t s3re_code_##address S3RE_DETAIL_CODE_NAME(address) = \
        reinterpret_cast<std::uintptr_t>(pointer)
#define S3RE_CALL(address, function) (&function)
#define S3RE_CALL_AS(address, function, FnType) (reinterpret_cast<FnType>(&function))
#else
#define S3RE_CODE_CONSTANT constexpr
#define S3RE_CODE_PARAM std::uintptr_t
#define S3RE_CODE(address, function) (static_cast<std::uintptr_t>(address))
#define S3RE_EXPORT_CODE(address, pointer) static_assert(true)
#define S3RE_CALL(address, function) \
    (reinterpret_cast<decltype(&function)>(static_cast<std::uintptr_t>(address)))
#define S3RE_CALL_AS(address, function, FnType) (reinterpret_cast<FnType>(static_cast<std::uintptr_t>(address)))
#endif
#define S3RE_CALL_TOOLED(address, wrapper, ...) (reinterpret_cast<__VA_ARGS__>(S3RE_CODE(address, wrapper)))

namespace s3re {

// The address a call goes to, as an integer: for local helpers that take
// the function as an address (Call(address, self, ...)):
//   Call(CallAddress(S3RE_CALL(0x0049dec0, GetMemberDword70)), self)
template <typename Fn>
inline std::uintptr_t CallAddress(Fn function) {
    return reinterpret_cast<std::uintptr_t>(function);
}

}  // namespace s3re
