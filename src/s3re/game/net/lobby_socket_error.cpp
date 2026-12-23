// Lobby::CSocketError (Dirk\Lobby.cpp; RTTI): the exception the lobby's
// WinSock code throws, and CSocketAddress::Resolve, its first thrower.
//
// CSocketError (0x1c bytes): a Win32::CRunTimeError (+0 vtable 0x65d390,
// +4 the virtual-base pointer 0x65d398, +8 the message) and +0x18 the
// WinSock error code.
//
// CSocketError(const string& message, code, mostDerived) (0x005ed800) ret
//   0xc: if mostDerived, +4 = 0x65d398; CRunTimeError(message, 0)
//   (0x614c60); +0x18 = code; vtable; then its Describe (vf01) into a
//   temporary that is destroyed again (split, erase, free inlined; a removed
//   log call). EAX = this.
// ~CSocketError (0x005ed990): the message at +8 destroyed (split, erase,
//   free inlined), then ~CObject (0x610330), whose EAX it returns. The
//   scalar deleting destructor (0x005ed970) (flags) ret 4: the destructor,
//   operator delete when flags & 1; EAX = this.
// Describe (vf01, 0x005eda90) (string* result) ret 4: " at " and "Winsock
//   Error #" built through the out-of-line constructors (0x407a50 /
//   0x4078a0), _ultoa(code, 10) (0x6213aa), then "Winsock Error #" + code
//   (0x401c70), + " at " (0x4077f0), + the message (0x4077f0); the result
//   constructed from that (0x4078a0); the five temporaries destroyed with
//   the out-of-line erase (sum, its two parts, the two texts). Allocator
//   bytes: the original's are uninitialized stack bytes (never read; ours 0).
//   EAX = result.
// Lobby_ThrowSocketError (0x005edd80, our name): fastcall (ECX = the
//   failed condition's text or null, EDX = the source file's name, stack:
//   line, code) ret 8, never returns: message = text (through the
//   constructors when not null) + ", file " + file + ", line " +
//   _itoa(line, 10) (0x401c70, 0x437480, 0x401c70, 0x401c70; the four
//   temporaries destroyed with the out-of-line erase after assigning the
//   whole to the message); a CSocketError (operator new 0x1c bytes, most
//   derived) with the message and code is thrown as a pointer (ThrowInfo
//   0x689b98; null when operator new fails). The message itself is left to
//   the original's unwinding (ours leaks it, as Lobby_ThrowDataError does).
// CSocketAddress::Resolve (0x005ed710): when the host name (+0x14) is not
//   equal to "" (0x7a7868; compare inlined): hostent = gethostbyname
//   (0x5ec8b0) of it (the static empty text 0x6553a0 when it has no
//   buffer); null: Lobby_ThrowSocketError("host != NULL", Lobby.cpp, 2348,
//   WSAGetLastError() (0x5ec8c0)); else h_length bytes of h_addr_list[0]
//   copied to the address (+8) and the host name set to "" (0x413d70). EAX:
//   none (callers ignore it).

#include "game/framework/thread_layout.h"
#include "game/net/lobby_errors_layout.h"
#include "game/net/socket_address.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_base.h"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_Winsock_gethostbyname(const char* name);  // game/net/lobby_winsock.cpp
std::uint32_t __stdcall Lobby_Winsock_WSAGetLastError();                   // game/net/lobby_winsock.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
char* __cdecl Crt_ultoa(std::uint32_t value, char* buffer, std::uint32_t radix);  // msvc6/crt_convert.cpp
char* __cdecl Crt_itoa(std::uint32_t value, char* buffer, std::uint32_t radix);   // msvc6/crt_convert.cpp
}  // namespace s3re::msvc6

