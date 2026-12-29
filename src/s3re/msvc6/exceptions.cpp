// std::logic_error and std::out_of_range (MSVC 6.0), as compiled into S3.EXE.
//
// Layout (0x1c bytes): the C runtime's `exception` (+0 vtable, +4 what text,
// +8 "free the text" flag), then the message as a std::string at +0xc.
// Vtables: logic_error 0x65a548, out_of_range 0x65a538, exception 0x65de1c.
// C runtime functions used (thiscall): exception::exception(const exception&)
// 0x621600, exception::~exception 0x62164a.
//
// exception::exception(const char* const&) 0x6215c3.
//
// The throwers (libs-r10): std::bitset's out-of-range error _Xran 0x559550
// and its byte-identical copies in two other object files (0x58b520,
// 0x596570), and the _Doraise virtuals of logic_error 0x5597a0 and
// out_of_range 0x559830. They build the error object in their own frame
// and throw it by value through the game's _CxxThrowException 0x61f027
// with the game's throw info, so the game's catch handlers see the same
// object; they never return.

#include "game/call.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/exception.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/throw.h"
#include "system/compiler.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {

namespace {

// The message of a copied error: shared with the source's when possible.
void CopyMessage(String* message, const String* source) {
    message->allocator = source->allocator;
    detail::Clear(message);
    String_AssignSubstr(message, nullptr, source, 0, detail::Npos());
}

[[noreturn]] void ThrowByValue(LogicError* object, const ThrowInfo* throwInfo) {
    msvc6::ThrowObject(object, throwInfo);
    S3RE_UNREACHABLE();  // _CxxThrowException never returns
}

// The text string of bitset::_Xran, destroyed (0x401d20) when the throw
// unwinds the frame, as the original's unwind entry 0x643fd0 does.
struct TemporaryText {
    String text;
    TemporaryText() {
        text.ptr = nullptr;  // the allocator byte stays uninitialized, as in the original
        text.len = 0;
        text.res = 0;
    }
    ~TemporaryText() { String_TidyFree(&text, nullptr); }
    TemporaryText(const TemporaryText&) = delete;
    TemporaryText& operator=(const TemporaryText&) = delete;
};

// throw out_of_range("invalid bitset<N> position") (MSVC 6.0 bitset::_Xran).
[[noreturn]] void ThrowInvalidBitsetPosition() {
    TemporaryText temporary;
    const char* text = game::texts::kInvalidBitsetPosition.c_str();
    String_AssignChars(&temporary.text, nullptr, text, detail::Length(text));
    ObjectBytes<OutOfRange> error;  // destroyed through the throw info, not by this frame
    ::new (error.get()) OutOfRange(temporary.text);
    ThrowByValue(error.get(), game::throw_info::kStdOutOfRange);
}

}  // namespace

// ---------------------------------------------------------------------------
// The classes' members.

LogicError::LogicError(const LogicError& source) : Exception(source) {
    S3RE_ORIGINAL_VTABLE(this, kStdLogicError);
    CopyMessage(&message, &source.message);
}

LogicError::~LogicError() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kStdLogicError);
    if (message.ptr != nullptr) {
        detail::Release(message.ptr);
    }
    message.ptr = nullptr;
    message.len = 0;
    message.res = 0;
}

const char* LogicError::What() const {
    return detail::CStr(&message);
}

void LogicError::Doraise() const {
    ObjectBytes<LogicError> copy;  // destroyed through the throw info, not by this frame
    ::new (copy.get()) LogicError(*this);
    ThrowByValue(copy.get(), game::throw_info::kStdLogicError);
}

OutOfRange::OutOfRange(const String& text) : LogicError(text) {
    S3RE_ORIGINAL_VTABLE(this, kStdOutOfRange);
}

OutOfRange::OutOfRange(const OutOfRange& source) : LogicError(source) {
    S3RE_ORIGINAL_VTABLE(this, kStdOutOfRange);
}

// (logic_error's destructor 0x5597e0 in the original.)
OutOfRange::~OutOfRange() noexcept(false) {}

void OutOfRange::Doraise() const {
    ObjectBytes<OutOfRange> copy;  // destroyed through the throw info, not by this frame
    ::new (copy.get()) OutOfRange(*this);
    ThrowByValue(copy.get(), game::throw_info::kStdOutOfRange);
}

void __fastcall Bitset_Xran(const void* self, void* edx);
void __fastcall Bitset_Xran_58b520(const void* self, void* edx);
void __fastcall Bitset_Xran_596570(const void* self, void* edx);
void __fastcall LogicError_Doraise(const LogicError* self, void* edx);
void __fastcall OutOfRange_Doraise(const OutOfRange* self, void* edx);
using XranFn = decltype(&Bitset_Xran);
using LogicDoraiseFn = decltype(&LogicError_Doraise);
using RangeDoraiseFn = decltype(&OutOfRange_Doraise);
LogicError* __fastcall LogicError_Copy(LogicError* self, void* edx, const LogicError* x);
OutOfRange* __fastcall OutOfRange_Copy(OutOfRange* self, void* edx, const OutOfRange* x);

