// Copy constructors of the framework's exception classes and two folded
// member getters (Win32\Classes.cpp; RTTI names; framework-r11). The
// compiler uses the copy constructors when it copies a thrown exception
// object (catch by value, the error report).
//
// Win32::CException::CException_copy (0x00610690) and
// Win32::CRunTimeError::CRunTimeError_copy (0x00610510): (const CException&
//   other, mostDerived) ret 8: if mostDerived, the virtual-base pointer (+4)
//   = 0x65d898 / 0x65d884; +0 = CObject's vtable 0x65d67c; the message (+8)
//   made empty with the low byte of mostDerived as allocator byte and
//   assigned other's message (assign(x, 0, npos) inlined: shares the buffer
//   when it can); +0 = 0x65d890 / 0x65d744. EAX = this. (Their code for a
//   copy from the object itself, where the message would be its own
//   argument, can't run: a constructor's object is never its argument.)
// GetMemberString1c (0x00613910, a folded getter; callers: the
//   CHResult location and the like): (string* result) ret 4: *result =
//   copy of the string at +0x1c (made empty with the low byte of `result`
//   as allocator byte, then assign(x, 0, npos) inlined). EAX = result.
// GetMemberDword18 (0x00613900, a folded getter): EAX = the dword at +0x18
//   (4 bytes, hooked through the padding after it).

#include "game/framework/exceptions.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "test/difftest.h"
#include "msvc6/allocator_byte.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using framework::CException;
using msvc6::String;

std::uint8_t LowByte(std::uintptr_t value) { return static_cast<std::uint8_t>(value); }

// `target` (not yet constructed) = copy of `source`: the inlined
// "allocator byte, empty, assign(source, 0, npos)".
void CopyString(String* target, std::uint8_t allocator, const String* source) {
    target->allocator = allocator;
    target->ptr = nullptr;
    target->len = 0;
    target->res = 0;
    msvc6::String_AssignSubstr(target, nullptr, source, 0, msvc6::detail::Npos());
}

}  // namespace

using ExceptionCopyFn = void*(__fastcall*)(void* self, void* edx, const s3re::game::framework::CException* other, std::uint32_t mostDerived);

framework::CException* __fastcall Win32_CException_CopyConstruct(s3re::game::framework::CException* self, void* edx, const s3re::game::framework::CException* other, std::uint32_t mostDerived);
s3re::game::framework::CRunTimeError* __fastcall Win32_CRunTimeError_CopyConstruct(s3re::game::framework::CRunTimeError* self, void* edx, const s3re::game::framework::CRunTimeError* other,
                                                   std::uint32_t mostDerived);
String* __fastcall GetMemberString1c(const framework::CHResult* self, void* edx, String* result);
std::uint32_t __fastcall GetMemberDword18(const framework::CHResult* self, void* edx);

// The constructors under their second names, with the most-derived flag
// (S3RE_PART_FUNCTION).
extern "C" {
framework::CException* __fastcall Win32_CException_CopyConstructPart(framework::CException* self, S3RE_PART_EDX(void* edx) const framework::CException* other, std::uint32_t mostDerived) noexcept(false);
framework::CRunTimeError* __fastcall Win32_CRunTimeError_CopyConstructPart(framework::CRunTimeError* self, S3RE_PART_EDX(void* edx) const framework::CRunTimeError* other, std::uint32_t mostDerived) noexcept(false);
}

S3RE_HOOK(0x00610690, Win32_CException_CopyConstruct, decltype(&Win32_CException_CopyConstruct), Original_Win32_CException_CopyConstruct,
          Win32_CException_CopyConstruct);
S3RE_HOOK(0x00610510, Win32_CRunTimeError_CopyConstruct, decltype(&Win32_CRunTimeError_CopyConstruct), Original_Win32_CRunTimeError_CopyConstruct,
          Win32_CRunTimeError_CopyConstruct);
using StringGetterFn = decltype(&GetMemberString1c);
S3RE_HOOK(0x00613910, GetMemberString1c, StringGetterFn, Original_GetMemberString1c, GetMemberString1c);
using DwordGetterFn = decltype(&GetMemberDword18);
S3RE_HOOK(0x00613900, GetMemberDword18, DwordGetterFn, Original_GetMemberDword18, GetMemberDword18);

// Purpose: copies a framework exception (its message).
framework::CException* __fastcall Win32_CException_CopyConstruct(framework::CException* self, void* edx, const framework::CException* other, std::uint32_t mostDerived) {
    Win32_CException_CopyConstructPart(self, S3RE_PART_EDX(edx) other, mostDerived);
    self->message.allocator = LowByte(mostDerived);
    return self;
}

framework::CException::CException(const CException& other)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCException)), CObject(other) {
    S3RE_PART_FUNCTION(Win32_CException_CopyConstructPart, 16);
    CopyString(&message, 0, &other.message);
    S3RE_ORIGINAL_VTABLE(this, kCException);
}

