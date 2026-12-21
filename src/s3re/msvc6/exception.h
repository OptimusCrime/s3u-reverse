// The C runtime's `exception` and the MSVC 6.0 standard library's errors
// derived from it, as laid out in S3.EXE (re/classes.json: RTTI bases and
// vtables). Their member functions are ours in msvc6/exception_classes.cpp,
// msvc6/exceptions.cpp and msvc6/crt_rtti.cpp; the throwers build them in
// their own frame (msvc6/std_xthrow.cpp, crt_rtti.cpp, exceptions.cpp).
//
//   exception            vtable 0x65de1c, 0xc bytes
//     bad_cast           vtable 0x65dc80
//     bad_typeid         vtable 0x65dc00
//       __non_rtti_object vtable 0x65dbf4
//     std::logic_error   vtable 0x65a548, 0x1c bytes (+ the message)
//       std::length_error vtable 0x65db54
//       std::out_of_range vtable 0x65a538
//
// No class adds a field after logic_error's message; the derived classes
// differ only in their vtable (the constructors store it).

#pragma once

#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {

#pragma pack(push, 1)
// exception
struct Exception {
    std::uint32_t vtable;  // +0x00
    char* what;            // +0x04 the text (what())
    std::int32_t owned;    // +0x08 the text is a heap copy: the destructor frees it
};

// bad_cast (thrown by a failed dynamic_cast to a reference)
struct BadCast : Exception {};

// bad_typeid (thrown by typeid of a null pointer)
struct BadTypeid : Exception {};

// __non_rtti_object (thrown by typeid / dynamic_cast of an object without RTTI)
struct NonRttiObject : BadTypeid {};

// std::logic_error
struct LogicError : Exception {
    String message;  // +0x0c (what() returns its text)
};

// std::length_error
struct LengthError : LogicError {};

// std::out_of_range
struct OutOfRange : LogicError {};
#pragma pack(pop)

static_assert(sizeof(Exception) == 0xc);
static_assert(sizeof(NonRttiObject) == 0xc);
static_assert(offsetof(LogicError, message) == 0xc);
static_assert(sizeof(LogicError) == 0x1c);
static_assert(sizeof(LengthError) == 0x1c && sizeof(OutOfRange) == 0x1c);

}  // namespace s3re::msvc6
