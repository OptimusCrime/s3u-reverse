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
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h; msvc6/exception_classes.cpp,
// msvc6/crt_support.cpp).
void* __fastcall Exception_FromText(void* self, void* edx, const char* const* what);
void* __fastcall Exception_Copy(void* self, void* edx, const void* x);
void __fastcall Exception_Destroy(void* self, void* edx);
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);

namespace {

constexpr std::uint32_t kMessage = 0x0c;

String* Message(void* self) {
    return reinterpret_cast<String*>(static_cast<std::uint8_t*>(self) + kMessage);
}

const String* Message(const void* self) {
    return reinterpret_cast<const String*>(static_cast<const std::uint8_t*>(self) + kMessage);
}

void SetVtable(void* self, std::uint32_t vtable) {
    *static_cast<std::uint32_t*>(self) = vtable;
}

void ExceptionCopy(void* self, const void* x) {
    S3RE_CALL(0x00621600, Exception_Copy)(self, nullptr, x);
}

void ExceptionDestroy(void* self) {
    S3RE_CALL(0x0062164a, Exception_Destroy)(self, nullptr);
}

// The copy constructors: exception's copy, then the message (shared when
// possible), then the class's own vtable.
void* CopyError(void* self, const void* x, std::uint32_t vtable) {
    ExceptionCopy(self, x);
    String* message = Message(self);
    message->allocator = Message(x)->allocator;
    detail::Clear(message);
    String_AssignSubstr(message, nullptr, Message(x), 0, detail::Npos());
    SetVtable(self, vtable);
    return self;
}

// exception::exception(const char* const& what) 0x6215c3: a heap copy of
// the text, "free it" flag set.
void ExceptionFromText(void* self, const char* const* what) {
    S3RE_CALL(0x006215c3, Exception_FromText)(self, nullptr, what);
}

constexpr std::uintptr_t kCxxThrowException = 0x0061f027;

[[noreturn]] void ThrowByValue(void* object, std::uintptr_t throwInfo) {
    S3RE_CALL(kCxxThrowException, Crt_CxxThrowException)(object, reinterpret_cast<const void*>(throwInfo));
    __assume(false);  // _CxxThrowException never returns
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
    // out_of_range(const string&): logic_error(s) = exception(""), then the
    // message from s (sharing its buffer), then the class's vtable.
    alignas(4) std::uint8_t error[0x1c];
    const char* what = game::texts::kEmpty.c_str();
    ExceptionFromText(error, &what);
    String* message = Message(error);
    message->allocator = temporary.text.allocator;
    String_Tidy(message, nullptr, 0);
    String_AssignSubstr(message, nullptr, &temporary.text, 0, detail::Npos());
    SetVtable(error, game::vtables::kStdOutOfRange);
    ThrowByValue(error, game::throw_info::kStdOutOfRange);
}

}  // namespace

using ThrowerFn = void(__fastcall*)(const void* self, void* edx);

void __fastcall Bitset_Xran(const void* self, void* edx);
void __fastcall Bitset_Xran_58b520(const void* self, void* edx);
void __fastcall Bitset_Xran_596570(const void* self, void* edx);
void __fastcall LogicError_Doraise(const void* self, void* edx);
void __fastcall OutOfRange_Doraise(const void* self, void* edx);
void* __fastcall LogicError_Copy(void* self, void* edx, const void* x);
void* __fastcall OutOfRange_Copy(void* self, void* edx, const void* x);

S3RE_HOOK(0x00559550, Bitset_Xran, ThrowerFn, Original_Bitset_Xran, Bitset_Xran);
S3RE_HOOK(0x0058b520, Bitset_Xran_58b520, ThrowerFn, Original_Bitset_Xran_58b520, Bitset_Xran_58b520);
S3RE_HOOK(0x00596570, Bitset_Xran_596570, ThrowerFn, Original_Bitset_Xran_596570, Bitset_Xran_596570);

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

