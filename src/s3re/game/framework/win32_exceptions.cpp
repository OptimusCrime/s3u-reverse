// The framework's exception classes with a message (Win32\Classes.cpp,
// RTTI names) and the lobby's "data error" thrower (Dirk\SoundData.cpp
// range). All constructors are thiscall with a hidden last argument
// `mostDerived` (MSVC's flag for classes with virtual bases: only the most
// derived constructor sets the virtual-base pointer at +4).
//
// Layout of Win32::CException (0x18 bytes): +0 vtable, +4 virtual-base
// pointer, +8 the message as a std::string (allocator byte, ptr, len, res).
//
// Win32::CException::CException (0x00611a20): (const string& msg,
//   mostDerived) ret 8: if mostDerived, +4 = 0x65d898; CObject() (vtable
//   0x65d67c at +0); the message string: allocator byte = the low byte of
//   mostDerived (the original passes an uninitialized allocator that shares
//   that stack slot), then an inlined assign(msg) (shares msg's buffer when
//   possible, exactly as string::assign(msg, 0, npos)); +0 = 0x65d890.
//   EAX = this.
// Win32::CRunTimeError::CRunTimeError (0x00614c60): (msg, mostDerived)
//   ret 8: if mostDerived, +4 = 0x65d884; CException(msg, 0); +0 =
//   0x65d744. EAX = this.
// Lobby::priv::CDataError::CDataError (0x006003b0): (msg, mostDerived)
//   ret 8: if mostDerived, +4 = 0x65d4c0; CRunTimeError(msg, 0); +0 =
//   0x65d4b8. EAX = this.
// Lobby_ThrowDataError (0x005ffcc0, our name): fastcall (ECX = const
//   string& text, EDX = const string& file, stack: line), never returns.
//   Builds text + ", file " + file + ", line " + _itoa(line, 10) once and
//   destroys the four temporaries (the leftover of a removed log call), then
//   builds it again, creates a CDataError (0x18 bytes from operator new,
//   most derived) with it and throws the pointer (ThrowInfo 0x68bfd0); a
//   null pointer when operator new fails. 102 callers (lobby/sound data
//   checks).
// Lobby::priv::CSyncError::CSyncError (0x00600720) and
//   CReparseError::CReparseError (0x00600a90): the shape of CDataError's
//   constructor with vbtables 0x65d4d4 / 0x65d4e8 and vtables 0x65d4cc /
//   0x65d4e0.
// Lobby_ThrowSyncError (0x00600170, our name): ThrowDataError's code with
//   a CSyncError (ThrowInfo 0x68c170). Its callers check that lobby
//   messages arrive in sync.
// Lobby_ThrowDataErrorFormatted (0x005fff00, our name; was
//   Sound_sub_5fff00): cdecl (const string& text, const string& file, line,
//   const char* format, ...): vsprintf (0x621408) of the format and the
//   variable arguments into a 4 KB frame buffer, DebugLog of it, then
//   ThrowDataError's code inlined (the formatted text is only logged).
//   Three callers in the lobby message parser.
//
// The four temporaries of the second message are destroyed while the
// exception unwinds, and the block is freed if the constructor throws, in
// the orders of the original's EH states (ThrowWithLocation).

#include "game/framework/exceptions.h"
#include "game/net/lobby_errors_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_base.h"

#include <windows.h>

#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
char* __cdecl Crt_itoa(std::uint32_t value, char* buffer, std::uint32_t radix);     // ../msvc6/crt_convert.cpp
std::int32_t __cdecl Crt_vsprintf(char* buffer, const char* format, va_list args);  // ../msvc6/crt_format.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uintptr_t kItoa = 0x00621380;
constexpr std::uint32_t kDataErrorBytes = 0x18;  // the Lobby::CDataError object
constexpr std::int32_t kDecimal = 10;            // _itoa's radix
constexpr std::uintptr_t kVsprintf = 0x00621408;
constexpr std::uintptr_t kDebugLog = 0x00428720;
constexpr std::size_t kFormatBufferBytes = 4096;  // the original's frame buffer (about 0xff8 bytes)