namespace s3re::msvc6 {
std::int32_t __fastcall String_CompareChars(const String* self, void* edx, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
}  // namespace s3re::msvc6

namespace s3re::game {


namespace {

using lobby::CSocketError;
using msvc6::String;

constexpr std::uintptr_t kDescribe = 0x005eda90;          // CSocketError::Describe (vf01)
constexpr std::uintptr_t kUltoa = 0x006213aa;             // _ultoa
constexpr std::uintptr_t kItoa = 0x00621380;              // _itoa
constexpr std::uintptr_t kGetHostByName = 0x005ec8b0;     // the WinSock loader's gethostbyname
constexpr std::uintptr_t kWSAGetLastError = 0x005ec8c0;   // the WinSock loader's WSAGetLastError
constexpr std::uintptr_t kThrowSocketError = 0x005edd80;  // Lobby_ThrowSocketError
constexpr std::int32_t kDecimal = 10;
constexpr std::uint32_t kSocketErrorBytes = 0x1c;
constexpr std::int32_t kLineResolve = 2348;  // Dirk\Lobby.cpp, ASSERT(host != NULL)

#pragma pack(push, 1)

using lobby::SocketAddress;

struct HostEnt {
    char* name;
    char** aliases;
    std::int16_t addressType;
    std::int16_t length;   // +0x0a
    char** addresses;      // +0x0c
};
#pragma pack(pop)

CSocketError* AsError(lobby::CSocketError* self) {
    return self;
}

}  // namespace

lobby::CSocketError* __fastcall Lobby_CSocketError_Construct(s3re::game::lobby::CSocketError* self, void* edx, const String* message, std::int32_t code,
                                              std::uint32_t mostDerived);
void __fastcall Lobby_CSocketError_Destroy(s3re::game::lobby::CSocketError* self, void* edx);
lobby::CSocketError* __fastcall Lobby_CSocketError_ScalarDeletingDestructor(s3re::game::lobby::CSocketError* self, void* edx, std::uint32_t flags);
String* __fastcall Lobby_CSocketError_Describe(s3re::game::lobby::CSocketError* self, void* edx, String* result);
void __fastcall Lobby_ThrowSocketError(const char* condition, const char* file, std::int32_t line,
                                       std::int32_t code);
void __fastcall Lobby_CSocketAddress_Resolve(lobby::SocketAddress* self, void* edx);

using DestroyFn = std::uint32_t(__fastcall*)(s3re::game::lobby::CSocketError*, void*);
using ResolveFn = void(__fastcall*)(lobby::SocketAddress*, void*);

using ConstructFn = decltype(&Lobby_CSocketError_Construct);
// The constructors under their second names, with the most-derived flag
// (S3RE_PART_FUNCTION).
extern "C" {
lobby::CSocketError* __fastcall Lobby_CSocketError_ConstructPart(lobby::CSocketError* self, void* edx, const String* message, std::int32_t code, std::uint32_t mostDerived) noexcept(false);
}

S3RE_HOOK(0x005ed800, Lobby_CSocketError_Construct, ConstructFn, Original_Lobby_CSocketError_Construct,
          Lobby_CSocketError_Construct);
S3RE_HOOK(0x005ed990, Lobby_CSocketError_Destroy, decltype(&Lobby_CSocketError_Destroy), Original_Lobby_CSocketError_Destroy,
          Lobby_CSocketError_Destroy);
using DeletingFn = decltype(&Lobby_CSocketError_ScalarDeletingDestructor);
S3RE_HOOK(0x005ed970, Lobby_CSocketError_ScalarDeletingDestructor, DeletingFn,
          Original_Lobby_CSocketError_ScalarDeletingDestructor, Lobby_CSocketError_ScalarDeletingDestructor);
using DescribeFn = decltype(&Lobby_CSocketError_Describe);
S3RE_HOOK(0x005eda90, Lobby_CSocketError_Describe, DescribeFn, Original_Lobby_CSocketError_Describe,
          Lobby_CSocketError_Describe);
using ThrowFn = decltype(&Lobby_ThrowSocketError);
S3RE_HOOK(0x005edd80, Lobby_ThrowSocketError, ThrowFn, Original_Lobby_ThrowSocketError, Lobby_ThrowSocketError);
S3RE_HOOK(0x005ed710, Lobby_CSocketAddress_Resolve, decltype(&Lobby_CSocketAddress_Resolve), Original_Lobby_CSocketAddress_Resolve,
          Lobby_CSocketAddress_Resolve);

// Purpose: Constructor of the exception thrown when a WinSock call of the
// lobby fails (keeps the message and the WinSock error code).
lobby::CSocketError* __fastcall Lobby_CSocketError_Construct(lobby::CSocketError* self, void* edx, const String* message, std::int32_t code, std::uint32_t mostDerived) {
    return Lobby_CSocketError_ConstructPart(self, edx, message, code, mostDerived);
}

lobby::CSocketError::CSocketError(const String* text, std::int32_t code_)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCSocketError)), CRunTimeError(text), code(code_) {
    S3RE_PART_FUNCTION("@Lobby_CSocketError_ConstructPart@20");
    S3RE_ORIGINAL_VTABLE(this, kCSocketError);
    framework::DropDescription(this, S3RE_CALL(kDescribe, Lobby_CSocketError_Describe));
}