S3RE_HOOK(0x005597a0, LogicError_Doraise, ThrowerFn, Original_LogicError_Doraise, LogicError_Doraise);
S3RE_HOOK(0x00559830, OutOfRange_Doraise, ThrowerFn, Original_OutOfRange_Doraise, OutOfRange_Doraise);

// Purpose: logic_error's _Doraise virtual (what raise() calls): throws a
// copy of the error (throw *this).
void __fastcall LogicError_Doraise(const void* self, void* /*edx*/) {
    alignas(4) std::uint8_t copy[0x1c];
    LogicError_Copy(copy, nullptr, self);
    ThrowByValue(copy, game::throw_info::kStdLogicError);
}

// Purpose: out_of_range's _Doraise virtual: throws a copy of the error.
void __fastcall OutOfRange_Doraise(const void* self, void* /*edx*/) {
    alignas(4) std::uint8_t copy[0x1c];
    OutOfRange_Copy(copy, nullptr, self);
    ThrowByValue(copy, game::throw_info::kStdOutOfRange);
}

using WhatFn = const char*(__fastcall*)(const void* self, void* edx);
using DestroyFn = void(__fastcall*)(void* self, void* edx);
using DeletingDestructorFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t flags);
using CopyFn = void*(__fastcall*)(void* self, void* edx, const void* x);

const char* __fastcall LogicError_What(const void* self, void* edx);
void __fastcall LogicError_Destroy(void* self, void* edx);
void* __fastcall LogicError_DeletingDestructor(void* self, void* edx, std::uint32_t flags);
S3RE_HOOK(0x00559630, LogicError_What, WhatFn, Original_LogicError_What, LogicError_What);

// Purpose: The error message of a standard library error (what()), shown
// when the game reports one.
const char* __fastcall LogicError_What(const void* self, void* /*edx*/) {
    return detail::CStr(Message(self));
}

S3RE_HOOK(0x005597e0, LogicError_Destroy, DestroyFn, Original_LogicError_Destroy, LogicError_Destroy);

// Purpose: Destructor of std::logic_error (and the errors derived from it):
// releases the message, then runs exception's destructor.
void __fastcall LogicError_Destroy(void* self, void* /*edx*/) {
    SetVtable(self, game::vtables::kStdLogicError);
    String* message = Message(self);
    if (message->ptr != nullptr) {
        detail::Release(message->ptr);
    }
    message->ptr = nullptr;
    message->len = 0;
    message->res = 0;
    ExceptionDestroy(self);
}

S3RE_HOOK(0x005597c0, LogicError_DeletingDestructor, DeletingDestructorFn,
          Original_LogicError_DeletingDestructor, LogicError_DeletingDestructor);

