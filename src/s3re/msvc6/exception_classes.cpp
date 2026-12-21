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
#include "msvc6/exception.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "msvc6/throw.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h).
std::size_t __cdecl Crt_strlen(const char* s);                              // msvc6/crt_strings.cpp
char* __cdecl Crt_strcpy(char* to, const char* from);                       // msvc6/crt_misc.cpp
LogicError* __fastcall LogicError_Copy(LogicError* self, void* edx, const LogicError* x);  // msvc6/exceptions.cpp

namespace {

const auto CrtStrlen = S3RE_CALL(0x00622c50, Crt_strlen);
const auto CrtStrcpy = S3RE_CALL(0x00627330, Crt_strcpy);
constexpr std::uintptr_t kExceptionFromText = 0x006215c3;
constexpr std::uintptr_t kExceptionDestroy = 0x0062164a;
constexpr std::uintptr_t kLogicErrorCopy = 0x00559640;
constexpr std::uintptr_t kLengthErrorCopy = 0x0061e62e;
constexpr std::uintptr_t kLengthErrorDestroy = 0x0061e5b8;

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

Exception* __fastcall Exception_FromText(Exception* self, void* edx, const char* const* what);
Exception* __fastcall Exception_Copy(Exception* self, void* edx, const Exception* x);
void __fastcall Exception_Destroy(Exception* self, void* edx);
LogicError* __fastcall LogicError_FromString(LogicError* self, void* edx, const String* message);
LengthError* __fastcall LengthError_Copy(LengthError* self, void* edx, const LengthError* x);
void __fastcall LengthError_Destroy(LengthError* self, void* edx);
LengthError* __fastcall LengthError_DeletingDestructor(LengthError* self, void* edx, std::uint32_t flags);
void __fastcall LengthError_Doraise(LengthError* self, void* edx);
NonRttiObject* __fastcall NonRttiObject_Construct(NonRttiObject* self, void* edx, const char* what);
BadCast* __fastcall BadCast_Construct(BadCast* self, void* edx, const char* const* what);

using FromTextFn = decltype(&Exception_FromText);
using CopyFn = decltype(&Exception_Copy);
using DestroyFn = decltype(&Exception_Destroy);
using BadCastFn = decltype(&BadCast_Construct);
using LengthCopyFn = decltype(&LengthError_Copy);
using LengthDestroyFn = decltype(&LengthError_Destroy);
using DoraiseFn = decltype(&LengthError_Doraise);

S3RE_HOOK(0x006215c3, Exception_FromText, decltype(&Exception_FromText), Original_Exception_FromText, Exception_FromText);
S3RE_HOOK(0x00621600, Exception_Copy, decltype(&Exception_Copy), Original_Exception_Copy, Exception_Copy);
S3RE_HOOK(0x0062164a, Exception_Destroy, decltype(&Exception_Destroy), Original_Exception_Destroy, Exception_Destroy);
using FromStringFn = decltype(&LogicError_FromString);
S3RE_HOOK(0x0061e554, LogicError_FromString, FromStringFn, Original_LogicError_FromString, LogicError_FromString);
S3RE_HOOK(0x0061e62e, LengthError_Copy, decltype(&LengthError_Copy), Original_LengthError_Copy, LengthError_Copy);
S3RE_HOOK(0x0061e5b8, LengthError_Destroy, decltype(&LengthError_Destroy), Original_LengthError_Destroy, LengthError_Destroy);
using DeletingFn = decltype(&LengthError_DeletingDestructor);
S3RE_HOOK(0x0061e612, LengthError_DeletingDestructor, DeletingFn, Original_LengthError_DeletingDestructor,
          LengthError_DeletingDestructor);
S3RE_HOOK(0x0061e5f5, LengthError_Doraise, decltype(&LengthError_Doraise), Original_LengthError_Doraise, LengthError_Doraise);
using FromTextValueFn = decltype(&NonRttiObject_Construct);
S3RE_HOOK(0x0061f8ba, NonRttiObject_Construct, FromTextValueFn, Original_NonRttiObject_Construct,
          NonRttiObject_Construct);
S3RE_HOOK(0x0061fb07, BadCast_Construct, decltype(&BadCast_Construct), Original_BadCast_Construct, BadCast_Construct);

// Purpose: Constructor of the C runtime's exception class from a text (a
// heap copy that the destructor frees).
Exception* __fastcall Exception_FromText(Exception* self, void* /*edx*/, const char* const* what) {
    self->vtable = game::vtables::kCrtException;
    CopyTextTo(&self->what, what);
    self->owned = 1;
    return self;
}

// Purpose: Copy constructor of the C runtime's exception class.
Exception* __fastcall Exception_Copy(Exception* self, void* /*edx*/, const Exception* x) {
    self->vtable = game::vtables::kCrtException;
    self->owned = x->owned;
    if (x->owned != 0) {
        CopyTextTo(&self->what, &x->what);
    } else {
        self->what = x->what;
    }
    return self;
}

// Purpose: Destructor of the C runtime's exception class.
void __fastcall Exception_Destroy(Exception* self, void* /*edx*/) {
    self->vtable = game::vtables::kCrtException;
    if (self->owned != 0) {
        GameOperatorDelete(self->what);
    }
}

// Purpose: Constructor of std::logic_error from a message (and of the
// length_error std::_Xlen throws).
LogicError* __fastcall LogicError_FromString(LogicError* self, void* /*edx*/, const String* message) {
    const char* empty = game::texts::kEmpty.c_str();
    S3RE_CALL(kExceptionFromText, Exception_FromText)(self, nullptr, &empty);
    self->message.allocator = message->allocator;
    String_Tidy(&self->message, nullptr, 0);
    String_AssignSubstr(&self->message, nullptr, message, 0, detail::Npos());
    self->vtable = game::vtables::kStdLogicError;
    return self;
}

// Purpose: Copy constructor of std::length_error.
LengthError* __fastcall LengthError_Copy(LengthError* self, void* /*edx*/, const LengthError* x) {
    S3RE_CALL(kLogicErrorCopy, LogicError_Copy)(self, nullptr, x);
    self->vtable = game::vtables::kStdLengthError;
    return self;
}

// Purpose: Destructor of std::length_error (logic_error's: the message,
// then exception's destructor).
void __fastcall LengthError_Destroy(LengthError* self, void* /*edx*/) {
    self->vtable = game::vtables::kStdLogicError;
    String_Tidy(&self->message, nullptr, 1);
    S3RE_CALL(kExceptionDestroy, Exception_Destroy)(self, nullptr);
}

// Purpose: The compiler's deleting destructor of std::length_error.
LengthError* __fastcall LengthError_DeletingDestructor(LengthError* self, void* /*edx*/, std::uint32_t flags) {
    S3RE_CALL(kLengthErrorDestroy, LengthError_Destroy)(self, nullptr);
    if ((flags & 1) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

// Purpose: length_error's _Doraise virtual: throws a copy of the error.
void __fastcall LengthError_Doraise(LengthError* self, void* /*edx*/) {
    LengthError copy;
    S3RE_CALL(kLengthErrorCopy, LengthError_Copy)(&copy, nullptr, self);
    msvc6::ThrowObject(&copy, game::throw_info::kStdLengthError);
    __assume(0);
}

// Purpose: Constructor of the error __RTtypeid throws for an object
// without run-time type information.
NonRttiObject* __fastcall NonRttiObject_Construct(NonRttiObject* self, void* /*edx*/, const char* what) {
    S3RE_CALL(kExceptionFromText, Exception_FromText)(self, nullptr, &what);
    self->vtable = game::vtables::kNonRttiObject;
    return self;
}

// Purpose: Constructor of the error a failed dynamic_cast to a reference
// throws (bad_cast).
BadCast* __fastcall BadCast_Construct(BadCast* self, void* /*edx*/, const char* const* what) {
    S3RE_CALL(kExceptionFromText, Exception_FromText)(self, nullptr, what);
    self->vtable = game::vtables::kBadCast;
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

// The objects a test case works on: each operation's class (they share
// exception's fields; logic_error's message only in `length`).
union AnyError {
    LengthError length;     // exception's and logic_error's functions take it as their base
    NonRttiObject nonRtti;  // op 5
    BadCast badCast;        // op 6
};

void FillError(test::Rng& rng, LengthError& e) {
    rng.Fill(&e, sizeof(e));
    e.what = const_cast<char*>(kTexts[rng.Below(4)]);
    e.owned = 0;
    const char* text = kTexts[rng.Below(4)];
    e.message.ptr = nullptr;
    e.message.len = 0;
    e.message.res = 0;
    String_AssignChars(&e.message, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
}

// thrown: copies of thrown objects, whose owned text the unwinding freed.
bool SameError(test::Context& ctx, const LengthError& a, const LengthError& b, bool withMessage, bool thrown) {
    bool same = S3RE_EXPECT_EQ(a.vtable, b.vtable) && S3RE_EXPECT_EQ(a.owned, b.owned);
    same &= S3RE_EXPECT_EQ(a.what == nullptr, b.what == nullptr);
    if (same && a.what != nullptr && !(thrown && a.owned != 0)) {
        same &= S3RE_EXPECT_EQ(std::strcmp(a.what, b.what), 0);
        same &= S3RE_EXPECT_EQ(a.owned == 0 ? a.what == b.what : a.what != b.what, true);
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
    BadCastFn badCast;
    FromTextFn fromText;
    CopyFn exceptionCopy;
    DestroyFn exceptionDestroy;
    FromStringFn fromString;
    LengthCopyFn lengthCopy;
    LengthDestroyFn lengthDestroy;
    DoraiseFn doraise;
};

// The object a _Doraise threw, copied out in the SEH filter.
int CopyThrown(const EXCEPTION_POINTERS* pointers, LengthError* out, std::uintptr_t* info) {
    const EXCEPTION_RECORD* record = pointers->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    std::memcpy(out, reinterpret_cast<const void*>(record->ExceptionInformation[1]), sizeof(*out));
    *info = record->ExceptionInformation[2];
    return EXCEPTION_EXECUTE_HANDLER;
}

bool RaiseCaught(DoraiseFn doraise, LengthError* error, LengthError* out, std::uintptr_t* info) {
    __try {
        doraise(error, nullptr);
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
        LengthError source;
        FillError(rng, source);
        source.vtable = game::vtables::kStdLengthError;
        if (rng.Chance(1, 2)) {
            source.owned = 1;
            source.what = static_cast<char*>(GameOperatorNew(8));
            std::strcpy(source.what, "owned");
        }
        AnyError results[2];
        bool same = true;
        for (int k = 0; k < 2; ++k) {
            const ErrorOps& ops = k == 0 ? original : candidate;
            AnyError& any = results[k];
            LengthError& r = any.length;
            rng.Fill(&any, sizeof(any));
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
            case 5: ops.nonRtti(&any.nonRtti, nullptr, kTexts[i % 4]); break;
            case 6: {
                const char* text = kTexts[i % 4];
                ops.badCast(&any.badCast, nullptr, &text);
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
        same &= SameError(ctx, results[0].length, results[1].length, op >= 2 && op <= 4, op == 4);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d", i, op);
            return;
        }
        // Destroy the results with the two destructors (each its own copy;
        // a thrown copy was destroyed by the unwinding already).
        for (int k = 0; k < 2 && op != 4; ++k) {
            const ErrorOps& ops = k == 0 ? original : candidate;
            if (op >= 2 && op <= 4) {
                ops.lengthDestroy(&results[k].length, nullptr);
            } else {
                ops.exceptionDestroy(&results[k].length, nullptr);
            }
            same &= S3RE_EXPECT_EQ(results[k].length.vtable,
                                   op >= 2 ? game::vtables::kCrtException : game::vtables::kCrtException);
        }
        if (op == 2 || op == 3) {
            same &= S3RE_EXPECT_EQ(results[0].length.message.len, results[1].length.message.len);
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: destroy after op %d", i, op);
            return;
        }
    }
}

Exception* __fastcall WrongExceptionCopy(Exception* self, void* edx, const Exception* x) {
    Exception_Copy(self, edx, x);
    self->owned = 1;  // wrong: always owned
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