using framework::CException;

std::uint32_t Npos() {
    return g_stringNpos;
}

}  // namespace

using ExceptionCtorFn = CException*(__fastcall*)(CException* self, void* edx, const String* msg, std::uint32_t mostDerived);
using ThrowDataErrorFn = void(__fastcall*)(const String* text, const String* file, std::int32_t line);

s3re::game::framework::CException* __fastcall Win32_CException_Construct(s3re::game::framework::CException* self, void* edx, const String* msg, std::uint32_t mostDerived);
s3re::game::framework::CRunTimeError* __fastcall Win32_CRunTimeError_Construct(s3re::game::framework::CRunTimeError* self, void* edx, const String* msg, std::uint32_t mostDerived);
s3re::game::lobby::CDataError* __fastcall Lobby_CDataError_Construct(s3re::game::lobby::CDataError* self, void* edx, const String* msg, std::uint32_t mostDerived);
void __fastcall Lobby_ThrowDataError(const String* text, const String* file, std::int32_t line);
void __cdecl Lobby_ThrowDataErrorFormatted(const String* text, const String* file, std::int32_t line,
                                           const char* format, ...);
s3re::game::lobby::CSyncError* __fastcall Lobby_CSyncError_Construct(s3re::game::lobby::CSyncError* self, void* edx, const String* msg, std::uint32_t mostDerived);
s3re::game::lobby::CReparseError* __fastcall Lobby_CReparseError_Construct(s3re::game::lobby::CReparseError* self, void* edx, const String* msg, std::uint32_t mostDerived);
void __fastcall Lobby_ThrowSyncError(const String* text, const String* file, std::int32_t line);

// The constructors under their second names, with the most-derived flag
// (S3RE_PART_FUNCTION).
extern "C" {
framework::CException* __fastcall Win32_CException_ConstructPart(framework::CException* self, S3RE_PART_EDX(void* edx) const String* msg, std::uint32_t mostDerived) noexcept(false);
framework::CRunTimeError* __fastcall Win32_CRunTimeError_ConstructPart(framework::CRunTimeError* self, S3RE_PART_EDX(void* edx) const String* msg, std::uint32_t mostDerived) noexcept(false);
lobby::CDataError* __fastcall Lobby_CDataError_ConstructPart(lobby::CDataError* self, S3RE_PART_EDX(void* edx) const String* msg, std::uint32_t mostDerived) noexcept(false);
lobby::CSyncError* __fastcall Lobby_CSyncError_ConstructPart(lobby::CSyncError* self, S3RE_PART_EDX(void* edx) const String* msg, std::uint32_t mostDerived) noexcept(false);
lobby::CReparseError* __fastcall Lobby_CReparseError_ConstructPart(lobby::CReparseError* self, S3RE_PART_EDX(void* edx) const String* msg, std::uint32_t mostDerived) noexcept(false);
}

S3RE_HOOK(0x00611a20, Win32_CException_Construct, decltype(&Win32_CException_Construct), Original_Win32_CException_Construct,
          Win32_CException_Construct);

// Purpose: Constructor of the framework's base exception with a message
// (the text shown in the game's error report).
framework::CException* __fastcall Win32_CException_Construct(framework::CException* self, void* edx, const String* msg, std::uint32_t mostDerived) {
    Win32_CException_ConstructPart(self, S3RE_PART_EDX(edx) msg, mostDerived);
    self->message.allocator = static_cast<std::uint8_t>(mostDerived);
    return self;
}

framework::CException::CException(const String* text)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCException)), CObject() {
    S3RE_PART_FUNCTION(Win32_CException_ConstructPart, 16);
    const std::uint8_t allocator = 0;  // (the hooked constructor's is its flag's low byte)
    msvc6::String_FromSubstr(&message, nullptr, text, 0, Npos(), &allocator);
    S3RE_ORIGINAL_VTABLE(this, kCException);
}