// Purpose: The compiler's deleting destructor of std::logic_error: destroys
// the object and frees it when bit 0 of flags is set.
void* __fastcall LogicError_DeletingDestructor(void* self, void* /*edx*/, std::uint32_t flags) {
    LogicError_Destroy(self, nullptr);
    if ((flags & 1) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

S3RE_HOOK(0x00559640, LogicError_Copy, CopyFn, Original_LogicError_Copy, LogicError_Copy);

// Purpose: Copy constructor of std::logic_error (used when an error is
// thrown or caught by value).
void* __fastcall LogicError_Copy(void* self, void* /*edx*/, const void* x) {
    return CopyError(self, x, game::vtables::kStdLogicError);
}

S3RE_HOOK(0x00559850, OutOfRange_Copy, CopyFn, Original_OutOfRange_Copy, OutOfRange_Copy);

// Purpose: Copy constructor of std::out_of_range (the "invalid position"
// error).
void* __fastcall OutOfRange_Copy(void* self, void* /*edx*/, const void* x) {
    return CopyError(self, x, game::vtables::kStdOutOfRange);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kErrorBytes = 0x1c;
constexpr std::uint32_t kGuard = 8;

struct ErrorOps {
    WhatFn what;
    DestroyFn destroy;
    DeletingDestructorFn deleting;
    CopyFn copyLogic, copyRange;
};

// A deliberately wrong copy: copies the message instead of sharing it.
void* __fastcall WrongCopy(void* self, void* /*edx*/, const void* x) {
    ExceptionCopy(self, x);
    String* message = Message(self);
    message->allocator = Message(x)->allocator;
    detail::Clear(message);
    String_AssignChars(message, nullptr, detail::CStr(Message(x)), Message(x)->len);
    SetVtable(self, game::vtables::kStdLogicError);
    return self;
}

// Builds the same error object (exception part with a static what text, so
// nothing is allocated for it, and a message string) in two buffers.
void MakeError(test::Context& ctx, std::uint8_t* a, std::uint8_t* b, const char* text) {
    ctx.rng().Fill(a, kErrorBytes + kGuard);
    std::memcpy(b, a, kErrorBytes + kGuard);
    const char* what = "test";
    std::uint32_t doFree = 0;
    for (std::uint8_t* p : {a, b}) {
        std::memcpy(p + 4, &what, 4);
        std::memcpy(p + 8, &doFree, 4);
        String* m = Message(p);
        *m = String{};
        m->allocator = a[kMessage];
        if (text != nullptr) {
            String_AssignChars(m, nullptr, text, detail::Length(text));
        }
    }
}

bool SameError(test::Context& ctx, const std::uint8_t* a, const std::uint8_t* b) {
    bool same = S3RE_EXPECT_MEM_EQ(a, b, kMessage);
    same &= S3RE_EXPECT_MEM_EQ(a + kErrorBytes, b + kErrorBytes, kGuard);
    const String* x = Message(a);
    const String* y = Message(b);
    same &= S3RE_EXPECT_EQ(x->allocator, y->allocator);
    same &= S3RE_EXPECT_EQ(x->ptr == nullptr, y->ptr == nullptr);
    same &= S3RE_EXPECT_EQ(x->len, y->len);
    same &= S3RE_EXPECT_EQ(x->res, y->res);
    if (same && x->ptr != nullptr) {
        same &= S3RE_EXPECT_EQ(static_cast<std::uint8_t>(x->ptr[-1]), static_cast<std::uint8_t>(y->ptr[-1]));
        same &= S3RE_EXPECT_MEM_EQ(x->ptr, y->ptr, x->len + 1);
    }
    return same;
}

void CompareErrors(test::Context& ctx, const ErrorOps& candidate, int iterations) {
    const ErrorOps original{Original_LogicError_What, Original_LogicError_Destroy,
                            Original_LogicError_DeletingDestructor, Original_LogicError_Copy,
                            Original_OutOfRange_Copy};
    const char* texts[] = {nullptr, "", "invalid string position", "string too long",
                           "a somewhat longer message that needs more than 31 characters"};
    for (int i = 0; i < iterations; ++i) {
        std::uint8_t a[kErrorBytes + kGuard], b[kErrorBytes + kGuard];
        std::uint8_t a2[kErrorBytes + kGuard], b2[kErrorBytes + kGuard];
        MakeError(ctx, a, b, texts[ctx.rng().Below(5)]);
        const int op = static_cast<int>(ctx.rng().Below(4));
        bool same = true;
        if (op == 0) {
            const char* wa = original.what(a, nullptr);
            const char* wb = candidate.what(b, nullptr);
            same &= S3RE_EXPECT(wa == (Message(a)->ptr ? Message(a)->ptr : static_cast<const char*>(game::g_stringNullBuffer)));
            same &= S3RE_EXPECT(wb == (Message(b)->ptr ? Message(b)->ptr : static_cast<const char*>(game::g_stringNullBuffer)));
        } else if (op == 1) {
            // Give the message a second reference first, so that the
            // destructor only decrements and the result stays visible.
            String keepA{}, keepB{};
            String_AssignSubstr(&keepA, nullptr, Message(a), 0, 0xFFFFFFFFu);
            String_AssignSubstr(&keepB, nullptr, Message(b), 0, 0xFFFFFFFFu);
            original.destroy(a, nullptr);
            candidate.destroy(b, nullptr);
            same &= SameError(ctx, a, b);
            same &= S3RE_EXPECT_EQ(keepA.ptr ? static_cast<std::uint8_t>(keepA.ptr[-1]) : 0,
                                   keepB.ptr ? static_cast<std::uint8_t>(keepB.ptr[-1]) : 0);
            String_TidyFree(&keepA, nullptr);
            String_TidyFree(&keepB, nullptr);
            continue;
        } else if (op == 2) {
            void* ra = original.deleting(a, nullptr, 0);  // never 1: the buffers are on the stack
            void* rb = candidate.deleting(b, nullptr, 0);
            same &= S3RE_EXPECT(ra == a && rb == b);
            same &= SameError(ctx, a, b);
            continue;
        } else {
            ctx.rng().Fill(a2, kErrorBytes + kGuard);
            std::memcpy(b2, a2, kErrorBytes + kGuard);
            const bool range = ctx.rng().Chance(1, 2);
            void* ra = (range ? original.copyRange : original.copyLogic)(a2, nullptr, a);
            void* rb = (range ? candidate.copyRange : candidate.copyLogic)(b2, nullptr, b);
            same &= S3RE_EXPECT(ra == a2 && rb == b2);
            same &= SameError(ctx, a2, b2);
            same &= SameError(ctx, a, b);
            String_TidyFree(Message(a2), nullptr);
            String_TidyFree(Message(b2), nullptr);
        }
        same &= SameError(ctx, a, b);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  iteration %d: op %d", i, op);
            return;
        }
        String_TidyFree(Message(a), nullptr);
        String_TidyFree(Message(b), nullptr);
    }
}

// -- the throwers ----------------------------------------------------------

struct Thrown {
    bool threw = false;
    std::uint32_t info = 0;
    std::uint8_t object[kErrorBytes] = {};
    // What the object's pointers lead to, read in the filter: the unwinding
    // that follows (__except) destroys the thrown object too.
    char what[80] = {};
    char message[80] = {};
    std::uint32_t count = 0;  // the message buffer's reference count byte
};

void CopyText(char* to, const char* from) {
    if (from != nullptr) {
        std::strncpy(to, from, 79);
    }
}

// The C++ exception's object and throw info, read while the thrower's frame
// (where the object lies) still exists.
int CaptureThrow(EXCEPTION_POINTERS* pointers, Thrown* out) {
    const EXCEPTION_RECORD* record = pointers->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    out->threw = true;
    std::memcpy(out->object, reinterpret_cast<const void*>(record->ExceptionInformation[1]), kErrorBytes);
    out->info = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
    const char* what;
    std::memcpy(&what, out->object + 4, 4);
    CopyText(out->what, what);
    const String* m = Message(out->object);
    CopyText(out->message, m->ptr);
    out->count = m->ptr != nullptr ? static_cast<std::uint8_t>(m->ptr[-1]) : 0;
    return EXCEPTION_EXECUTE_HANDLER;
}

void CallThrower(ThrowerFn fn, const void* self, Thrown* out) {
    __try {
        fn(self, nullptr);
    } __except (CaptureThrow(GetExceptionInformation(), out)) {
    }
}

// Two thrown errors: the same throw info, vtable, what text and "free" flag,
// and messages with the same text, capacity and reference count (at the
// throw: _Xran's temporary text still shares the buffer). The allocator byte and the
// padding at +0xc..+0xf are left out: _Xran copies an uninitialized stack
// byte there.
bool SameThrown(test::Context& ctx, const Thrown& a, const Thrown& b) {
    bool same = S3RE_EXPECT(a.threw && b.threw);
    if (!same) {
        return false;
    }
    same &= S3RE_EXPECT_EQ(a.info, b.info);
    same &= S3RE_EXPECT_MEM_EQ(a.object, b.object, 4);
    same &= S3RE_EXPECT_MEM_EQ(a.object + 8, b.object + 8, 4);
    const char* whatA;
    const char* whatB;
    std::memcpy(&whatA, a.object + 4, 4);
    std::memcpy(&whatB, b.object + 4, 4);
    same &= S3RE_EXPECT_EQ(whatA == nullptr, whatB == nullptr);
    same &= S3RE_EXPECT(std::strcmp(a.what, b.what) == 0);
    const String* x = Message(a.object);
    const String* y = Message(b.object);
    same &= S3RE_EXPECT_EQ(x->ptr == nullptr, y->ptr == nullptr);
    same &= S3RE_EXPECT_EQ(x->len, y->len);
    same &= S3RE_EXPECT_EQ(x->res, y->res);
    same &= S3RE_EXPECT_EQ(a.count, b.count);
    same &= S3RE_EXPECT(std::strcmp(a.message, b.message) == 0);
    return same;
}

struct ThrowerOps {
    ThrowerFn xran[3];
    ThrowerFn doraiseLogic, doraiseRange;
};

void CompareThrowers(test::Context& ctx, const ThrowerOps& candidate, int iterations) {
    const ThrowerOps original{{Original_Bitset_Xran, Original_Bitset_Xran_58b520, Original_Bitset_Xran_596570},
                              Original_LogicError_Doraise, Original_OutOfRange_Doraise};
    const char* texts[] = {nullptr, "", "invalid string position", "string too long",
                           "a somewhat longer message that needs more than 31 characters"};
    for (int i = 0; i < iterations; ++i) {
        const int op = static_cast<int>(ctx.rng().Below(5));
        Thrown ta, tb;
        std::uint8_t a[kErrorBytes + kGuard], b[kErrorBytes + kGuard];
        bool same = true;
        if (op < 3) {
            CallThrower(original.xran[op], a, &ta);
            CallThrower(candidate.xran[op], b, &tb);
            same &= SameThrown(ctx, ta, tb);
        } else {
            MakeError(ctx, a, b, texts[ctx.rng().Below(5)]);
            CallThrower(op == 3 ? original.doraiseLogic : original.doraiseRange, a, &ta);
            CallThrower(op == 3 ? candidate.doraiseLogic : candidate.doraiseRange, b, &tb);
            same &= SameThrown(ctx, ta, tb);
            // The source after the unwinding (the copy's reference dropped).
            same &= SameError(ctx, a, b);
        }
        // (The unwinding destroyed the thrown objects and the temporaries.)
        if (op >= 3) {
            String_TidyFree(Message(a), nullptr);
            String_TidyFree(Message(b), nullptr);
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  iteration %d: op %d", i, op);
            return;
        }
    }
}

// A deliberately wrong thrower: logic_error's throw info for out_of_range.
void __fastcall WrongDoraise(const void* self, void* /*edx*/) {
    alignas(4) std::uint8_t copy[kErrorBytes];
    OutOfRange_Copy(copy, nullptr, self);
    ThrowByValue(copy, game::throw_info::kStdLogicError);
}

}  // namespace

S3RE_TEST(ErrorThrowers_MatchOriginal) {
    CompareThrowers(ctx, {{&Bitset_Xran, &Bitset_Xran_58b520, &Bitset_Xran_596570},
                          &LogicError_Doraise, &OutOfRange_Doraise},
                    3000);
}

S3RE_TEST(ErrorThrowers_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareThrowers(probe, {{&Bitset_Xran, &Bitset_Xran_58b520, &Bitset_Xran_596570},
                            &LogicError_Doraise, &WrongDoraise},
                    200);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(LogicError_MatchesOriginal) {
    CompareErrors(ctx, {&LogicError_What, &LogicError_Destroy, &LogicError_DeletingDestructor,
                        &LogicError_Copy, &OutOfRange_Copy},
                  20000);
}

S3RE_TEST(LogicError_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareErrors(probe, {&LogicError_What, &LogicError_Destroy, &LogicError_DeletingDestructor,
                          &WrongCopy, &WrongCopy},
                  2000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