S3RE_HOOK(0x00559550, Bitset_Xran, decltype(&Bitset_Xran), Original_Bitset_Xran, Bitset_Xran);
S3RE_HOOK(0x0058b520, Bitset_Xran_58b520, decltype(&Bitset_Xran_58b520), Original_Bitset_Xran_58b520, Bitset_Xran_58b520);
S3RE_HOOK(0x00596570, Bitset_Xran_596570, decltype(&Bitset_Xran_596570), Original_Bitset_Xran_596570, Bitset_Xran_596570);

// Purpose: The error of a std::bitset when a bit position is out of range
// (the computer players' per-building-type and per-settler bit sets):
// throws std::out_of_range("invalid bitset<N> position").
void __fastcall Bitset_Xran(const void* /*self*/, void* /*edx*/) {
    ThrowInvalidBitsetPosition();
}

// Purpose: The same bitset error, compiled into another object file.
void __fastcall Bitset_Xran_58b520(const void* /*self*/, void* /*edx*/) {
    ThrowInvalidBitsetPosition();
}

// Purpose: The same bitset error, compiled into a third object file.
void __fastcall Bitset_Xran_596570(const void* /*self*/, void* /*edx*/) {
    ThrowInvalidBitsetPosition();
}

S3RE_HOOK(0x005597a0, LogicError_Doraise, decltype(&LogicError_Doraise), Original_LogicError_Doraise, LogicError_Doraise);
S3RE_HOOK(0x00559830, OutOfRange_Doraise, decltype(&OutOfRange_Doraise), Original_OutOfRange_Doraise, OutOfRange_Doraise);

// Purpose: logic_error's _Doraise virtual (what raise() calls): throws a
// copy of the error (throw *this).
void __fastcall LogicError_Doraise(const LogicError* self, void* /*edx*/) {
    self->LogicError::Doraise();
}

// Purpose: out_of_range's _Doraise virtual: throws a copy of the error.
void __fastcall OutOfRange_Doraise(const OutOfRange* self, void* /*edx*/) {
    self->OutOfRange::Doraise();
}

using CopyFn = decltype(&LogicError_Copy);
using RangeCopyFn = decltype(&OutOfRange_Copy);

const char* __fastcall LogicError_What(const LogicError* self, void* edx);
void __fastcall LogicError_Destroy(LogicError* self, void* edx);
LogicError* __fastcall LogicError_DeletingDestructor(LogicError* self, void* edx, std::uint32_t flags);
using WhatFn = decltype(&LogicError_What);
S3RE_HOOK(0x00559630, LogicError_What, WhatFn, Original_LogicError_What, LogicError_What);

// Purpose: The error message of a standard library error (what()), shown
// when the game reports one.
const char* __fastcall LogicError_What(const LogicError* self, void* /*edx*/) {
    return self->LogicError::What();
}

using DestroyFn = decltype(&LogicError_Destroy);
S3RE_HOOK(0x005597e0, LogicError_Destroy, DestroyFn, Original_LogicError_Destroy, LogicError_Destroy);

// Purpose: Destructor of std::logic_error (and the errors derived from it):
// releases the message, then runs exception's destructor.
void __fastcall LogicError_Destroy(LogicError* self, void* /*edx*/) {
    self->LogicError::~LogicError();
}

using DeletingDestructorFn = decltype(&LogicError_DeletingDestructor);
S3RE_HOOK(0x005597c0, LogicError_DeletingDestructor, DeletingDestructorFn,
          Original_LogicError_DeletingDestructor, LogicError_DeletingDestructor);

// Purpose: The compiler's deleting destructor of std::logic_error: destroys
// the object and frees it when bit 0 of flags is set.
LogicError* __fastcall LogicError_DeletingDestructor(LogicError* self, void* /*edx*/, std::uint32_t flags) {
    LogicError_Destroy(self, nullptr);
    if ((flags & 1) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

S3RE_HOOK(0x00559640, LogicError_Copy, decltype(&LogicError_Copy), Original_LogicError_Copy, LogicError_Copy);

// Purpose: Copy constructor of std::logic_error (used when an error is
// thrown or caught by value).
LogicError* __fastcall LogicError_Copy(LogicError* self, void* /*edx*/, const LogicError* x) {
    return ::new (self) LogicError(*x);
}

S3RE_HOOK(0x00559850, OutOfRange_Copy, decltype(&OutOfRange_Copy), Original_OutOfRange_Copy, OutOfRange_Copy);

// Purpose: Copy constructor of std::out_of_range (the "invalid position"
// error).
OutOfRange* __fastcall OutOfRange_Copy(OutOfRange* self, void* /*edx*/, const OutOfRange* x) {
    return ::new (self) OutOfRange(*x);
}

}  // namespace s3re::msvc6