S3RE_HOOK(0x00614c60, Win32_CRunTimeError_Construct, decltype(&Win32_CRunTimeError_Construct), Original_Win32_CRunTimeError_Construct,
          Win32_CRunTimeError_Construct);

// Purpose: Constructor of the framework's run-time error (an exception with
// a message, the base of the lobby's data errors).
framework::CRunTimeError* __fastcall Win32_CRunTimeError_Construct(framework::CRunTimeError* self, void* edx, const String* msg, std::uint32_t mostDerived) {
    return Win32_CRunTimeError_ConstructPart(self, S3RE_PART_EDX(edx) msg, mostDerived);
}

framework::CRunTimeError::CRunTimeError(const String* text)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCRunTimeError)), CException(text) {
    S3RE_PART_FUNCTION(Win32_CRunTimeError_ConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(this, kCRunTimeError);
}

S3RE_HOOK(0x006003b0, Lobby_CDataError_Construct, decltype(&Lobby_CDataError_Construct), Original_Lobby_CDataError_Construct,
          Lobby_CDataError_Construct);

// Purpose: Constructor of the "data error" exception (thrown when a data
// file or a lobby message is malformed).
lobby::CDataError* __fastcall Lobby_CDataError_Construct(lobby::CDataError* self, void* edx, const String* msg, std::uint32_t mostDerived) {
    return Lobby_CDataError_ConstructPart(self, S3RE_PART_EDX(edx) msg, mostDerived);
}

lobby::CDataError::CDataError(const String* text)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCDataError)), CRunTimeError(text) {
    S3RE_PART_FUNCTION(Lobby_CDataError_ConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(this, kCDataError);
}

S3RE_HOOK(0x00600720, Lobby_CSyncError_Construct, decltype(&Lobby_CSyncError_Construct), Original_Lobby_CSyncError_Construct,
          Lobby_CSyncError_Construct);

// Purpose: Constructor of the lobby's "sync error" exception (lobby data
// that is invalid or out of sync).
lobby::CSyncError* __fastcall Lobby_CSyncError_Construct(lobby::CSyncError* self, void* edx, const String* msg, std::uint32_t mostDerived) {
    return Lobby_CSyncError_ConstructPart(self, S3RE_PART_EDX(edx) msg, mostDerived);
}

lobby::CSyncError::CSyncError(const String* text)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCSyncError)), CRunTimeError(text) {
    S3RE_PART_FUNCTION(Lobby_CSyncError_ConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(this, kCSyncError);
}

S3RE_HOOK(0x00600a90, Lobby_CReparseError_Construct, decltype(&Lobby_CReparseError_Construct), Original_Lobby_CReparseError_Construct,
          Lobby_CReparseError_Construct);

// Purpose: Constructor of the lobby's "message should be reparsed"
// exception.
lobby::CReparseError* __fastcall Lobby_CReparseError_Construct(lobby::CReparseError* self, void* edx, const String* msg, std::uint32_t mostDerived) {
    return Lobby_CReparseError_ConstructPart(self, S3RE_PART_EDX(edx) msg, mostDerived);
}

lobby::CReparseError::CReparseError(const String* text)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCReparseError)), CRunTimeError(text) {
    S3RE_PART_FUNCTION(Lobby_CReparseError_ConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(this, kCReparseError);
}

namespace {

// text + ", file " + file + ", line " + line into four temporaries (t[3] is
// the whole message), with the same calls as the original.
void BuildMessage(String t[4], const String* text, const String* file, std::int32_t line) {
    char digits[16];
    msvc6::String_ConcatChars(&t[0], text, texts::kCommaFile.c_str());
    msvc6::String_ConcatString(&t[1], &t[0], file);
    msvc6::String_ConcatChars(&t[2], &t[1], texts::kCommaLine.c_str());
    const char* number = S3RE_CALL(kItoa, msvc6::Crt_itoa)(line, digits, kDecimal);
    msvc6::String_ConcatChars(&t[3], &t[2], number);
}

// The constructors are called through their S3.EXE addresses (ours through
// the hooks), as the originals call them.
constexpr std::uintptr_t kCDataErrorCtor = 0x006003b0;
constexpr std::uintptr_t kCSyncErrorCtor = 0x00600720;
// The constructor on the block; if it throws, the four message strings are
// destroyed (~string 0x401b60, the whole message first: EH states 11..8)
// and the block freed (state 7) while that exception unwinds.
template <class Exception>
Exception* ConstructDataError(Exception*(__fastcall* construct)(Exception* self, void* edx, const String* msg, std::uint32_t mostDerived),
                              Exception* block, String message[4], bool* messageAlive) {
    Exception* thrown = nullptr;
    bool constructed = false;
    __try {
        thrown = construct(block, nullptr, &message[3], 1);
        constructed = true;
    } __finally {
        if (!constructed) {
            for (const int k : {3, 2, 1, 0}) {
                msvc6::String_Destroy(&message[k], nullptr);
            }
            *messageAlive = false;
            msvc6::GameOperatorDelete(block);
        }
    }
    return thrown;
}

// The shape of both throwers: the message built and destroyed once (a
// removed log call), then built again for a new `construct` object that is
// thrown with `throwInfo`. While the exception unwinds, the four strings of
// the second message are destroyed in the order they were built (EH states
// 15..12 of 0x5ffcc0 / 0x600170 / 0x5fff00, each guarded by a flag).
template <class Exception>
[[noreturn]] void ThrowWithLocation(const String* text, const String* file, std::int32_t line,
                                    Exception*(__fastcall* construct)(Exception* self, void* edx, const String* msg, std::uint32_t mostDerived),
                                    const msvc6::ThrowInfo* throwInfo) {
    String first[4];
    BuildMessage(first, text, file, line);
    for (const int k : {3, 2, 1, 0}) {
        msvc6::String_Erase(&first[k], nullptr, 0, Npos());
        msvc6::String_Tidy(&first[k], nullptr, 1);
    }
    auto* const error = static_cast<Exception*>(msvc6::GameOperatorNew(sizeof(Exception)));
    void* thrown = nullptr;
    String message[4];
    bool messageAlive = false;
    __try {
        if (error != nullptr) {
            BuildMessage(message, text, file, line);
            messageAlive = true;
            thrown = ConstructDataError(construct, error, message, &messageAlive);
        }
        using ThrowFn = void(__stdcall*)(void* object, const void* info);
        msvc6::ThrowObject(&thrown, throwInfo);
    } __finally {
        if (messageAlive) {
            for (const int k : {0, 1, 2, 3}) {
                msvc6::String_Destroy(&message[k], nullptr);
            }
        }
    }
    __assume(0);  // _CxxThrowException never returns
}

}  // namespace

S3RE_HOOK(0x005ffcc0, Lobby_ThrowDataError, decltype(&Lobby_ThrowDataError), Original_Lobby_ThrowDataError, Lobby_ThrowDataError);

// Purpose: Throws the lobby's data error with a message naming the source
// file and line (an assertion for malformed data or messages).
void __fastcall Lobby_ThrowDataError(const String* text, const String* file, std::int32_t line) {
    ThrowWithLocation(text, file, line, S3RE_CALL(kCDataErrorCtor, Lobby_CDataError_Construct),
                      throw_info::kCDataError);
}

S3RE_HOOK(0x00600170, Lobby_ThrowSyncError, decltype(&Lobby_ThrowSyncError), Original_Lobby_ThrowSyncError, Lobby_ThrowSyncError);

// Purpose: Throws the lobby's sync error with a message naming the source
// file and line (lobby data that is invalid or out of sync).
void __fastcall Lobby_ThrowSyncError(const String* text, const String* file, std::int32_t line) {
    ThrowWithLocation(text, file, line, S3RE_CALL(kCSyncErrorCtor, Lobby_CSyncError_Construct),
                      throw_info::kCSyncError);
}

using ThrowDataErrorFormattedFn = decltype(&Lobby_ThrowDataErrorFormatted);
S3RE_HOOK(0x005fff00, Lobby_ThrowDataErrorFormatted, ThrowDataErrorFormattedFn,
          Original_Lobby_ThrowDataErrorFormatted, Lobby_ThrowDataErrorFormatted);

// Purpose: Throws the lobby's data error after logging a printf-style
// description (the lobby message parser's checks of message fields).
void __cdecl Lobby_ThrowDataErrorFormatted(const String* text, const String* file, std::int32_t line,
                                           const char* format, ...) {
    char buffer[kFormatBufferBytes];
    va_list arguments;
    va_start(arguments, format);
    S3RE_CALL(kVsprintf, msvc6::Crt_vsprintf)(buffer, format, arguments);
    va_end(arguments);
    S3RE_CALL(kDebugLog, Hooked_DebugLog)(buffer);
    ThrowWithLocation(text, file, line, S3RE_CALL(kCDataErrorCtor, Lobby_CDataError_Construct),
                      throw_info::kCDataError);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Constructors: each side gets its own copy of a random message string (a
// fresh heap buffer with a random reference count, or no buffer) and an
// object buffer with identical random contents. Compared: EAX, the object
// bytes (the message pointer as "the message's buffer" or the text of a new
// buffer), and the count byte of every buffer involved.
//
// ThrowDataError: called under SEH; compared: that both throw, the throw
// info, and the thrown object (vtable, virtual-base pointer, message text,
// length and capacity).

namespace {

constexpr int kCtors = 5;
struct CtorFunctions {
    ExceptionCtorFn ctors[kCtors];  // CException, CRunTimeError, CDataError, CSyncError, CReparseError
};

String MakeMessage(std::uint32_t length, std::uint8_t count, const char* text, bool none) {
    String s{};
    s.allocator = static_cast<std::uint8_t>(length * 7);
    if (none) {
        return s;
    }
    auto* block = static_cast<char*>(msvc6::GameOperatorNew(length + 2));
    block[0] = static_cast<char>(count);
    std::memcpy(block + 1, text, length);
    block[1 + length] = 0;
    s.ptr = block + 1;
    s.len = length;
    s.res = length;
    return s;
}

void CompareCtors(test::Context& ctx, const CtorFunctions& candidate, int cases) {
    const CtorFunctions original{{Original_Win32_CException_Construct, test::AnyFunction(Original_Win32_CRunTimeError_Construct),
                                  test::AnyFunction(Original_Lobby_CDataError_Construct), test::AnyFunction(Original_Lobby_CSyncError_Construct),
                                  test::AnyFunction(Original_Lobby_CReparseError_Construct)}};
    // The object between guard bytes.
#pragma pack(push, 1)
    struct GuardedObject {
        std::uint8_t before[8];
        msvc6::ObjectBytes<CException> object;
        std::uint8_t after[8];
    };
#pragma pack(pop)
    GuardedObject a, b;
    char text[64];
    for (int i = 0; i < cases; ++i) {
        const int op = static_cast<int>(ctx.rng().Below(kCtors));
        const std::uint32_t length = ctx.rng().Chance(1, 8) ? 0 : ctx.rng().Below(60);
        for (std::uint32_t k = 0; k < length; ++k) {
            text[k] = static_cast<char>(1 + ctx.rng().Below(255));
        }
        static constexpr std::uint8_t kCounts[] = {0, 0, 1, 2, 0xfd, 0xfe, 0xff};
        const std::uint8_t count = kCounts[ctx.rng().Below(sizeof(kCounts))];
        const bool none = ctx.rng().Chance(1, 10);
        String msgA = MakeMessage(length, count, text, none);
        String msgB = MakeMessage(length, count, text, none);
        const std::uint32_t mostDerived = ctx.rng().Chance(1, 3) ? 0 : ctx.rng().Next32();
        ctx.rng().Fill(&a, sizeof(a));
        std::memcpy(&b, &a, sizeof(a));
        ExceptionCtorFn fa = original.ctors[op];
        ExceptionCtorFn fb = candidate.ctors[op];
        const CException* ra = fa(a.object.get(), nullptr, &msgA, mostDerived);
        const CException* rb = fb(b.object.get(), nullptr, &msgB, mostDerived);
        bool same = S3RE_EXPECT(ra == a.object.get() && rb == b.object.get());
        auto& sa = a.object->message;
        auto& sb = b.object->message;
        const bool sharedA = sa.ptr != nullptr && sa.ptr == msgA.ptr;
        const bool sharedB = sb.ptr != nullptr && sb.ptr == msgB.ptr;
        same &= S3RE_EXPECT_EQ(sharedA, sharedB);
        same &= S3RE_EXPECT_EQ(sa.ptr == nullptr, sb.ptr == nullptr);
        if (same && sa.ptr != nullptr) {
            same &= S3RE_EXPECT_EQ(static_cast<std::uint8_t>(sa.ptr[-1]), static_cast<std::uint8_t>(sb.ptr[-1]));
            same &= S3RE_EXPECT_MEM_EQ(sa.ptr, sb.ptr, sa.len + 1);
        }
        if (same && msgA.ptr != nullptr) {
            same &= S3RE_EXPECT_EQ(static_cast<std::uint8_t>(msgA.ptr[-1]), static_cast<std::uint8_t>(msgB.ptr[-1]));
        }
        sa.ptr = sb.ptr = nullptr;
        same &= S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, op %d, length %u, count %u", i, op, length, count);
            return;
        }
    }
}

struct Thrown {
    bool threw = false;
    std::uint32_t info = 0;
    const CException* object = nullptr;  // the thrown pointer
};

int ThrowFilter(EXCEPTION_POINTERS* info, Thrown* out) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    out->threw = true;
    out->object = *reinterpret_cast<const CException* const*>(record->ExceptionInformation[1]);
    out->info = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
    return EXCEPTION_EXECUTE_HANDLER;
}

Thrown GuardedThrowDataError(ThrowDataErrorFn fn, const String* text, const String* file, std::int32_t line) {
    Thrown out;
    __try {
        fn(text, file, line);
    } __except (ThrowFilter(GetExceptionInformation(), &out)) {
    }
    return out;
}

void CompareThrow(test::Context& ctx, ThrowDataErrorFn originalFn, ThrowDataErrorFn candidate, int cases) {
    char text[64], file[64];
    for (int i = 0; i < cases; ++i) {
        const std::uint32_t textLength = ctx.rng().Below(40);
        const std::uint32_t fileLength = ctx.rng().Below(40);
        for (std::uint32_t k = 0; k < textLength; ++k) {
            text[k] = static_cast<char>('A' + ctx.rng().Below(26));
        }
        for (std::uint32_t k = 0; k < fileLength; ++k) {
            file[k] = static_cast<char>('a' + ctx.rng().Below(26));
        }
        const bool noText = ctx.rng().Chance(1, 8);
        const String textA = MakeMessage(textLength, 0, text, noText);
        const String textB = MakeMessage(textLength, 0, text, noText);
        const String fileA = MakeMessage(fileLength, 0, file, false);
        const String fileB = MakeMessage(fileLength, 0, file, false);
        const std::int32_t line =
            static_cast<std::int32_t>(ctx.rng().Chance(1, 2) ? ctx.rng().Below(5000) : ctx.rng().Next32());
        const Thrown ta = GuardedThrowDataError(originalFn, &textA, &fileA, line);
        const Thrown tb = GuardedThrowDataError(candidate, &textB, &fileB, line);
        bool same = S3RE_EXPECT(ta.threw && tb.threw);
        same &= S3RE_EXPECT_EQ(ta.info, tb.info);
        same &= S3RE_EXPECT(ta.object != nullptr && tb.object != nullptr);
        if (same) {
            same &= S3RE_EXPECT_MEM_EQ(ta.object, tb.object, 9);  // vtable, vbase pointer, allocator
            const auto& ma = ta.object->message;
            const auto& mb = tb.object->message;
            same &= S3RE_EXPECT_EQ(ma.len, mb.len);
            same &= S3RE_EXPECT_EQ(ma.res, mb.res);
            same &= S3RE_EXPECT(ma.ptr != nullptr && mb.ptr != nullptr);
            if (same) {  // with the count byte: the unwinding released the temporaries' references
                same &= S3RE_EXPECT_MEM_EQ(ma.ptr - 1, mb.ptr - 1, ma.len + 2);
            }
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, line %d", i, line);
            return;
        }
    }
}

framework::CException* __fastcall WrongRunTimeError(s3re::game::framework::CException* self, void* edx, const String* msg, std::uint32_t mostDerived) {
    framework::CException* r = Win32_CRunTimeError_Construct(static_cast<framework::CRunTimeError*>(self), edx, msg, mostDerived);
    static_cast<void>(msvc6::StoreVbtableWord(self, 4, vbtables::kCRunTimeError));  // wrong: set even when not most derived
    return r;
}

void __fastcall WrongThrowDataError(const String* text, const String* file, std::int32_t line) {
    Lobby_ThrowDataError(text, file, line + 1);  // wrong: the line number is off by one
}

// The formatted thrower through CompareThrow's signature (a format with
// arguments; the formatted text only goes to DebugLog, which the emulator
// spec compares).
void __fastcall OriginalFormatted(const String* text, const String* file, std::int32_t line) {
    Original_Lobby_ThrowDataErrorFormatted(text, file, line, "id %d, %s %x", line, "field", line >> 3);
}
void __fastcall OurFormatted(const String* text, const String* file, std::int32_t line) {
    Lobby_ThrowDataErrorFormatted(text, file, line, "id %d, %s %x", line, "field", line >> 3);
}

// The unwinding on the scene heap (test/scene.h, every operator new /
// delete logged): the four message temporaries destroyed in their build
// order, or, when the constructor (stubbed) throws, in reverse and then the
// block freed; a marker logged from the constructor's own __finally checks
// that its frames unwind first.
constexpr std::uint32_t kCtorRaise = 0xE0005154;
constexpr std::uint32_t kCtorUnwound = 0xc7060000u;
bool g_dataErrorCtorRaises = false;

std::uint32_t StubCtorBody(std::uint32_t self) {
    __try {
        if (g_dataErrorCtorRaises) {
            RaiseException(kCtorRaise, 0, 0, nullptr);
        }
    } __finally {
        if (g_dataErrorCtorRaises) {
            test::scene::Log({kCtorUnwound});
        }
    }
    return self;
}

int CompareThrowUnwinding(test::Context& ctx, ThrowDataErrorFn ourData, ThrowDataErrorFn ourSync, int cases) {
    namespace scene = test::scene;
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures == 0; ++i) {
        test::Rng& rng = ctx.rng();
        std::memset(scene::Current().scene, 0, scene::kSceneBytes);
        scene::PutString(rng, 0x00, 0x100, rng.Below(40), static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : 1));
        scene::PutString(rng, 0x20, 0x200, 1 + rng.Below(40), 0);
        std::memcpy(initial, scene::Current().scene, sizeof(initial));
        const bool sync = rng.Chance(1, 2);
        g_dataErrorCtorRaises = rng.Chance(1, 3);
        const std::int32_t line = static_cast<std::int32_t>(rng.Below(5000));
        scene::RunOptions options;
        options.failSize = rng.Chance(1, 8) ? kDataErrorBytes : 0;
        const auto run = [&](ThrowDataErrorFn fn) {
            test::CalleeStubs stubs;
            const auto ctor = [](CGameData* world, std::uint32_t self, const std::uint32_t*) -> std::uint32_t {
                return StubCtorBody(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world)) + self);
            };
            stubs.Install<2, 0x006003b0>(ctor);  // CDataError::CDataError
            stubs.Install<2, 0x00600720>(ctor);  // CSyncError::CSyncError
            return scene::Run(
                initial, options,
                [&] {
                    fn(reinterpret_cast<const String*>(scene::ScenePtr(0x00)),
                       reinterpret_cast<const String*>(scene::ScenePtr(0x20)), line);
                    return 0u;
                },
                &stubs);
        };
        const scene::Result a = run(sync ? Original_Lobby_ThrowSyncError : Original_Lobby_ThrowDataError);
        const scene::Result b = run(sync ? ourSync : ourData);
        if (!scene::Same(ctx, a, b, 0, sync ? "ThrowSyncError" : "ThrowDataError", i)) {
            ++failures;
        }
    }
    g_dataErrorCtorRaises = false;
    return failures;
}

