#pragma once

#if S3RE_WITH_TESTS

// How the tests of the old iostream library's host versions
// (host_crt_iostream_tests.cpp, host_crt_iostream_parts_tests.cpp) call a
// function: by its S3.EXE address or by the slot of the vtable the object
// holds, so that the same step runs the original or our version.

#include "msvc6/host_crt_iostream.h"

#include <cstdint>

namespace s3re::msvc6::old_ios {

// streambuf's virtual functions (vtable slots).
enum class Slot : int {
    DeletingDestructor = 0,
    Sync = 1,
    Setbuf = 2,
    Seekoff = 3,
    Seekpos = 4,
    Xsputn = 5,
    Xsgetn = 6,
    Overflow = 7,
    Underflow = 8,
    Pbackfail = 9,
    Doallocate = 10,
};

// A thiscall through the object's vtable.
template <typename R, typename... A>
R Virtual(void* object, Slot slot, A... args) {
    const auto* vtable = *static_cast<const std::uintptr_t* const*>(object);
    return reinterpret_cast<R(__fastcall*)(void*, void*, A...)>(vtable[static_cast<int>(slot)])(object, nullptr,
                                                                                             args...);
}

// A thiscall / cdecl of an S3.EXE function through its address.
template <typename R, typename... A>
R CallThis(std::uintptr_t address, void* self, A... args) {
    return reinterpret_cast<R(__fastcall*)(void*, void*, A...)>(address)(self, nullptr, args...);
}
template <typename R, typename... A>
R CallCdecl(std::uintptr_t address, A... args) {
    return reinterpret_cast<R(__cdecl*)(A...)>(address)(args...);
}

}  // namespace s3re::msvc6::old_ios

#endif  // S3RE_WITH_TESTS