// Purpose: copies a run-time error exception (its message).
framework::CRunTimeError* __fastcall Win32_CRunTimeError_CopyConstruct(framework::CRunTimeError* self, void* edx, const framework::CRunTimeError* other, std::uint32_t mostDerived) {
    Win32_CRunTimeError_CopyConstructPart(self, S3RE_PART_EDX(edx) other, mostDerived);
    self->message.allocator = LowByte(mostDerived);
    return self;
}

framework::CRunTimeError::CRunTimeError(const CRunTimeError& other)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCRunTimeError)), CException(other) {
    S3RE_PART_FUNCTION(Win32_CRunTimeError_CopyConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(this, kCRunTimeError);
}

// Purpose: returns a copy of an object's string member at +0x1c (a getter
// shared by several classes).
String* __fastcall GetMemberString1c(const framework::CHResult* self, void* /*edx*/, String* result) {
    CopyString(result, msvc6::AllocatorByteFrom(result), &self->location);
    return result;
}

// The same function under a lobby player's type (S3RE_FOLDED, game/call.h):
// Purpose: returns a copy of a lobby player's second text.
String* __fastcall LobbyPlayer_GetText1c(const lobby::Player* self, void*, String* result) {
    CopyString(result, msvc6::AllocatorByteFrom(result), &self->text1c);
    return result;
}
S3RE_FOLDED(0x00613910, GetMemberString1c, LobbyPlayer_GetText1c);

// Purpose: returns an object's dword member at +0x18 (a getter shared by
// several classes).
std::uint32_t __fastcall GetMemberDword18(const framework::CHResult* self, void* /*edx*/) {
    return self->code;
}

// The same function for the callers that hold the exception's base class (the
// caught object is a CHResult, or another class with its code there).
// Purpose: returns the error code of a caught exception.
std::uint32_t __fastcall CException_GetCode(const framework::CException* self, void*) {
    return static_cast<const framework::CHResult*>(self)->code;
}
S3RE_FOLDED(0x00613900, GetMemberDword18, CException_GetCode);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// The source object's string has its own heap buffer and count byte (0,
// shared, nearly full, frozen) or none; target buffers start random (with
// guard bytes). Compared: EAX, the target bytes with the string by content
// and by "shares the source's buffer", and the source buffer's count byte.

namespace {

struct Source {
    alignas(4) std::uint8_t bytes[0x30];
};

String MakeString(test::Rng& rng, const char* text, std::uint32_t length, std::uint8_t count, bool none) {
    String s{};
    s.allocator = static_cast<std::uint8_t>(rng.Next32());
    if (none) {
        return s;  // (a length without a buffer would make both share the read-only empty string)
    }
    auto* block = static_cast<char*>(msvc6::GameOperatorNew(length + 2));
    block[0] = static_cast<char>(count);
    std::memcpy(block + 1, text, length);
    block[1 + length] = 0;
    s.ptr = block + 1;
    s.len = length;
    s.res = length + (rng.Chance(1, 3) ? rng.Below(8) : 0);
    return s;
}

bool CompareOnce(test::Context& ctx, ExceptionCopyFn exceptionCopy, ExceptionCopyFn runTimeCopy,
                 StringGetterFn stringGetter, DwordGetterFn dwordGetter, int index) {
    test::Rng& rng = ctx.rng();
    const std::uint32_t op = rng.Below(4);
    char text[48];
    const std::uint32_t length = rng.Chance(1, 6) ? 0 : rng.Below(40);
    for (std::uint32_t k = 0; k < length; ++k) {
        text[k] = static_cast<char>(1 + rng.Below(255));
    }
    static constexpr std::uint8_t kCounts[] = {0, 0, 1, 2, 0xfd, 0xfe, 0xff};
    const std::uint8_t count = kCounts[rng.Below(sizeof(kCounts))];
    const bool none = rng.Chance(1, 8);
    const std::uint64_t seed = rng.Next64();
    Source sa, sb;
    rng.Fill(sa.bytes, sizeof(sa.bytes));
    std::memcpy(sb.bytes, sa.bytes, sizeof(sb.bytes));
    test::Rng ra(seed), rb(seed);
    const String stringA = MakeString(ra, text, length, count, none);
    const String stringB = MakeString(rb, text, length, count, none);
    const std::size_t stringAt = op <= 1 ? 8 : 0x1c;
    std::memcpy(sa.bytes + stringAt, &stringA, sizeof(String));
    std::memcpy(sb.bytes + stringAt, &stringB, sizeof(String));
    constexpr std::size_t kGuard = 8;
    alignas(4) std::uint8_t ta[0x18 + 2 * kGuard], tb[sizeof(ta)];
    rng.Fill(ta, sizeof(ta));
    std::memcpy(tb, ta, sizeof(tb));
    const std::uint32_t mostDerived = rng.Chance(1, 3) ? 0 : rng.Next32();
    std::uint32_t eaxA = 0, eaxB = 0;
    String* resultA = reinterpret_cast<String*>(ta + kGuard);
    String* resultB = reinterpret_cast<String*>(tb + kGuard);
    switch (op) {
        case 0:
        case 1: {
            const ExceptionCopyFn original = op == 0 ? static_cast<ExceptionCopyFn>(test::AnyFunction(Original_Win32_CException_CopyConstruct))
                                                     : static_cast<ExceptionCopyFn>(test::AnyFunction(Original_Win32_CRunTimeError_CopyConstruct));
            const ExceptionCopyFn ours = op == 0 ? exceptionCopy : runTimeCopy;
            eaxA = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(original(ta + kGuard, nullptr, test::AnyPointer(sa.bytes),
                                                                                        mostDerived)) -
                                              reinterpret_cast<std::uintptr_t>(ta));
            eaxB = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(ours(tb + kGuard, nullptr, test::AnyPointer(sb.bytes),
                                                                                    mostDerived)) -
                                              reinterpret_cast<std::uintptr_t>(tb));
            resultA = &reinterpret_cast<CException*>(ta + kGuard)->message;
            resultB = &reinterpret_cast<CException*>(tb + kGuard)->message;
            break;
        }
        case 2:
            eaxA = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                                                  Original_GetMemberString1c(test::AnyPointer(sa.bytes), nullptr, resultA)) -
                                              reinterpret_cast<std::uintptr_t>(ta));
            eaxB = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(stringGetter(test::AnyPointer(sb.bytes), nullptr, resultB)) -
                                              reinterpret_cast<std::uintptr_t>(tb));
            break;
        default:
            eaxA = Original_GetMemberDword18(test::AnyPointer(sa.bytes), nullptr);
            eaxB = dwordGetter(test::AnyPointer(sb.bytes), nullptr);
            resultA = nullptr;
            break;
    }
    bool same = S3RE_EXPECT_EQ(eaxA, eaxB);
    if (resultA != nullptr) {
        same &= S3RE_EXPECT_EQ(resultA->ptr == nullptr, resultB->ptr == nullptr);
        same &= S3RE_EXPECT_EQ(resultA->ptr != nullptr && resultA->ptr == stringA.ptr,
                               resultB->ptr != nullptr && resultB->ptr == stringB.ptr);
        same &= S3RE_EXPECT_EQ(resultA->len, resultB->len);
        same &= S3RE_EXPECT_EQ(resultA->res, resultB->res);
        if (same && resultA->ptr != nullptr) {
            same &= S3RE_EXPECT_EQ(static_cast<std::uint8_t>(resultA->ptr[-1]),
                                   static_cast<std::uint8_t>(resultB->ptr[-1]));
            same &= S3RE_EXPECT_MEM_EQ(resultA->ptr, resultB->ptr, resultA->len + 1);
        }
        resultA->ptr = nullptr;
        resultB->ptr = nullptr;
        if (op == 2) {  // the allocator byte: the low byte of each result's own address
            same &= S3RE_EXPECT_EQ(resultA->allocator, LowByte(reinterpret_cast<std::uintptr_t>(resultA)));
            same &= S3RE_EXPECT_EQ(resultB->allocator, LowByte(reinterpret_cast<std::uintptr_t>(resultB)));
            resultA->allocator = resultB->allocator = 0;
        }
    }
    same &= S3RE_EXPECT_MEM_EQ(ta, tb, sizeof(ta));
    if (same && stringA.ptr != nullptr) {
        same &= S3RE_EXPECT_EQ(static_cast<std::uint8_t>(stringA.ptr[-1]), static_cast<std::uint8_t>(stringB.ptr[-1]));
    }
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "  case %d, op %u, length %u, count %u, none %d", index, op, length, count,
                 none ? 1 : 0);
    }
    return same;
}

