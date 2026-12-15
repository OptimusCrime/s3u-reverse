// The C runtime's `exception` class and std::length_error (MSVC 6.0), the
// parts compiled into the CRT's object files (libs-r11; logic_error and
// out_of_range are in msvc6/exceptions.cpp). All thiscall.
//
// exception (0xc bytes: +0 vtable 0x65de1c, +4 what text, +8 "free the
// text" flag):
//   0x006215c3 exception(const char* const& what) ret 4: a heap copy of the
//              text (strlen 0x622c50 + 1 bytes; left null if new fails, no
//              copy then), flag 1; EAX = this.
//   0x00621600 exception(const exception&) ret 4: the flag copied; with it a
//              heap copy of the text (stored first, then the source's text
//              read again: copied onto itself, the new block is copied onto
//              itself), without it the same pointer; EAX = this.
//   0x0062164a ~exception(): vtable 0x65de1c, the text deleted if flagged.
// std::length_error (0x1c bytes like logic_error, vtable 0x65db54):
//   0x0061e554 logic_error(const string&) ret 4: exception(""), the message
//              (allocator byte from the argument, _Tidy(false), then
//              assign(s, 0, npos) 0x401d60), vtable logic_error 0x65a548;
//              EAX = this. (length_error's constructor calls it.)
//   0x0061e62e length_error(const length_error&) ret 4: logic_error's copy
//              0x559640, then its vtable; EAX = this.
//   0x0061e5b8 ~length_error(): vtable logic_error, the message's _Tidy(true)
//              0x402170, ~exception.
//   0x0061e612 scalar deleting destructor (flags) ret 4.
//   0x0061e5f5 _Doraise(): throws a copy by value (throw info 0x690650).
// The RTTI runtime's errors (exception's layout):
//   0x0061f8ba __non_rtti_object(const char* what) ret 4 (__RTtypeid):
//              exception(&what), vtable 0x65dbf4; EAX = this.
//   0x0061fb07 bad_cast(const char* const& what) ret 4 (__RTDynamicCast):
//              exception(what), vtable 0x65dc80; EAX = this.

#include "game/call.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h).
std::size_t __cdecl Crt_strlen(const char* s);                              // msvc6/crt_strings.cpp
char* __cdecl Crt_strcpy(char* to, const char* from);                       // msvc6/crt_misc.cpp
void* __fastcall LogicError_Copy(void* self, void* edx, const void* x);     // msvc6/exceptions.cpp
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp

namespace {

#pragma pack(push, 1)
struct Exception {
    std::uint32_t vtable;  // +0x00
    char* what;            // +0x04
    std::int32_t owned;    // +0x08 the text is a heap copy
};
struct StdError {
    Exception base;   // +0x00
    String message;   // +0x0c
};
#pragma pack(pop)
static_assert(sizeof(Exception) == 0xc);
static_assert(sizeof(StdError) == 0x1c);

using CopyFn = void*(__fastcall*)(void* self, void* edx, const void* x);
using DestroyFn = void(__fastcall*)(void* self, void* edx);

const auto CrtStrlen = S3RE_CALL(0x00622c50, Crt_strlen);
const auto CrtStrcpy = S3RE_CALL(0x00627330, Crt_strcpy);
constexpr std::uintptr_t kExceptionFromText = 0x006215c3;
constexpr std::uintptr_t kExceptionDestroy = 0x0062164a;
constexpr std::uintptr_t kLogicErrorCopy = 0x00559640;
constexpr std::uintptr_t kLengthErrorCopy = 0x0061e62e;
constexpr std::uintptr_t kLengthErrorDestroy = 0x0061e5b8;
constexpr std::uintptr_t kCxxThrowException = 0x0061f027;

// The text's heap copy, stored before the copy is made: the source text is
// read again afterwards (as in the original; for an exception copied onto
// itself that is the new block).
void CopyTextTo(char** to, const char* const* text) {
    char* const copy = static_cast<char*>(GameOperatorNew(static_cast<std::uint32_t>(CrtStrlen(*text) + 1)));
    *to = copy;
    if (copy != nullptr) {
        CrtStrcpy(copy, *text);
    }
}

}  // namespace

using FromTextFn = void*(__fastcall*)(void* self, void* edx, const char* const* what);
using FromStringFn = void*(__fastcall*)(void* self, void* edx, const String* message);
using DeletingFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t flags);