// Wrong: the message temporaries destroyed in reverse order on the throw.
void __fastcall ReversedThrowDataError(const String* text, const String* file, std::int32_t line) {
    String first[4];
    BuildMessage(first, text, file, line);
    for (const int k : {3, 2, 1, 0}) {
        msvc6::String_Erase(&first[k], nullptr, 0, Npos());
        msvc6::String_Tidy(&first[k], nullptr, 1);
    }
    auto* const error = static_cast<lobby::CDataError*>(msvc6::GameOperatorNew(kDataErrorBytes));
    String message[4];
    void* thrown = nullptr;
    if (error != nullptr) {
        BuildMessage(message, text, file, line);
        thrown = Lobby_CDataError_Construct(error, nullptr, &message[3], 1);
    }
    __try {
        using ThrowFn = void(__stdcall*)(void* object, const void* info);
        msvc6::ThrowObject(&thrown, throw_info::kCDataError);
    } __finally {
        if (error != nullptr) {
            for (const int k : {3, 2, 1, 0}) {
                msvc6::String_Destroy(&message[k], nullptr);
            }
        }
    }
}

}  // namespace

S3RE_TEST(Win32ExceptionsUnwinding_MatchOriginal) {
    CompareThrowUnwinding(ctx, &Lobby_ThrowDataError, &Lobby_ThrowSyncError, 400);
}

