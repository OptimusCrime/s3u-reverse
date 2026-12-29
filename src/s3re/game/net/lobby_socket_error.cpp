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
#include "system/exceptions.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_base.h"
#include "system/compiler.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
const lobby::HostEnt* __fastcall Lobby_Winsock_gethostbyname(const char* name);  // game/net/lobby_winsock.cpp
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
constexpr std::uint32_t kSocketErrorBytes = sizeof(lobby::CSocketError);  // 0x1c
constexpr std::int32_t kLineResolve = 2348;  // Dirk\Lobby.cpp, ASSERT(host != NULL)

using lobby::SocketAddress;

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
S3RE_CONSTRUCT_PART(lobby::CSocketError, Lobby_CSocketError_ConstructPart, const String* message, std::int32_t code,
                    std::uint32_t mostDerived);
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
lobby::CSocketError* __fastcall Lobby_CSocketError_Construct(lobby::CSocketError* self, [[maybe_unused]] void* edx, const String* message, std::int32_t code, std::uint32_t mostDerived) {
    return Lobby_CSocketError_ConstructPart(self, S3RE_PART_EDX(edx) message, code, mostDerived);
}

lobby::CSocketError::CSocketError(const String* text, std::int32_t code_)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCSocketError)), CRunTimeError(text), code(code_) {
    S3RE_PART_FUNCTION(Lobby_CSocketError_ConstructPart, 20);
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
    S3RE_UNREACHABLE();  // _CxxThrowException never returns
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
    const char* name = address->host.ptr != nullptr ? address->host.ptr : g_stringNullBuffer.get();
    const lobby::HostEnt* const host = S3RE_CALL(kGetHostByName, Lobby_Winsock_gethostbyname)(name);
    if (host == nullptr) {
        const auto error = static_cast<std::int32_t>(S3RE_CALL(kWSAGetLastError, Lobby_Winsock_WSAGetLastError)());
        S3RE_CALL(kThrowSocketError, Lobby_ThrowSocketError)(texts::kHostNotNull.c_str(),
                                                             texts::kLobbyFile.c_str(), kLineResolve, error);
    }
    std::memcpy(&address->address, host->addresses[0], static_cast<std::size_t>(host->length));
    msvc6::String_AssignTextOrEmpty(&address->host, nullptr, texts::kEmpty.c_str());
}

}  // namespace s3re::game