// Purpose: Destructor of the lobby's WinSock exception.
void __fastcall Lobby_CSocketError_Destroy(s3re::game::lobby::CSocketError* self, void* /*edx*/) {
    self->CSocketError::~CSocketError();
}

// Purpose: The deleting destructor of the lobby's WinSock exception.
lobby::CSocketError* __fastcall Lobby_CSocketError_ScalarDeletingDestructor(s3re::game::lobby::CSocketError* self, void* /*edx*/, std::uint32_t flags) {
    Lobby_CSocketError_Destroy(self, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: The error report's text of the lobby's WinSock exception:
// "Winsock Error #<code> at <message>".
String* __fastcall Lobby_CSocketError_Describe(lobby::CSocketError* self, void* /*edx*/, String* result) {
    return self->CSocketError::Describe(result);
}

String* lobby::CSocketError::Describe(String* result) {
    const std::uint8_t allocator = 0;  // the original's are uninitialized stack bytes
    String at;
    framework::MakeEmpty(&at, allocator);
    framework::AssignThroughConstructors(&at, texts::kSpaceAt.c_str(), &allocator);
    String head;
    framework::MakeEmpty(&head, allocator);
    framework::AssignThroughConstructors(&head, texts::kWinsockError.c_str(), &allocator);
    char digits[16];
    const char* number = S3RE_CALL(kUltoa, msvc6::Crt_ultoa)(static_cast<std::uint32_t>(code), digits, kDecimal);
    String withCode, withAt, whole;
    msvc6::String_ConcatChars(&withCode, &head, number);
    msvc6::String_ConcatString(&withAt, &withCode, &at);
    msvc6::String_ConcatString(&whole, &withAt, &message);
    msvc6::String_FromSubstr(result, nullptr, &whole, 0, 0xFFFFFFFFu, &allocator);
    for (String* s : {&whole, &withAt, &withCode, &head, &at}) {
        framework::CallEraseAndFree(s);
    }
    return result;
}

// Purpose: Throws the lobby's WinSock exception with a message naming the
// failed condition, the source file and line, and the WinSock error code.
void __fastcall Lobby_ThrowSocketError(const char* condition, const char* file, std::int32_t line,
                                       std::int32_t code) {
    const std::uint8_t allocator = 0;  // the original's is an uninitialized stack byte
    String message;
    framework::MakeEmpty(&message, allocator);
    if (condition != nullptr) {
        framework::AssignThroughConstructors(&message, condition, &allocator);
    }
    char digits[16];
    String withFile, withName, withLine, whole;
    msvc6::String_ConcatChars(&withFile, &message, texts::kCommaFile.c_str());
    msvc6::String_ConcatChars2(&withName, &withFile, file);
    msvc6::String_ConcatChars(&withLine, &withName, texts::kCommaLine.c_str());
    const char* number = S3RE_CALL(kItoa, msvc6::Crt_itoa)(line, digits, kDecimal);
    msvc6::String_ConcatChars(&whole, &withLine, number);
    msvc6::String_AssignSubstr(&message, nullptr, &whole, 0, g_stringNpos.get());
    for (String* s : {&whole, &withLine, &withName, &withFile}) {
        framework::CallEraseAndFree(s);
    }
    void* error = msvc6::GameOperatorNew(kSocketErrorBytes);
    void* thrown = error != nullptr ? Lobby_CSocketError_Construct(static_cast<s3re::game::lobby::CSocketError*>(error), nullptr, &message, code, 1) : nullptr;
    msvc6::ThrowObject(&thrown, throw_info::kCSocketError);
    __assume(0);  // _CxxThrowException never returns
}

// Purpose: Resolves the host name of a lobby network address (a name given
// instead of an IP address) with gethostbyname, once, before the address is
// used; throws the WinSock exception when the name is unknown.
void __fastcall Lobby_CSocketAddress_Resolve(lobby::SocketAddress* self, void* /*edx*/) {
    auto* address = self;
    const char* const empty = texts::kEmpty.c_str();
    if (msvc6::String_CompareChars(&address->host, nullptr, 0, address->host.len, empty,
                                   static_cast<std::uint32_t>(std::strlen(empty))) == 0) {
        return;  // equal to "" (inlined compare): nothing to resolve
    }
    const char* name = address->host.ptr != nullptr ? address->host.ptr : reinterpret_cast<const char*>(g_stringNullBuffer.address());
    const auto* host = reinterpret_cast<const HostEnt*>(
        static_cast<std::uintptr_t>(S3RE_CALL(kGetHostByName, Lobby_Winsock_gethostbyname)(
            name)));
    if (host == nullptr) {
        const auto error = static_cast<std::int32_t>(S3RE_CALL(kWSAGetLastError, Lobby_Winsock_WSAGetLastError)());
        S3RE_CALL(kThrowSocketError, Lobby_ThrowSocketError)(texts::kHostNotNull.c_str(),
                                                             texts::kLobbyFile.c_str(), kLineResolve, error);
    }
    std::memcpy(&address->address, host->addresses[0], static_cast<std::size_t>(host->length));
    msvc6::String_AssignTextOrEmpty(&address->host, nullptr, texts::kEmpty.c_str());
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: CSocketError objects built by the original and ours from the same
// message (random text, sometimes none) and code; compared: EAX, the
// object's vtable, vbase pointer, code and message (length, capacity,
// share count, text), and the description each makes of the other's
// object (allocator byte left out: an uninitialized byte of the original).
// The destructors on copies of one object: EAX and the object after. The
// thrower under SEH: the throw info and the thrown object (vtable, vbase,
// code, message). Resolve on addresses with an empty or a set host name,
// gethostbyname and WSAGetLastError replaced by recording stubs (a fake
// hostent or null): compared the address bytes, the host name and the
// thrown object.
// ---------------------------------------------------------------------------

namespace {

String MakeText(test::Context& ctx, char* storage, std::uint32_t maxLength) {
    String text{};
    if (ctx.rng().Chance(1, 6)) {
        return text;
    }
    const std::uint32_t length = ctx.rng().Below(maxLength);
    for (std::uint32_t k = 0; k < length; ++k) {
        storage[k] = static_cast<char>('a' + ctx.rng().Below(26));
    }
    storage[length] = 0;
    msvc6::String_Tidy(&text, nullptr, 0);
    msvc6::String_AssignChars(&text, nullptr, storage, length);
    return text;
}

bool SameString(test::Context& ctx, const String& a, const String& b, bool allocator) {
    bool same = !allocator || S3RE_EXPECT_EQ(a.allocator, b.allocator);
    same &= S3RE_EXPECT_EQ(a.len, b.len);
    same &= S3RE_EXPECT_EQ(a.res, b.res);
    same &= S3RE_EXPECT_EQ(a.ptr == nullptr, b.ptr == nullptr);
    if (same && a.ptr != nullptr) {
        same &= S3RE_EXPECT_MEM_EQ(a.ptr - 1, b.ptr - 1, a.len + 2);
    }
    return same;
}

bool SameError(test::Context& ctx, const CSocketError& a, const CSocketError& b) {
    bool same = S3RE_EXPECT_EQ(msvc6::VtableWord(&a), msvc6::VtableWord(&b));
    same &= S3RE_EXPECT_EQ(framework::VbtableWord(&a), framework::VbtableWord(&b));
    same &= S3RE_EXPECT_EQ(a.code, b.code);
    same &= SameString(ctx, a.message, b.message, true);
    return same;
}

struct Thrown {
    bool threw = false;
    std::uint32_t info = 0;
    msvc6::ObjectBytes<CSocketError> error{};
    char text[256] = {};
};

int CaptureThrow(EXCEPTION_POINTERS* info, Thrown* out) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    out->threw = true;
    out->info = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
    const auto* object = *reinterpret_cast<const CSocketError* const*>(record->ExceptionInformation[1]);
    if (object != nullptr) {
        out->error = msvc6::BytesOf(*object);
        if (object->message.ptr != nullptr) {
            std::memcpy(out->text, object->message.ptr, std::min<std::uint32_t>(object->message.len, 255));
        }
        out->error->message.ptr = nullptr;
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

Thrown GuardedThrow(ThrowFn fn, const char* condition, const char* file, std::int32_t line, std::int32_t code) {
    Thrown out;
    __try {
        fn(condition, file, line, code);
    } __except (CaptureThrow(GetExceptionInformation(), &out)) {
    }
    return out;
}

Thrown GuardedResolve(ResolveFn fn, lobby::SocketAddress* address) {
    Thrown out;
    __try {
        fn(address, nullptr);
    } __except (CaptureThrow(GetExceptionInformation(), &out)) {
    }
    return out;
}

bool SameThrow(test::Context& ctx, const Thrown& a, const Thrown& b) {
    bool same = S3RE_EXPECT_EQ(a.threw, b.threw);
    if (same && a.threw) {
        same &= S3RE_EXPECT_EQ(a.info, b.info);
        same &= S3RE_EXPECT_EQ(msvc6::VtableWord(a.error.get()), msvc6::VtableWord(b.error.get()));
        same &= S3RE_EXPECT_EQ(framework::VbtableWord(a.error.get()), framework::VbtableWord(b.error.get()));
        same &= S3RE_EXPECT_EQ(a.error->code, b.error->code);
        same &= S3RE_EXPECT_EQ(a.error->message.len, b.error->message.len);
        same &= S3RE_EXPECT_EQ(a.error->message.res, b.error->message.res);
        same &= S3RE_EXPECT_EQ(a.error->message.allocator, b.error->message.allocator);
        same &= S3RE_EXPECT_MEM_EQ(a.text, b.text, sizeof(a.text));
    }
    return same;
}

struct Functions {
    ConstructFn construct;
    DestroyFn destroy;
    DeletingFn deleting;
    DescribeFn describe;
    ThrowFn throwError;
    ResolveFn resolve;
};

Functions Originals() {
    return {Original_Lobby_CSocketError_Construct, test::AnyFunction(Original_Lobby_CSocketError_Destroy),
            Original_Lobby_CSocketError_ScalarDeletingDestructor, Original_Lobby_CSocketError_Describe,
            Original_Lobby_ThrowSocketError, Original_Lobby_CSocketAddress_Resolve};
}

Functions Ours() {
    return {&Lobby_CSocketError_Construct, test::AnyFunction(&Lobby_CSocketError_Destroy), &Lobby_CSocketError_ScalarDeletingDestructor,
            &Lobby_CSocketError_Describe, &Lobby_ThrowSocketError, &Lobby_CSocketAddress_Resolve};
}

int CompareErrors(test::Context& ctx, const Functions& ours, int cases) {
    const Functions originals = Originals();
    int failures = 0;
    char storage[64];
    for (int i = 0; i < cases && failures < 3; ++i) {
        String message = MakeText(ctx, storage, 40);
        const auto code = static_cast<std::int32_t>(ctx.rng().Chance(1, 3) ? ctx.rng().Next32() : 10000 + ctx.rng().Below(200));
        const std::uint32_t mostDerived = ctx.rng().Below(2);
        msvc6::ObjectBytes<CSocketError> a{}, b{};
        ctx.rng().Fill(a.get(), sizeof(a));
        b = a;
        lobby::CSocketError* ra = originals.construct(a.get(), nullptr, &message, code, mostDerived);
        lobby::CSocketError* rb = ours.construct(b.get(), nullptr, &message, code, mostDerived);
        bool same = S3RE_EXPECT(ra == a.get() && rb == b.get());
        same &= SameError(ctx, *a.get(), *b.get());
        // Descriptions of the same object.
        String da{}, db{};
        originals.describe(a.get(), nullptr, &da);
        ours.describe(a.get(), nullptr, &db);
        same &= SameString(ctx, da, db, false);
        msvc6::String_Tidy(&da, nullptr, 1);
        msvc6::String_Tidy(&db, nullptr, 1);
        // Destructors (the plain one, or the deleting one on heap copies).
        if (ctx.rng().Chance(1, 2)) {
            // EAX is ~CObject's (an object count that changes between the
            // two calls), not compared.
            originals.destroy(a.get(), nullptr);
            ours.destroy(b.get(), nullptr);
            same &= SameError(ctx, *a.get(), *b.get());
        } else {
            const std::uint32_t flags = ctx.rng().Below(4);
            void* ha = msvc6::GameOperatorNew(sizeof(CSocketError));
            void* hb = msvc6::GameOperatorNew(sizeof(CSocketError));
            std::memcpy(ha, a.get(), sizeof(a));
            std::memcpy(hb, b.get(), sizeof(b));
            same &= S3RE_EXPECT(originals.deleting(static_cast<CSocketError*>(ha), nullptr, flags) == ha &&
                                ours.deleting(static_cast<CSocketError*>(hb), nullptr, flags) == hb);
            if ((flags & 1) == 0) {
                same &= SameError(ctx, *static_cast<CSocketError*>(ha), *static_cast<CSocketError*>(hb));
                msvc6::GameOperatorDelete(ha);
                msvc6::GameOperatorDelete(hb);
            }
        }
        // The thrower.
        char conditionText[48];
        char fileText[48];
        String condition = MakeText(ctx, conditionText, 30);
        String file = MakeText(ctx, fileText, 30);
        const char* conditionArg = condition.ptr;  // null now and then
        const char* fileArg = file.ptr != nullptr ? file.ptr : texts::kLobbyFile.c_str();
        const auto line = static_cast<std::int32_t>(ctx.rng().Chance(1, 4) ? ctx.rng().Next32() : ctx.rng().Below(5000));
        const Thrown ta = GuardedThrow(originals.throwError, conditionArg, fileArg, line, code);
        const Thrown tb = GuardedThrow(ours.throwError, conditionArg, fileArg, line, code);
        same &= SameThrow(ctx, ta, tb);
        msvc6::String_Tidy(&condition, nullptr, 1);
        msvc6::String_Tidy(&file, nullptr, 1);
        msvc6::String_Tidy(&message, nullptr, 1);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            ++failures;
        }
    }
    return failures;
}

// Resolve: the fake host.
HostEnt g_host{};
char g_hostAddress[16];
char* g_hostAddresses[2] = {g_hostAddress, nullptr};
bool g_hostFound = true;
std::int32_t g_lastError = 0;
// What the stubs saw in one run: the callees in order and the names looked up.
struct ResolveLog {
    int lookups = 0;
    int errors = 0;
    char name[32] = {};
};
ResolveLog g_log;

int CompareResolve(test::Context& ctx, ResolveFn ours, int cases) {
    test::CalleeStubs stubs;
    stubs.Install<0, kGetHostByName>([](game::CGameData*, std::uint32_t name, const std::uint32_t*) {
        ++g_log.lookups;
        std::strncpy(g_log.name, reinterpret_cast<const char*>(static_cast<std::uintptr_t>(name)), 31);
        return g_hostFound ? static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&g_host)) : 0u;
    });
    stubs.Install<0, kWSAGetLastError>(
        [](game::CGameData*, std::uint32_t, const std::uint32_t*) {
            ++g_log.errors;
            return static_cast<std::uint32_t>(g_lastError);
        });
    int failures = 0;
    char storage[64];
    for (int i = 0; i < cases && failures < 3; ++i) {
        msvc6::ObjectBytes<SocketAddress> base{};
        ctx.rng().Fill(base.get(), sizeof(base));
        base->host = MakeText(ctx, storage, 20);
        if (ctx.rng().Chance(1, 4)) {
            msvc6::String_Tidy(&base->host, nullptr, 1);  // empty
        }
        g_host.addresses = g_hostAddresses;
        g_hostFound = ctx.rng().Below(4) != 0;
        g_lastError = static_cast<std::int32_t>(11000 + ctx.rng().Below(10));
        g_host.length = static_cast<std::int16_t>(ctx.rng().Chance(1, 2) ? 4 : ctx.rng().Below(13));
        ctx.rng().Fill(g_hostAddress, sizeof(g_hostAddress));
        msvc6::ObjectBytes<SocketAddress> a = base, b = base;
        // Each its own copy of the host name.
        a->host = String{};
        b->host = String{};
        msvc6::String_Tidy(&a->host, nullptr, 0);
        msvc6::String_Tidy(&b->host, nullptr, 0);
        if (base->host.ptr != nullptr) {
            msvc6::String_AssignChars(&a->host, nullptr, base->host.ptr, base->host.len);
            msvc6::String_AssignChars(&b->host, nullptr, base->host.ptr, base->host.len);
        }
        a->host.allocator = b->host.allocator = base->host.allocator;
        g_log = ResolveLog{};
        const Thrown ta = GuardedResolve(Original_Lobby_CSocketAddress_Resolve, a.get());
        const ResolveLog logA = g_log;
        g_log = ResolveLog{};
        const Thrown tb = GuardedResolve(ours, b.get());
        const ResolveLog logB = g_log;
        stubs.Take();
        bool same = SameThrow(ctx, ta, tb);
        same &= S3RE_EXPECT_EQ(logA.lookups, logB.lookups);
        same &= S3RE_EXPECT_EQ(logA.errors, logB.errors);
        same &= S3RE_EXPECT_MEM_EQ(logA.name, logB.name, sizeof(logA.name));
        same &= S3RE_EXPECT_MEM_EQ(a.get(), b.get(), 0x14);
        same &= SameString(ctx, a->host, b->host, true);
        msvc6::String_Tidy(&a->host, nullptr, 1);
        msvc6::String_Tidy(&b->host, nullptr, 1);
        msvc6::String_Tidy(&base->host, nullptr, 1);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            ++failures;
        }
    }
    return failures;
}

// Wrong: the description without " at ".
String* __fastcall WrongSocketErrorDescribe(void* self, void*, String* result) {
    String whole;
    String head;
    const std::uint8_t allocator = 0;
    framework::MakeEmpty(&head, allocator);
    framework::AssignThroughConstructors(&head, texts::kWinsockError.c_str(), &allocator);
    msvc6::String_ConcatString(&whole, &head, &AsError(reinterpret_cast<lobby::CSocketError*>(self))->message);
    msvc6::String_FromSubstr(result, nullptr, &whole, 0, 0xFFFFFFFFu, &allocator);
    framework::CallEraseAndFree(&whole);
    framework::CallEraseAndFree(&head);
    return result;
}

// Wrong: copies 4 bytes whatever the hostent's length.
void __fastcall WrongResolve(lobby::SocketAddress* self, void*) {
    auto* address = static_cast<SocketAddress*>(self);
    if (address->host.len == 0) {
        return;
    }
    const char* name = address->host.ptr;
    const auto* host = reinterpret_cast<const HostEnt*>(
        static_cast<std::uintptr_t>(S3RE_CALL(kGetHostByName, Lobby_Winsock_gethostbyname)(
            name)));
    if (host == nullptr) {
        const auto error = static_cast<std::int32_t>(S3RE_CALL(kWSAGetLastError, Lobby_Winsock_WSAGetLastError)());
        S3RE_CALL(kThrowSocketError, Lobby_ThrowSocketError)(texts::kHostNotNull.c_str(),
                                                             texts::kLobbyFile.c_str(), kLineResolve, error);
    }
    std::memcpy(&address->address, host->addresses[0], 4);
    msvc6::String_AssignTextOrEmpty(&address->host, nullptr, texts::kEmpty.c_str());
}

}  // namespace

S3RE_TEST(LobbySocketError_MatchOriginal) {
    CompareErrors(ctx, Ours(), 1500);
    CompareResolve(ctx, &Lobby_CSocketAddress_Resolve, 1500);
}

S3RE_TEST(LobbySocketError_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Functions wrong = Ours();
        wrong.describe = test::AnyFunction(&WrongSocketErrorDescribe);
        S3RE_EXPECT(CompareErrors(probe, wrong, 500) > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        S3RE_EXPECT(CompareResolve(probe, &WrongResolve, 500) > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
