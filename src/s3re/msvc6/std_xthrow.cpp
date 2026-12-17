// The MSVC 6.0 STL's error throwers (std::_Xlen and std::_Xran, xstring's
// out-of-line helpers, libs-r12). Both cdecl, no arguments, never return.
//
//   0x0061e4fa std::_Xlen(): throw length_error(string("string too long"))
//   0x0061e646 std::_Xran(): throw out_of_range(string("invalid string
//              position"))
// Each builds the message in a local std::string (its allocator byte is an
// uninitialized stack byte in the original: [ebp-0Dh] copied to [ebp-20h];
// _Tidy(false) 0x402170, then assign(text, strlen) 0x4021c0), constructs
// the error with logic_error's constructor 0x61e554, sets the derived
// vtable and throws it by value (_CxxThrowException 0x61f027; throw info
// 0x690650 / 0x67ef00). While the error is thrown the local string is
// destroyed by the unwinding (the original's unwind action 0x6547a8:
// _Tidy(true) 0x401d20); ours does that with a destructor.

#include "game/call.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h).
std::size_t __cdecl Crt_strlen(const char* s);                                         // msvc6/crt_strings.cpp
void* __fastcall LogicError_FromString(void* self, void* edx, const String* message);  // msvc6/exception_classes.cpp
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);             // msvc6/crt_support.cpp

namespace {

const auto CrtStrlen = S3RE_CALL(0x00622c50, Crt_strlen);
const auto StringTidy = S3RE_CALL(0x00402170, String_Tidy);
const auto StringTidyFree = S3RE_CALL(0x00401d20, String_TidyFree);
const auto StringAssignChars = S3RE_CALL(0x004021c0, String_AssignChars);
const auto LogicErrorFromString = S3RE_CALL(0x0061e554, LogicError_FromString);
const auto CxxThrowException = S3RE_CALL(0x0061f027, Crt_CxxThrowException);

constexpr std::size_t kStdErrorBytes = 0x1c;  // logic_error and its derived classes

// The message string; the unwinding of the throw destroys it.
struct MessageString {
    String s;
    ~MessageString() { StringTidyFree(&s, nullptr); }
};

[[noreturn]] void ThrowStdError(const char* text, std::uint32_t vtable, std::uintptr_t info) {
    MessageString message;
    message.s.allocator = 0;  // an uninitialized stack byte in the original (never read)
    StringTidy(&message.s, nullptr, 0);
    StringAssignChars(&message.s, nullptr, text, static_cast<std::uint32_t>(CrtStrlen(text)));
    alignas(4) std::uint8_t error[kStdErrorBytes];
    LogicErrorFromString(error, nullptr, &message.s);
    *reinterpret_cast<std::uint32_t*>(error) = vtable;
    CxxThrowException(error, reinterpret_cast<const void*>(info));
    __assume(0);
}

}  // namespace

using ThrowerFn = void(__cdecl*)();

void __cdecl Std_Xlen();
void __cdecl Std_Xran();

S3RE_HOOK(0x0061e4fa, Std_Xlen, decltype(&Std_Xlen), Original_Std_Xlen, Std_Xlen);
S3RE_HOOK(0x0061e646, Std_Xran, decltype(&Std_Xran), Original_Std_Xran, Std_Xran);

// Purpose: Throws std::length_error("string too long") (a string would grow
// past max_size).
void __cdecl Std_Xlen() {
    ThrowStdError(game::texts::kStdStringTooLong.c_str(), game::vtables::kStdLengthError,
                  game::throw_info::kStdLengthError);
}

// Purpose: Throws std::out_of_range("invalid string position") (a string
// position past the end).
void __cdecl Std_Xran() {
    ThrowStdError(game::texts::kStdInvalidStringPosition.c_str(), game::vtables::kStdOutOfRange,
                  game::throw_info::kStdOutOfRange);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: each thrower run, the throw caught with SEH; compared in the filter:
// the throw info and the thrown error (vtable, owned flag, the what text by
// contents, the message string's length, capacity and text; not its
// allocator byte, uninitialized in the original). The deliberately wrong
// thrower throws _Xran's error from _Xlen.

namespace {

#pragma pack(push, 1)
struct StdError {
    std::uint32_t vtable;  // +0x00
    const char* what;      // +0x04
    std::int32_t owned;    // +0x08
    String message;        // +0x0c
};
#pragma pack(pop)
static_assert(sizeof(StdError) == kStdErrorBytes);

struct Caught {
    bool caught = false;
    std::uintptr_t info = 0;
    std::uint32_t vtable = 0;
    std::int32_t owned = 0;
    char what[32] = {};
    std::uint32_t len = 0;
    std::uint32_t res = 0;
    char text[32] = {};
};

int CaptureError(const EXCEPTION_POINTERS* pointers, Caught* out) {
    const EXCEPTION_RECORD* record = pointers->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    const auto* error = reinterpret_cast<const StdError*>(record->ExceptionInformation[1]);
    out->caught = true;
    out->info = record->ExceptionInformation[2];
    out->vtable = error->vtable;
    out->owned = error->owned;
    if (error->what != nullptr) {
        strncpy_s(out->what, error->what, sizeof(out->what) - 1);
    }
    out->len = error->message.len;
    out->res = error->message.res;
    if (error->message.ptr != nullptr) {
        strncpy_s(out->text, error->message.ptr, sizeof(out->text) - 1);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

Caught Run(ThrowerFn thrower) {
    Caught caught;
    __try {
        thrower();
    } __except (CaptureError(GetExceptionInformation(), &caught)) {
    }
    return caught;
}

void CompareThrowers(test::Context& ctx, ThrowerFn ourXlen, ThrowerFn ourXran) {
    for (int i = 0; i < 20; ++i) {
        const bool xlen = (i & 1) == 0;
        const Caught a = Run(xlen ? Original_Std_Xlen : Original_Std_Xran);
        const Caught b = Run(xlen ? ourXlen : ourXran);
        S3RE_EXPECT(a.caught);
        S3RE_EXPECT_EQ(a.caught, b.caught);
        S3RE_EXPECT_EQ(a.info, b.info);
        S3RE_EXPECT_EQ(a.vtable, b.vtable);
        S3RE_EXPECT_EQ(a.owned, b.owned);
        S3RE_EXPECT_EQ(std::strcmp(a.what, b.what), 0);
        S3RE_EXPECT_EQ(a.len, b.len);
        S3RE_EXPECT_EQ(a.res, b.res);
        S3RE_EXPECT_EQ(std::strcmp(a.text, b.text), 0);
    }
}

void __cdecl WrongStdXlen() {
    Std_Xran();
}

}  // namespace

S3RE_TEST(StdXthrow_MatchOriginal) {
    CompareThrowers(ctx, &Std_Xlen, &Std_Xran);
}

S3RE_TEST(StdXthrow_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 0x5E240004, true);
    CompareThrowers(probe, &WrongStdXlen, &Std_Xran);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
