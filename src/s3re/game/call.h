#pragma once

// The functions that stand for addresses of S3.EXE. Every function of ours was registered for the address of the
// original it replaces (S3RE_FUNCTION, registration.h); calls name the function itself. An address is still needed
//
// - where the original stored a function as a number (a destructor on a cleanup stack, a callback, a table):
//
//     S3RE_CODE_CONSTANT std::uintptr_t kDestroyString = S3RE_CODE(0x00401b60, String_Destroy);
//
//   which is our function's address, read from the variable its registration defines (S3RE_EXPORT_CODE below), so
//   the function needs no declaration here; its name is for the reader and checked by tools/call_lint.py. The
//   variables are declared in the generated game/code_addresses.h (`python tools/code_addresses.py gen`, after an
//   S3RE_CODE of a new address). They are constant-initialized, so constants and tables made from them are
//   right in any initialization order. A template that takes such a constant declares the parameter
//   `S3RE_CODE_PARAM Address`.
// - for a replacement whose C++ type is not the one it is called with (S3RE_CALL_AS), and for one our tooling
//   wraps, called through its wrapper (S3RE_CALL_TOOLED).
//
// A function the linker merged with others of the same code (NoOp, shared getters) is a function of its own here for
// each signature it is called with (an "alias", registered nowhere: its comment names the address).

#include <cstdint>

#include "game/code_addresses.h"
#define S3RE_CODE_CONSTANT const
#define S3RE_CODE_PARAM const std::uintptr_t&
#define S3RE_CODE(address, function) (s3re_code_##address)
// In the registration macros (registration.h, host/host_mode.h). GCC would give one inside an anonymous
// namespace a name of its own, although it is extern "C": there the name is said.
#if defined(__GNUC__) && !defined(__clang__)
#define S3RE_DETAIL_CODE_NAME(address) __asm__("s3re_code_" #address)
#else
#define S3RE_DETAIL_CODE_NAME(address)
#endif
#define S3RE_EXPORT_CODE(address, pointer) \
    extern "C" const std::uintptr_t s3re_code_##address S3RE_DETAIL_CODE_NAME(address) = \
        reinterpret_cast<std::uintptr_t>(pointer)
#define S3RE_CALL_AS(address, function, FnType) (reinterpret_cast<FnType>(&function))
#define S3RE_CALL_TOOLED(address, wrapper, ...) (reinterpret_cast<__VA_ARGS__>(S3RE_CODE(address, wrapper)))

namespace s3re {

// The address a call goes to, as an integer: for local helpers that take
// the function as an address (Call(address, self, ...)):
//   Call(CallAddress(&GetMemberDword70), self)
template <typename Fn>
inline std::uintptr_t CallAddress(Fn function) {
    return reinterpret_cast<std::uintptr_t>(function);
}

}  // namespace s3re