S3RE_TEST(Win32ExceptionsUnwinding_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareThrowUnwinding(probe, &ReversedThrowDataError, &ReversedThrowDataError, 400) > 0);
}

S3RE_TEST(Win32Exceptions_MatchOriginal) {
    CompareCtors(ctx,
                 {{&Win32_CException_Construct, test::AnyFunction(&Win32_CRunTimeError_Construct),
                   test::AnyFunction(&Lobby_CDataError_Construct), test::AnyFunction(&Lobby_CSyncError_Construct),
                   test::AnyFunction(&Lobby_CReparseError_Construct)}},
                 20000);
    CompareThrow(ctx, Original_Lobby_ThrowDataError, &Lobby_ThrowDataError, 500);
    CompareThrow(ctx, Original_Lobby_ThrowSyncError, &Lobby_ThrowSyncError, 500);
    CompareThrow(ctx, &OriginalFormatted, &OurFormatted, 500);
}

S3RE_TEST(Win32Exceptions_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareCtors(probe,
                     {{&Win32_CException_Construct, &WrongRunTimeError, test::AnyFunction(&Lobby_CDataError_Construct),
                       test::AnyFunction(&Lobby_CSyncError_Construct), test::AnyFunction(&Lobby_CReparseError_Construct)}},
                     2000);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareThrow(probe, Original_Lobby_ThrowDataError, &WrongThrowDataError, 50);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