void* __fastcall Exception_FromText(void* self, void* edx, const char* const* what);
void* __fastcall Exception_Copy(void* self, void* edx, const void* x);
void __fastcall Exception_Destroy(void* self, void* edx);
void* __fastcall LogicError_FromString(void* self, void* edx, const String* message);
void* __fastcall LengthError_Copy(void* self, void* edx, const void* x);
void __fastcall LengthError_Destroy(void* self, void* edx);
void* __fastcall LengthError_DeletingDestructor(void* self, void* edx, std::uint32_t flags);
void __fastcall LengthError_Doraise(void* self, void* edx);
using FromTextValueFn = void*(__fastcall*)(void* self, void* edx, const char* what);
void* __fastcall NonRttiObject_Construct(void* self, void* edx, const char* what);
void* __fastcall BadCast_Construct(void* self, void* edx, const char* const* what);

S3RE_HOOK(0x006215c3, Exception_FromText, FromTextFn, Original_Exception_FromText, Exception_FromText);
S3RE_HOOK(0x00621600, Exception_Copy, CopyFn, Original_Exception_Copy, Exception_Copy);
S3RE_HOOK(0x0062164a, Exception_Destroy, DestroyFn, Original_Exception_Destroy, Exception_Destroy);
S3RE_HOOK(0x0061e554, LogicError_FromString, FromStringFn, Original_LogicError_FromString, LogicError_FromString);
S3RE_HOOK(0x0061e62e, LengthError_Copy, CopyFn, Original_LengthError_Copy, LengthError_Copy);
S3RE_HOOK(0x0061e5b8, LengthError_Destroy, DestroyFn, Original_LengthError_Destroy, LengthError_Destroy);
S3RE_HOOK(0x0061e612, LengthError_DeletingDestructor, DeletingFn, Original_LengthError_DeletingDestructor,
          LengthError_DeletingDestructor);
S3RE_HOOK(0x0061e5f5, LengthError_Doraise, DestroyFn, Original_LengthError_Doraise, LengthError_Doraise);
S3RE_HOOK(0x0061f8ba, NonRttiObject_Construct, FromTextValueFn, Original_NonRttiObject_Construct,
          NonRttiObject_Construct);
S3RE_HOOK(0x0061fb07, BadCast_Construct, FromTextFn, Original_BadCast_Construct, BadCast_Construct);

// Purpose: Constructor of the C runtime's exception class from a text (a
// heap copy that the destructor frees).
void* __fastcall Exception_FromText(void* self, void* /*edx*/, const char* const* what) {
    Exception* const e = static_cast<Exception*>(self);
    e->vtable = game::vtables::kCrtException;
    CopyTextTo(&e->what, what);
    e->owned = 1;
    return self;
}

// Purpose: Copy constructor of the C runtime's exception class.
void* __fastcall Exception_Copy(void* self, void* /*edx*/, const void* x) {
    Exception* const e = static_cast<Exception*>(self);
    const Exception* const from = static_cast<const Exception*>(x);
    e->vtable = game::vtables::kCrtException;
    e->owned = from->owned;
    if (from->owned != 0) {
        CopyTextTo(&e->what, &from->what);
    } else {
        e->what = from->what;
    }
    return self;
}

// Purpose: Destructor of the C runtime's exception class.
void __fastcall Exception_Destroy(void* self, void* /*edx*/) {
    Exception* const e = static_cast<Exception*>(self);
    e->vtable = game::vtables::kCrtException;
    if (e->owned != 0) {
        GameOperatorDelete(e->what);
    }
}

// Purpose: Constructor of std::logic_error from a message (and of the
// length_error std::_Xlen throws).
void* __fastcall LogicError_FromString(void* self, void* /*edx*/, const String* message) {
    StdError* const error = static_cast<StdError*>(self);
    const char* empty = game::texts::kEmpty.c_str();
    S3RE_CALL(kExceptionFromText, Exception_FromText)(self, nullptr, &empty);
    error->message.allocator = message->allocator;
    String_Tidy(&error->message, nullptr, 0);
    String_AssignSubstr(&error->message, nullptr, message, 0, detail::Npos());
    error->base.vtable = game::vtables::kStdLogicError;
    return self;
}

// Purpose: Copy constructor of std::length_error.
void* __fastcall LengthError_Copy(void* self, void* /*edx*/, const void* x) {
    S3RE_CALL(kLogicErrorCopy, LogicError_Copy)(self, nullptr, x);
    static_cast<StdError*>(self)->base.vtable = game::vtables::kStdLengthError;
    return self;
}

