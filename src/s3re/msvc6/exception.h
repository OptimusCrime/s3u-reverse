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
// No class adds a field after logic_error's message.
//
// Real C++ virtual classes (docs/virtual_classes_plan.md): the hooked
// functions (Exception_Copy, LogicError_Destroy, ...) call these members.
// Not today's std::exception: these keep MSVC 6's layout, slots and heap.

#pragma once

#include "msvc6/string.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {

#pragma pack(push, 1)
// exception
struct Exception {
    S3RE_GAME_HEAP_OPERATORS
    explicit Exception(const char* const& text);  // 0x6215c3: a heap copy of the text
    Exception(const Exception& source);           // 0x621600
    Exception& operator=(const Exception&) = delete;
    virtual ~Exception() noexcept(false);  // 0x62164a; slot 0: 0x6215a7
    virtual const char* What() const;      // slot 1: 0x621660

    char* what;          // +0x04 the text (what())
    std::int32_t owned;  // +0x08 the text is a heap copy: the destructor frees it
};

// bad_cast (thrown by a failed dynamic_cast to a reference)
struct BadCast : Exception {
    explicit BadCast(const char* const& text);  // 0x61fb07
    BadCast(const BadCast& source);             // 0x61fb3b
    virtual ~BadCast() noexcept(false);         // 0x61f90c; slot 0: 0x61fb1f
};

// bad_typeid (thrown by typeid of a null pointer)
struct BadTypeid : Exception {
    explicit BadTypeid(const char* text);  // 0x61f9d7
    BadTypeid(const BadTypeid& source);    // 0x61f8f4
    virtual ~BadTypeid() noexcept(false);  // 0x61f90c; slot 0: 0x61fb1f
};

// __non_rtti_object (thrown by typeid / dynamic_cast of an object without RTTI)
struct NonRttiObject : BadTypeid {
    explicit NonRttiObject(const char* text);     // 0x61f8ba
    NonRttiObject(const NonRttiObject& source);   // 0x61f8dc
    virtual ~NonRttiObject() noexcept(false);     // 0x61f90c; slot 0: 0x61fb1f
};

// std::logic_error
struct LogicError : Exception {
    explicit LogicError(const String& text);       // 0x61e554
    LogicError(const LogicError& source);          // 0x559640
    virtual ~LogicError() noexcept(false);         // 0x5597e0; slot 0: 0x5597c0
    const char* What() const override;             // slot 1: 0x559630
    [[noreturn]] virtual void Doraise() const;     // slot 2: 0x5597a0

    String message;  // +0x0c (What() returns its text)
};

// std::length_error
struct LengthError : LogicError {
    explicit LengthError(const String& text);          // inlined in std::_Xlen 0x61e4fa
    LengthError(const LengthError& source);            // 0x61e62e
    virtual ~LengthError() noexcept(false);            // 0x61e5b8; slot 0: 0x61e612
    [[noreturn]] void Doraise() const override;        // slot 2: 0x61e5f5
};

// std::out_of_range
struct OutOfRange : LogicError {
    explicit OutOfRange(const String& text);           // inlined in std::_Xran 0x61e646 and bitset::_Xran 0x559550
    OutOfRange(const OutOfRange& source);              // 0x559850
    virtual ~OutOfRange() noexcept(false);             // 0x5597e0; slot 0: 0x5597c0
    [[noreturn]] void Doraise() const override;        // slot 2: 0x559830
};
#pragma pack(pop)

static_assert(sizeof(void*) != 4 || sizeof(Exception) == 0xc);
static_assert(sizeof(void*) != 4 || offsetof(Exception, what) == 4);
static_assert(sizeof(void*) != 4 || (sizeof(BadCast) == 0xc && sizeof(BadTypeid) == 0xc && sizeof(NonRttiObject) == 0xc));
static_assert(sizeof(void*) != 4 || offsetof(LogicError, message) == 0xc);
static_assert(sizeof(void*) != 4 || sizeof(LogicError) == 0x1c);
static_assert(sizeof(void*) != 4 || (sizeof(LengthError) == 0x1c && sizeof(OutOfRange) == 0x1c));

}  // namespace s3re::msvc6