void Compare(test::Context& ctx, ExceptionCopyFn exceptionCopy, ExceptionCopyFn runTimeCopy,
             StringGetterFn stringGetter, DwordGetterFn dwordGetter, int cases) {
    for (int i = 0; i < cases; ++i) {
        if (!CompareOnce(ctx, exceptionCopy, runTimeCopy, stringGetter, dwordGetter, i)) {
            return;
        }
    }
}

framework::CException* __fastcall WrongRunTimeCopy(s3re::game::framework::CException* self, void* edx, const s3re::game::framework::CException* other, std::uint32_t mostDerived) {
    return Win32_CException_CopyConstruct(self, edx, other, mostDerived);  // wrong: CException's vtables
}

String* __fastcall WrongStringGetter(const framework::CHResult* self, void* /*edx*/, String* result) {
    CopyString(result, 0, &self->location);  // wrong: allocator byte 0
    return result;
}

}  // namespace

S3RE_TEST(Win32ExceptionCopies_MatchOriginal) {
    Compare(ctx, test::AnyFunction(&Win32_CException_CopyConstruct), test::AnyFunction(&Win32_CRunTimeError_CopyConstruct), &GetMemberString1c,
            &GetMemberDword18, 20000);
}

S3RE_TEST(Win32ExceptionCopies_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Compare(probe, test::AnyFunction(&Win32_CException_CopyConstruct), test::AnyFunction(&WrongRunTimeCopy), &GetMemberString1c, &GetMemberDword18,
                2000);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Compare(probe, test::AnyFunction(&Win32_CException_CopyConstruct), test::AnyFunction(&Win32_CRunTimeError_CopyConstruct), &WrongStringGetter,
                &GetMemberDword18, 2000);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