// Purpose: Destructor of std::length_error (logic_error's: the message,
// then exception's destructor).
void __fastcall LengthError_Destroy(void* self, void* /*edx*/) {
    StdError* const error = static_cast<StdError*>(self);
    error->base.vtable = game::vtables::kStdLogicError;
    String_Tidy(&error->message, nullptr, 1);
    S3RE_CALL(kExceptionDestroy, Exception_Destroy)(self, nullptr);
}

// Purpose: The compiler's deleting destructor of std::length_error.
void* __fastcall LengthError_DeletingDestructor(void* self, void* /*edx*/, std::uint32_t flags) {
    S3RE_CALL(kLengthErrorDestroy, LengthError_Destroy)(self, nullptr);
    if ((flags & 1) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

// Purpose: length_error's _Doraise virtual: throws a copy of the error.
void __fastcall LengthError_Doraise(void* self, void* /*edx*/) {
    alignas(4) std::uint8_t copy[sizeof(StdError)];
    S3RE_CALL(kLengthErrorCopy, LengthError_Copy)(copy, nullptr, self);
    S3RE_CALL(kCxxThrowException, Crt_CxxThrowException)(
        copy, reinterpret_cast<const void*>(game::throw_info::kStdLengthError));
    __assume(0);
}

// Purpose: Constructor of the error __RTtypeid throws for an object
// without run-time type information.
void* __fastcall NonRttiObject_Construct(void* self, void* /*edx*/, const char* what) {
    S3RE_CALL(kExceptionFromText, Exception_FromText)(self, nullptr, &what);
    static_cast<Exception*>(self)->vtable = game::vtables::kNonRttiObject;
    return self;
}

// Purpose: Constructor of the error a failed dynamic_cast to a reference
// throws (bad_cast).
void* __fastcall BadCast_Construct(void* self, void* /*edx*/, const char* const* what) {
    S3RE_CALL(kExceptionFromText, Exception_FromText)(self, nullptr, what);
    static_cast<Exception*>(self)->vtable = game::vtables::kBadCast;
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: random texts and messages (empty, short, shared buffers), the
// "free the text" flag set or not, the copy onto a random object; the
// throw caught with SEH and the thrown copy compared by contents. Compared:
// every field, texts by contents (heap copies have different addresses).

namespace {

const char* const kTexts[] = {"", "string too long", "invalid string position", "x"};

void FillError(test::Rng& rng, StdError& e) {
    rng.Fill(&e, sizeof(e));
    e.base.what = const_cast<char*>(kTexts[rng.Below(4)]);
    e.base.owned = 0;
    const char* text = kTexts[rng.Below(4)];
    e.message.ptr = nullptr;
    e.message.len = 0;
    e.message.res = 0;
    String_AssignChars(&e.message, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
}

// thrown: copies of thrown objects, whose owned text the unwinding freed.
bool SameError(test::Context& ctx, const StdError& a, const StdError& b, bool withMessage, bool thrown) {
    bool same = S3RE_EXPECT_EQ(a.base.vtable, b.base.vtable) && S3RE_EXPECT_EQ(a.base.owned, b.base.owned);
    same &= S3RE_EXPECT_EQ(a.base.what == nullptr, b.base.what == nullptr);
    if (same && a.base.what != nullptr && !(thrown && a.base.owned != 0)) {
        same &= S3RE_EXPECT_EQ(std::strcmp(a.base.what, b.base.what), 0);
        same &= S3RE_EXPECT_EQ(a.base.owned == 0 ? a.base.what == b.base.what : a.base.what != b.base.what, true);
    }
    if (withMessage) {
        same &= S3RE_EXPECT_EQ(a.message.allocator, b.message.allocator) &&
                S3RE_EXPECT_EQ(a.message.len, b.message.len) && S3RE_EXPECT_EQ(a.message.res, b.message.res);
        same &= S3RE_EXPECT_EQ(a.message.ptr == nullptr, b.message.ptr == nullptr);
        if (same && a.message.ptr != nullptr) {
            same &= S3RE_EXPECT_MEM_EQ(a.message.ptr, b.message.ptr, a.message.len + 1);
        }
    }
    return same;
}

struct ErrorOps {
    FromTextValueFn nonRtti;
    FromTextFn badCast;
    FromTextFn fromText;
    CopyFn exceptionCopy;
    DestroyFn exceptionDestroy;
    FromStringFn fromString;
    CopyFn lengthCopy;
    DestroyFn lengthDestroy;
    DestroyFn doraise;
};

// The object a _Doraise threw, copied out in the SEH filter.
int CopyThrown(const EXCEPTION_POINTERS* pointers, StdError* out, std::uintptr_t* info) {
    const EXCEPTION_RECORD* record = pointers->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    std::memcpy(out, reinterpret_cast<const void*>(record->ExceptionInformation[1]), sizeof(*out));
    *info = record->ExceptionInformation[2];
    return EXCEPTION_EXECUTE_HANDLER;
}

bool RaiseCaught(DestroyFn doraise, const StdError* error, StdError* out, std::uintptr_t* info) {
    __try {
        doraise(const_cast<StdError*>(error), nullptr);
    } __except (CopyThrown(GetExceptionInformation(), out, info)) {
        return true;
    }
    return false;
}

void CompareErrors(test::Context& ctx, const ErrorOps& candidate, int cases) {
    const ErrorOps original{Original_NonRttiObject_Construct, Original_BadCast_Construct, Original_Exception_FromText,  Original_Exception_Copy,  Original_Exception_Destroy,
                            Original_LogicError_FromString, Original_LengthError_Copy, Original_LengthError_Destroy,
                            Original_LengthError_Doraise};
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        const int op = static_cast<int>(rng.Below(7));
        StdError source;
        FillError(rng, source);
        source.base.vtable = game::vtables::kStdLengthError;
        if (rng.Chance(1, 2)) {
            source.base.owned = 1;
            source.base.what = static_cast<char*>(GameOperatorNew(8));
            std::strcpy(source.base.what, "owned");
        }
        StdError results[2];
        bool same = true;
        for (int k = 0; k < 2; ++k) {
            const ErrorOps& ops = k == 0 ? original : candidate;
            StdError& r = results[k];
            rng.Fill(&r, sizeof(r));
            r.message.ptr = nullptr;
            switch (op) {
            case 0: {
                const char* text = kTexts[i % 4];
                ops.fromText(&r, nullptr, &text);
                break;
            }
            case 1: ops.exceptionCopy(&r, nullptr, &source); break;
            case 2: ops.fromString(&r, nullptr, &source.message); break;
            case 3: ops.lengthCopy(&r, nullptr, &source); break;
            case 5: ops.nonRtti(&r, nullptr, kTexts[i % 4]); break;
            case 6: {
                const char* text = kTexts[i % 4];
                ops.badCast(&r, nullptr, &text);
                break;
            }
            default: {
                std::uintptr_t info = 0;
                const bool threw = RaiseCaught(ops.doraise, &source, &r, &info);
                same &= S3RE_EXPECT(threw) && S3RE_EXPECT_EQ(info, game::throw_info::kStdLengthError);
                break;
            }
            }
        }
        same &= SameError(ctx, results[0], results[1], op >= 2 && op <= 4, op == 4);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d", i, op);
            return;
        }
        // Destroy the results with the two destructors (each its own copy;
        // a thrown copy was destroyed by the unwinding already).
        for (int k = 0; k < 2 && op != 4; ++k) {
            const ErrorOps& ops = k == 0 ? original : candidate;
            if (op >= 2 && op <= 4) {
                ops.lengthDestroy(&results[k], nullptr);
            } else {
                ops.exceptionDestroy(&results[k], nullptr);
            }
            same &= S3RE_EXPECT_EQ(results[k].base.vtable,
                                   op >= 2 ? game::vtables::kCrtException : game::vtables::kCrtException);
        }
        if (op == 2 || op == 3) {
            same &= S3RE_EXPECT_EQ(results[0].message.len, results[1].message.len);
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: destroy after op %d", i, op);
            return;
        }
    }
}

void* __fastcall WrongExceptionCopy(void* self, void* edx, const void* x) {
    Exception_Copy(self, edx, x);
    static_cast<Exception*>(self)->owned = 1;  // wrong: always owned
    return self;
}

}  // namespace

S3RE_TEST(ExceptionClasses_MatchOriginal) {
    CompareErrors(ctx,
                  {&NonRttiObject_Construct, &BadCast_Construct, &Exception_FromText, &Exception_Copy, &Exception_Destroy, &LogicError_FromString,
                   &LengthError_Copy, &LengthError_Destroy, &LengthError_Doraise},
                  3000);
}

S3RE_TEST(ExceptionClasses_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareErrors(probe,
                  {&NonRttiObject_Construct, &BadCast_Construct, &Exception_FromText, &WrongExceptionCopy, &Exception_Destroy, &LogicError_FromString,
                   &LengthError_Copy, &LengthError_Destroy, &LengthError_Doraise},
                  500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
