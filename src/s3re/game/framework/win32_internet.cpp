// The framework's WinINet wrapper (Win32\Internet.cpp and the unnamed unit
// before it; RTTI class names; round 14): Win32::CInternetHandle owns an
// HINTERNET, Win32::CInternetConnection opens a WinINet session
// (InternetOpenA) and connects to an FTP server, Win32::CFTPSession fetches
// a file from it. The lobby's FTP thread (Menus::priv::CFTPThread) uses them
// to download updates. Every WinINet function is called through the
// pointers CWininetLoader (0x6182c0, win32_wininet_loader.cpp) loaded.
//
// Win32::priv::CWininetLoader's call wrappers (fastcall: the first two
// arguments in ECX/EDX, the rest on the stack, callee pops): when the
// entry point was loaded, return its result; otherwise SetLastError(
// ERROR_MOD_NOT_FOUND, 126; the inventory notes said ERROR_PROC_NOT_FOUND)
// and return 0.
//   InternetCloseHandle 0x6183f0 (h), InternetSetStatusCallback 0x618410
//   (h, callback), InternetOpenA 0x618430 (5 arguments, ret 0xc),
//   InternetConnectA 0x618460 (8, ret 0x18), InternetGetLastResponseInfoA
//   0x6184a0 (3, ret 4), FtpGetFileA 0x6184d0 (7, ret 0x14).
//
// Win32::CInternetHandle (vtable 0x65d994: 0 scalar deleting destructor,
// 1 OnStatusCallback; 0x10 bytes; the empty base CWininetLoader sits at +4,
// the address of the handle):
//   CInternetHandle(h, owns) 0x618510 ret 8: the loader's constructor on
//     this + 4, then handle = h, owns = the byte, vtable. +0xc stays as it
//     was. EAX = this.
//   scalar deleting destructor 0x618540 (flags) ret 4: the destructor, then
//     operator delete (0x61e4ef) when bit 0 is set. EAX = this.
//   ~CInternetHandle 0x618560: vtable; Close (tail jump) when a handle is
//     set. EAX: Close's, else 0.
//   Close 0x618580: when it owns the handle, InternetCloseHandle; FALSE:
//     ThrowWin32Error("result != FALSE", Internet.cpp, 187, GetLastError(),
//     ""). Then owns = 0, handle = 0. EAX: the close's result (the
//     original's EAX without an owned handle is the low byte 0 over the
//     upper bytes of its SEH frame link; no caller reads it).
//   operator= 0x6187c0 (CInternetHandle& other) ret 4: unless other is this,
//     handle and owns copied and other's owns cleared (an auto_ptr-style
//     transfer; other keeps its handle). EAX = this.
//   Attach 0x6187e0 (h, owns) ret 8: owns, handle; InternetSetStatusCallback(
//     h, the static thunk 0x618a30, which calls slot 1 of the context
//     object); INTERNET_INVALID_STATUS_CALLBACK (-1): ThrowWin32Error(
//     "oldcallback != INTERNET_INVALID_STATUS_CALLBACK", line 224). EAX: the
//     callback call's result.
//   OnStatusCallback 0x618a20 (status, info, length) ret 0xc: lastStatus =
//     status. EAX = status.
//   StatusCallbackThunk 0x618a30 (b2-part2, a start Ghidra missed): the
//     INTERNET_STATUS_CALLBACK registered by Attach, stdcall (h, context,
//     status, info, length) ret 0x14: context is the CInternetHandle (the
//     context InternetConnectA / FtpGetFileA got); calls its slot 1
//     (status, info, length). EAX: the slot's.
//
// Win32::CInternetConnection (vtable 0x65d9a0):
//   CInternetConnection() 0x618a50: CInternetHandle(0, true), vtable.
//     EAX = this.
//   scalar deleting destructor 0x618a70 (also slot 0 of CFTPSession, folded):
//     ~CInternetHandle through the thunk 0x464de0, then delete on bit 0.
//   Open 0x618a90 (agent, accessType, proxy, proxyBypass, flags) ret 0x14:
//     InternetOpenA with them; null: ThrowWin32Error("result != NULL", line
//     261). Then Attach(handle, true). EAX: Attach's.
//   FTPConnect 0x618cf0 (CFTPSession* result, server, port, user, password,
//     flags) ret 0x18: InternetConnectA(handle, server, port, user, password,
//     INTERNET_SERVICE_FTP, flags, context = this). On success a
//     CFTPSession(connection) is built in *result; EAX = result. On failure:
//     GetLastError() == ERROR_INTERNET_EXTENDED_ERROR (12003): the server's
//     answer (InternetGetLastResponseInfoA(&code, buffer of 0x800, &length);
//     failing: ThrowWin32Error("retval", line 283, GetLastError(), "")),
//     then ThrowWin32Error("CInternetConnection::FTPConnect", line 284,
//     code, the answer's text); another error: ThrowWin32Error("result !=
//     NULL", line 287, GetLastError(), "").
//
// Win32::CFTPSession (vtable 0x65d9ac, 0x14 bytes):
//   CFTPSession(h) 0x619110 ret 4: CInternetHandle(h, false), +0x10 = 0,
//     vtable. EAX = this.
//   GetFile 0x619140 (remote, local, failIfExists, attributes, flags) ret
//     0x14: +0x10 = 0; FtpGetFileA(handle, remote, local, failIfExists,
//     attributes, flags, context = this). FALSE: ERROR_INTERNET_EXTENDED_
//     ERROR: the answer as above (failing: ThrowWin32Error("result", line
//     320)), then ThrowWin32Error("CFTPSession::GetFile", line 321, 12003,
//     the answer's text); another error: ThrowWin32Error("result != FALSE",
//     line 324, GetLastError(), ""). EAX: FtpGetFileA's.
//   OnStatusCallback 0x619560 (slot 1; status, info, length) ret 0xc
//     (b3-part4): CInternetHandle::OnStatusCallback 0x618a20 (a direct
//     call), then on INTERNET_STATUS_RESPONSE_RECEIVED (0x29) adds *info
//     (the bytes received) to +0x10. EAX: the new sum on 0x29, else the
//     base's (the status).
//
// The "" location strings: string(""), through the temporaries the
// original builds (exception_strings.h); their allocator bytes are
// uninitialized stack in the original, 0 in ours (never read). The answer
// texts go through _Tidy + assign(text, n) and the copy constructor
// (0x4078a0). The throwers never return; the original's clean-up after
// them is not reached, ours returns.

#include "game/framework/win32_internet_layout.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"

#include <windows.h>

#include <array>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __cdecl JmpThunk_464de0();  // ../msvc6/thunks_adjustor.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp
std::uint32_t __fastcall Win32_CWininetLoader_InternetGetLastResponseInfoA(
    std::uint32_t error, std::uint32_t buffer, std::uint32_t length);           // framework/win32_internet.cpp
void* __fastcall Win32_CWininetLoader_Construct(void* self, void*);             // framework/win32_wininet_loader.cpp
std::uint32_t __fastcall Win32_CInternetHandle_Destroy(s3re::game::framework::CInternetHandle* self, void*);      // framework/win32_internet.cpp
std::uint32_t __fastcall Win32_CInternetHandle_Close(s3re::game::framework::CInternetHandle* self, void*);        // framework/win32_internet.cpp
void* __fastcall Win32_CFTPSession_Construct(s3re::game::framework::CFTPSession* self, void*, void* handle);  // framework/win32_internet.cpp

namespace framework {

// Win32::CInternetHandle (0x10 bytes).

}  // namespace framework

namespace {

using framework::CFTPSession;
using framework::CInternetHandle;
using msvc6::String;

constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;
constexpr std::uintptr_t kLoaderConstruct = 0x006182c0;    // Win32::priv::CWininetLoader::CWininetLoader
constexpr std::uintptr_t kCloseHandle = 0x006183f0;        // CWininetLoader::InternetCloseHandle
constexpr std::uintptr_t kSetStatusCallback = 0x00618410;  // CWininetLoader::InternetSetStatusCallback
constexpr std::uintptr_t kOpen = 0x00618430;               // CWininetLoader::InternetOpenA
constexpr std::uintptr_t kConnect = 0x00618460;            // CWininetLoader::InternetConnectA
constexpr std::uintptr_t kLastResponseInfo = 0x006184a0;   // CWininetLoader::InternetGetLastResponseInfoA
constexpr std::uintptr_t kFtpGetFile = 0x006184d0;         // CWininetLoader::FtpGetFileA
constexpr std::uintptr_t kHandleConstruct = 0x00618510;    // CInternetHandle::CInternetHandle
constexpr std::uintptr_t kHandleDestroy = 0x00618560;      // ~CInternetHandle
constexpr std::uintptr_t kHandleDestroyThunk = 0x00464de0;  // jmp ~CInternetHandle
constexpr std::uintptr_t kClose = 0x00618580;              // CInternetHandle::Close
constexpr std::uintptr_t kAttach = 0x006187e0;             // CInternetHandle::Attach
constexpr std::uintptr_t kFtpSessionConstruct = 0x00619110;  // CFTPSession::CFTPSession
S3RE_CODE_CONSTANT std::uintptr_t kStatusCallbackThunk = S3RE_CODE(0x00618a30, Win32_CInternetHandle_StatusCallbackThunk);  // the INTERNET_STATUS_CALLBACK (stdcall, 5 arguments)
constexpr std::uintptr_t kHandleOnStatusCallback = 0x00618a20;  // CInternetHandle::OnStatusCallback (slot 1)
constexpr std::uint32_t kStatusResponseReceived = 0x29;  // INTERNET_STATUS_RESPONSE_RECEIVED (41)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;

constexpr std::uint32_t kErrorModNotFound = 126;              // ERROR_MOD_NOT_FOUND
constexpr std::uint32_t kErrorInternetExtendedError = 12003;  // ERROR_INTERNET_EXTENDED_ERROR
constexpr std::uint32_t kInvalidStatusCallback = 0xFFFFFFFFu;  // INTERNET_INVALID_STATUS_CALLBACK
constexpr std::uint32_t kServiceFtp = 1;                       // INTERNET_SERVICE_FTP
constexpr std::uint32_t kAnswerSize = 0x800;                   // the answer buffer of FTPConnect / GetFile

// Source lines of the checks (Win32\Internet.cpp).
constexpr std::uint32_t kLineClose = 187;
constexpr std::uint32_t kLineAttach = 224;
constexpr std::uint32_t kLineOpen = 261;
constexpr std::uint32_t kLineConnectAnswer = 283;
constexpr std::uint32_t kLineConnectServer = 284;
constexpr std::uint32_t kLineConnect = 287;
constexpr std::uint32_t kLineGetFileAnswer = 320;
constexpr std::uint32_t kLineGetFileServer = 321;
constexpr std::uint32_t kLineGetFile = 324;

using ThrowWin32ErrorFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                            std::uint32_t error, const String* location);
using MemberFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using CtorFn = void*(__fastcall*)(s3re::game::framework::CInternetHandle* self, void* edx);
using HandleCtorFn = void*(__fastcall*)(s3re::game::framework::CInternetHandle* self, void* edx, void* handle, std::uint32_t owns);
using AttachFn = std::uint32_t(__fastcall*)(s3re::game::framework::CInternetHandle* self, void* edx, void* handle, std::uint32_t owns);
using FtpSessionCtorFn = void*(__fastcall*)(s3re::game::framework::CFTPSession* self, void* edx, void* handle);
using CloseHandleFn = std::uint32_t(__fastcall*)(void* handle);
using SetStatusCallbackFn = std::uint32_t(__fastcall*)(void* handle, std::uintptr_t callback);
using OpenFn = void*(__fastcall*)(const char* agent, std::uint32_t accessType, const char* proxy,
                                  const char* proxyBypass, std::uint32_t flags);
using ConnectFn = void*(__fastcall*)(void* internet, const char* server, std::uint32_t port, const char* user,
                                     const char* password, std::uint32_t service, std::uint32_t flags,
                                     void* context);
using LastResponseInfoFn = std::uint32_t(__fastcall*)(std::uint32_t* error, char* buffer, std::uint32_t* length);
using FtpGetFileFn = std::uint32_t(__fastcall*)(void* connection, const char* remote, const char* local,
                                                std::uint32_t failIfExists, std::uint32_t attributes,
                                                std::uint32_t flags, void* context);

CInternetHandle* AsHandle(void* self) { return static_cast<CInternetHandle*>(self); }

template <typename Fn>
Fn Code(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}

// The loader wrappers' "not loaded" result.
std::uint32_t NotLoaded() {
    g_importSetLastError.get()(kErrorModNotFound);
    return 0;
}

// The location is destroyed while the exception unwinds (its EH state in
// the original, b2-part4).
void Throw(const char* expression, std::uint32_t line, std::uint32_t error, const String* location) {
    framework::DestroyedOnUnwind(const_cast<String*>(location), [&] {
        S3RE_CALL_AS(kThrowWin32Error, Win32_ThrowWin32Error, ThrowWin32ErrorFn)(
            expression, texts::kInternetFile.c_str(), line, error, location);
    });
}

// A failed check: ThrowWin32Error(expression, line, GetLastError(), "").
void ThrowLastError(const char* expression, std::uint32_t line) {
    String location;
    framework::MakeEmpty(&location, 0);
    framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(), 0);
    const std::uint32_t error = g_importGetLastError.get()();
    Throw(expression, line, error, &location);
    framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
}

// The server's answer as the location: _Tidy + assign(text, n), the copy
// constructor (0x4078a0), assign(copy, 0, npos).
void AssignAnswer(String* location, const char* text) {
    const std::uint8_t allocator = 0;
    String fromText;
    framework::MakeEmpty(&fromText, allocator);
    msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
    String copy;
    msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu, &allocator);
    msvc6::String_AssignSubstr(location, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

// The failure of InternetConnectA / FtpGetFileA when WinINet says the
// server answered (ERROR_INTERNET_EXTENDED_ERROR): its answer becomes the
// exception's code (FTPConnect) and text. `answerCode` null: the code is
// ERROR_INTERNET_EXTENDED_ERROR (GetFile).
void ThrowServerAnswer(const char* infoExpression, std::uint32_t infoLine, const char* where, std::uint32_t line,
                       bool answerCode) {
    std::uint32_t code = 0;  // uninitialized in the original; written by the call before any use
    std::uint32_t length = kAnswerSize;
    char answer[kAnswerSize];
    if (S3RE_CALL_AS(kLastResponseInfo, Win32_CWininetLoader_InternetGetLastResponseInfoA, LastResponseInfoFn)(
            &code, answer, &length) == 0) {
        ThrowLastError(infoExpression, infoLine);
        return;  // not reached
    }
    String location;
    framework::MakeEmpty(&location, 0);
    AssignAnswer(&location, answer);
    Throw(where, line, answerCode ? code : kErrorInternetExtendedError, &location);
    framework::CallEraseAndFree(&location);  // not reached
}

}  // namespace

// ---------------------------------------------------------------------------
// Win32::priv::CWininetLoader's wrappers
// ---------------------------------------------------------------------------

// Purpose: closes a WinINet handle through the loaded wininet.dll.
std::uint32_t __fastcall Win32_CWininetLoader_InternetCloseHandle(void* handle) {
    const auto entry = reinterpret_cast<std::uint32_t(__stdcall*)(void*)>(g_wininetInternetCloseHandle.get());
    return entry != nullptr ? entry(handle) : NotLoaded();
}

// Purpose: installs a handle's status callback through the loaded wininet.dll.
std::uint32_t __fastcall Win32_CWininetLoader_InternetSetStatusCallback(void* handle, std::uintptr_t callback) {
    const auto entry = reinterpret_cast<std::uint32_t(__stdcall*)(void*, std::uintptr_t)>(
        g_wininetInternetSetStatusCallback.get());
    return entry != nullptr ? entry(handle, callback) : NotLoaded();
}

// Purpose: opens a WinINet session through the loaded wininet.dll.
std::uint32_t __fastcall Win32_CWininetLoader_InternetOpenA(std::uint32_t agent, std::uint32_t accessType,
                                                            std::uint32_t proxy, std::uint32_t proxyBypass,
                                                            std::uint32_t flags) {
    using Entry = std::uint32_t(__stdcall*)(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                                            std::uint32_t);
    const auto entry = reinterpret_cast<Entry>(g_wininetInternetOpenA.get());
    return entry != nullptr ? entry(agent, accessType, proxy, proxyBypass, flags) : NotLoaded();
}

// Purpose: connects to a server (the lobby's FTP server) through the
// loaded wininet.dll.
std::uint32_t __fastcall Win32_CWininetLoader_InternetConnectA(std::uint32_t internet, std::uint32_t server,
                                                               std::uint32_t port, std::uint32_t user,
                                                               std::uint32_t password, std::uint32_t service,
                                                               std::uint32_t flags, std::uint32_t context) {
    using Entry = std::uint32_t(__stdcall*)(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                                            std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t);
    const auto entry = reinterpret_cast<Entry>(g_wininetInternetConnectA.get());
    return entry != nullptr ? entry(internet, server, port, user, password, service, flags, context) : NotLoaded();
}

// Purpose: reads the server's last answer through the loaded wininet.dll.
std::uint32_t __fastcall Win32_CWininetLoader_InternetGetLastResponseInfoA(std::uint32_t error, std::uint32_t buffer,
                                                                           std::uint32_t length) {
    using Entry = std::uint32_t(__stdcall*)(std::uint32_t, std::uint32_t, std::uint32_t);
    const auto entry = reinterpret_cast<Entry>(g_wininetInternetGetLastResponseInfoA.get());
    return entry != nullptr ? entry(error, buffer, length) : NotLoaded();
}

// Purpose: downloads a file over FTP through the loaded wininet.dll.
std::uint32_t __fastcall Win32_CWininetLoader_FtpGetFileA(std::uint32_t connection, std::uint32_t remote,
                                                          std::uint32_t local, std::uint32_t failIfExists,
                                                          std::uint32_t attributes, std::uint32_t flags,
                                                          std::uint32_t context) {
    using Entry = std::uint32_t(__stdcall*)(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                                            std::uint32_t, std::uint32_t, std::uint32_t);
    const auto entry = reinterpret_cast<Entry>(g_wininetFtpGetFileA.get());
    return entry != nullptr ? entry(connection, remote, local, failIfExists, attributes, flags, context)
                            : NotLoaded();
}

using LoaderCloseFn = decltype(&Win32_CWininetLoader_InternetCloseHandle);
using LoaderSetCallbackFn = decltype(&Win32_CWininetLoader_InternetSetStatusCallback);
using LoaderOpenFn = decltype(&Win32_CWininetLoader_InternetOpenA);
using LoaderConnectFn = decltype(&Win32_CWininetLoader_InternetConnectA);
using LoaderResponseFn = decltype(&Win32_CWininetLoader_InternetGetLastResponseInfoA);
using LoaderFtpGetFileFn = decltype(&Win32_CWininetLoader_FtpGetFileA);

S3RE_HOOK(0x006183f0, Win32_CWininetLoader_InternetCloseHandle, LoaderCloseFn,
          Original_Win32_CWininetLoader_InternetCloseHandle, Win32_CWininetLoader_InternetCloseHandle);
S3RE_HOOK(0x00618410, Win32_CWininetLoader_InternetSetStatusCallback, LoaderSetCallbackFn,
          Original_Win32_CWininetLoader_InternetSetStatusCallback, Win32_CWininetLoader_InternetSetStatusCallback);
S3RE_HOOK(0x00618430, Win32_CWininetLoader_InternetOpenA, LoaderOpenFn, Original_Win32_CWininetLoader_InternetOpenA,
          Win32_CWininetLoader_InternetOpenA);
S3RE_HOOK(0x00618460, Win32_CWininetLoader_InternetConnectA, LoaderConnectFn,
          Original_Win32_CWininetLoader_InternetConnectA, Win32_CWininetLoader_InternetConnectA);
S3RE_HOOK(0x006184a0, Win32_CWininetLoader_InternetGetLastResponseInfoA, LoaderResponseFn,
          Original_Win32_CWininetLoader_InternetGetLastResponseInfoA,
          Win32_CWininetLoader_InternetGetLastResponseInfoA);
S3RE_HOOK(0x006184d0, Win32_CWininetLoader_FtpGetFileA, LoaderFtpGetFileFn, Original_Win32_CWininetLoader_FtpGetFileA,
          Win32_CWininetLoader_FtpGetFileA);

// ---------------------------------------------------------------------------
// Win32::CInternetHandle
// ---------------------------------------------------------------------------

// Purpose: makes the owner of a WinINet handle (loads wininet.dll first).
void* __fastcall Win32_CInternetHandle_Construct(s3re::game::framework::CInternetHandle* self, void*, void* handle, std::uint32_t owns) {
    CInternetHandle* const object = self;
    S3RE_CALL_AS(kLoaderConstruct, Win32_CWininetLoader_Construct, CtorFn)(
        reinterpret_cast<s3re::game::framework::CInternetHandle*>(&object->handle), nullptr);
    object->handle = handle;
    object->owns = static_cast<std::uint8_t>(owns);
    object->vtable = vtables::kCInternetHandle;
    return self;
}

// Purpose: destroys an Internet handle object and frees it when asked.
void* __fastcall Win32_CInternetHandle_ScalarDeletingDestructor(s3re::game::framework::CInternetHandle* self, void*, std::uint32_t flags) {
    S3RE_CALL_AS(kHandleDestroy, Win32_CInternetHandle_Destroy, MemberFn)(self, nullptr);
    if ((flags & 1) != 0) {
        S3RE_CALL_AS(kOperatorDelete, msvc6::Crt_OperatorDelete, void(__cdecl*)(void*))(self);
    }
    return self;
}

// Purpose: closes the handle when the object goes away.
std::uint32_t __fastcall Win32_CInternetHandle_Destroy(s3re::game::framework::CInternetHandle* self, void*) {
    CInternetHandle* const object = self;
    object->vtable = vtables::kCInternetHandle;
    if (object->handle == nullptr) {
        return 0;
    }
    return S3RE_CALL_AS(kClose, Win32_CInternetHandle_Close, MemberFn)(self, nullptr);
}

// Purpose: closes the WinINet handle if this object owns it, and forgets it.
std::uint32_t __fastcall Win32_CInternetHandle_Close(s3re::game::framework::CInternetHandle* self, void*) {
    CInternetHandle* const object = self;
    std::uint32_t result = 0;
    if (object->owns != 0) {
        result = S3RE_CALL_AS(kCloseHandle, Win32_CWininetLoader_InternetCloseHandle, CloseHandleFn)(object->handle);
        if (result == 0) {
            ThrowLastError(texts::kVerifyResult.c_str(), kLineClose);
        }
    }
    object->owns = 0;
    object->handle = nullptr;
    return result;
}

// Purpose: hands a handle (and its ownership) over from another object.
void* __fastcall Win32_CInternetHandle_Assign(s3re::game::framework::CInternetHandle* self, void*, void* other) {
    if (other != self) {
        CInternetHandle* const target = self;
        CInternetHandle* const source = AsHandle(other);
        target->handle = source->handle;
        target->owns = source->owns;
        source->owns = 0;
    }
    return self;
}

// Purpose: takes a new WinINet handle and routes its status callbacks to
// this object.
std::uint32_t __fastcall Win32_CInternetHandle_Attach(s3re::game::framework::CInternetHandle* self, void*, void* handle, std::uint32_t owns) {
    CInternetHandle* const object = self;
    object->owns = static_cast<std::uint8_t>(owns);
    object->handle = handle;
    const std::uint32_t old = S3RE_CALL_AS(kSetStatusCallback, Win32_CWininetLoader_InternetSetStatusCallback,
                                           SetStatusCallbackFn)(handle, kStatusCallbackThunk);
    if (old == kInvalidStatusCallback) {
        ThrowLastError(texts::kOldCallbackValid.c_str(), kLineAttach);
    }
    return old;
}

// Purpose: remembers the last status WinINet reported for the handle.
std::uint32_t __fastcall Win32_CInternetHandle_OnStatusCallback(s3re::game::framework::CInternetHandle* self, void*, std::uint32_t status,
                                                                std::uint32_t, std::uint32_t) {
    self->lastStatus = status;
    return status;
}

using HandleScalarDtorFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t flags);
using HandleAssignFn = void*(__fastcall*)(s3re::game::framework::CInternetHandle* self, void* edx, void* other);
using StatusCallbackFn = std::uint32_t(__fastcall*)(s3re::game::framework::CInternetHandle* self, void* edx, std::uint32_t status, std::uint32_t info,
                                                    std::uint32_t length);

S3RE_HOOK(0x00618510, Win32_CInternetHandle_Construct, decltype(&Win32_CInternetHandle_Construct), Original_Win32_CInternetHandle_Construct,
          Win32_CInternetHandle_Construct);
S3RE_HOOK(0x00618540, Win32_CInternetHandle_ScalarDeletingDestructor, decltype(&Win32_CInternetHandle_ScalarDeletingDestructor),
          Original_Win32_CInternetHandle_ScalarDeletingDestructor, Win32_CInternetHandle_ScalarDeletingDestructor);
S3RE_HOOK(0x00618560, Win32_CInternetHandle_Destroy, decltype(&Win32_CInternetHandle_Destroy), Original_Win32_CInternetHandle_Destroy,
          Win32_CInternetHandle_Destroy);
S3RE_HOOK(0x00618580, Win32_CInternetHandle_Close, decltype(&Win32_CInternetHandle_Close), Original_Win32_CInternetHandle_Close,
          Win32_CInternetHandle_Close);
S3RE_HOOK(0x006187c0, Win32_CInternetHandle_Assign, decltype(&Win32_CInternetHandle_Assign), Original_Win32_CInternetHandle_Assign,
          Win32_CInternetHandle_Assign);
S3RE_HOOK(0x006187e0, Win32_CInternetHandle_Attach, decltype(&Win32_CInternetHandle_Attach), Original_Win32_CInternetHandle_Attach,
          Win32_CInternetHandle_Attach);
S3RE_HOOK(0x00618a20, Win32_CInternetHandle_OnStatusCallback, decltype(&Win32_CInternetHandle_OnStatusCallback),
          Original_Win32_CInternetHandle_OnStatusCallback, Win32_CInternetHandle_OnStatusCallback);

// Purpose: WinINet's status callback for the framework's internet handles:
// passes each status report on to the handle it belongs to (slot 1,
// OnStatusCallback).
std::uint32_t __stdcall Win32_CInternetHandle_StatusCallbackThunk(void*, void* context, std::uint32_t status,
                                                                  std::uint32_t info, std::uint32_t length) {
    constexpr int kSlotOnStatusCallback = 1;
    const auto* vtable = *static_cast<const std::uintptr_t* const*>(context);
    return reinterpret_cast<StatusCallbackFn>(vtable[kSlotOnStatusCallback])(static_cast<s3re::game::framework::CInternetHandle*>(context), nullptr, status, info, length);
}

using StatusThunkFn = std::uint32_t(__stdcall*)(void* handle, void* context, std::uint32_t status, std::uint32_t info,
                                                std::uint32_t length);

S3RE_HOOK(0x00618a30, Win32_CInternetHandle_StatusCallbackThunk, StatusThunkFn,
          Original_Win32_CInternetHandle_StatusCallbackThunk, Win32_CInternetHandle_StatusCallbackThunk);

// ---------------------------------------------------------------------------
// Win32::CInternetConnection and Win32::CFTPSession
// ---------------------------------------------------------------------------

// Purpose: makes an (unopened) WinINet session object.
void* __fastcall Win32_CInternetConnection_Construct(s3re::game::framework::CInternetHandle* self, void*) {
    S3RE_CALL_AS(kHandleConstruct, Win32_CInternetHandle_Construct, HandleCtorFn)(self, nullptr, nullptr, 1);
    self->vtable = vtables::kCInternetConnection;
    return self;
}

// Purpose: destroys a session or FTP connection object and frees it when
// asked.
void* __fastcall Win32_CInternetConnection_ScalarDeletingDestructor(s3re::game::framework::CInternetHandle* self, void*, std::uint32_t flags) {
    S3RE_CALL_AS(kHandleDestroyThunk, msvc6::JmpThunk_464de0, MemberFn)(self, nullptr);
    if ((flags & 1) != 0) {
        S3RE_CALL_AS(kOperatorDelete, msvc6::Crt_OperatorDelete, void(__cdecl*)(void*))(self);
    }
    return self;
}

// Purpose: opens the WinINet session (InternetOpenA) the FTP download uses.
std::uint32_t __fastcall Win32_CInternetConnection_Open(s3re::game::framework::CInternetHandle* self, void*, const char* agent,
                                                        std::uint32_t accessType, const char* proxy,
                                                        const char* proxyBypass, std::uint32_t flags) {
    void* const handle =
        S3RE_CALL_AS(kOpen, Win32_CWininetLoader_InternetOpenA, OpenFn)(agent, accessType, proxy, proxyBypass, flags);
    if (handle == nullptr) {
        ThrowLastError(texts::kVerifyNotNull.c_str(), kLineOpen);
    }
    return S3RE_CALL_AS(kAttach, Win32_CInternetHandle_Attach, AttachFn)(self, nullptr, handle, 1);
}

// Purpose: connects the session to an FTP server and returns the
// connection; a refused connection becomes an exception with the server's
// answer.
void* __fastcall Win32_CInternetConnection_FTPConnect(s3re::game::framework::CInternetHandle* self, void*, s3re::game::framework::CFTPSession* result, const char* server,
                                                      std::uint32_t port, const char* user, const char* password,
                                                      std::uint32_t flags) {
    void* const connection = S3RE_CALL_AS(kConnect, Win32_CWininetLoader_InternetConnectA, ConnectFn)(
        self->handle, server, port, user, password, kServiceFtp, flags, self);
    if (connection == nullptr) {
        if (g_importGetLastError.get()() == kErrorInternetExtendedError) {
            ThrowServerAnswer(texts::kVerifyRetval.c_str(), kLineConnectAnswer, texts::kFtpConnectWhere.c_str(),
                              kLineConnectServer, true);
        }
        ThrowLastError(texts::kVerifyNotNull.c_str(), kLineConnect);
    }
    S3RE_CALL_AS(kFtpSessionConstruct, Win32_CFTPSession_Construct, FtpSessionCtorFn)(result, nullptr, connection);
    return result;
}

// Purpose: makes the object of one FTP connection (the handle is not owned).
void* __fastcall Win32_CFTPSession_Construct(s3re::game::framework::CFTPSession* self, void*, void* handle) {
    S3RE_CALL_AS(kHandleConstruct, Win32_CInternetHandle_Construct, HandleCtorFn)(reinterpret_cast<s3re::game::framework::CInternetHandle*>(self), nullptr, handle, 0);
    CFTPSession* const session = self;
    session->bytesReceived = 0;
    session->base.vtable = vtables::kCFTPSession;
    return self;
}

// Purpose: downloads one file from the FTP server; a failure becomes an
// exception with the server's answer.
std::uint32_t __fastcall Win32_CFTPSession_GetFile(s3re::game::framework::CFTPSession* self, void*, const char* remote, const char* local,
                                                   std::uint32_t failIfExists, std::uint32_t attributes,
                                                   std::uint32_t flags) {
    CFTPSession* const session = self;
    session->bytesReceived = 0;
    const std::uint32_t result = S3RE_CALL_AS(kFtpGetFile, Win32_CWininetLoader_FtpGetFileA, FtpGetFileFn)(
        session->base.handle, remote, local, failIfExists, attributes, flags, self);
    if (result == 0) {
        if (g_importGetLastError.get()() == kErrorInternetExtendedError) {
            ThrowServerAnswer(texts::kResultExpression.c_str(), kLineGetFileAnswer, texts::kGetFileWhere.c_str(),
                              kLineGetFileServer, false);
        } else {
            ThrowLastError(texts::kVerifyResult.c_str(), kLineGetFile);
        }
    }
    return result;
}

using ConnectionOpenFn = std::uint32_t(__fastcall*)(s3re::game::framework::CInternetHandle* self, void* edx, const char* agent, std::uint32_t accessType,
                                                    const char* proxy, const char* proxyBypass, std::uint32_t flags);
using FTPConnectFn = void*(__fastcall*)(s3re::game::framework::CInternetHandle* self, void* edx, void* result, const char* server, std::uint32_t port,
                                        const char* user, const char* password, std::uint32_t flags);
using GetFileFn = std::uint32_t(__fastcall*)(s3re::game::framework::CFTPSession* self, void* edx, const char* remote, const char* local,
                                             std::uint32_t failIfExists, std::uint32_t attributes,
                                             std::uint32_t flags);

S3RE_HOOK(0x00618a50, Win32_CInternetConnection_Construct, decltype(&Win32_CInternetConnection_Construct), Original_Win32_CInternetConnection_Construct,
          Win32_CInternetConnection_Construct);
S3RE_HOOK(0x00618a70, Win32_CInternetConnection_ScalarDeletingDestructor, decltype(&Win32_CInternetConnection_ScalarDeletingDestructor),
          Original_Win32_CInternetConnection_ScalarDeletingDestructor,
          Win32_CInternetConnection_ScalarDeletingDestructor);
S3RE_HOOK(0x00618a90, Win32_CInternetConnection_Open, decltype(&Win32_CInternetConnection_Open), Original_Win32_CInternetConnection_Open,
          Win32_CInternetConnection_Open);
S3RE_HOOK(0x00618cf0, Win32_CInternetConnection_FTPConnect, decltype(&Win32_CInternetConnection_FTPConnect),
          Original_Win32_CInternetConnection_FTPConnect, Win32_CInternetConnection_FTPConnect);
S3RE_HOOK(0x00619110, Win32_CFTPSession_Construct, decltype(&Win32_CFTPSession_Construct), Original_Win32_CFTPSession_Construct,
          Win32_CFTPSession_Construct);
S3RE_HOOK(0x00619140, Win32_CFTPSession_GetFile, decltype(&Win32_CFTPSession_GetFile), Original_Win32_CFTPSession_GetFile,
          Win32_CFTPSession_GetFile);

using FtpStatusCallbackFn = std::uint32_t(__fastcall*)(s3re::game::framework::CFTPSession* self, void* edx, std::uint32_t status, std::uint32_t info,
                                                       std::uint32_t length);

// Purpose: the FTP session's status callback: besides remembering the
// status, counts the bytes received so far (the download progress the
// lobby's FTP thread shows, probably).
std::uint32_t __fastcall Win32_CFTPSession_OnStatusCallback(s3re::game::framework::CFTPSession* self, void*, std::uint32_t status,
                                                            std::uint32_t info, std::uint32_t length) {
    std::uint32_t result = S3RE_CALL_AS(kHandleOnStatusCallback, Win32_CInternetHandle_OnStatusCallback,
                                        FtpStatusCallbackFn)(self, nullptr, status, info, length);
    if (status == kStatusResponseReceived) {
        CFTPSession* const session = self;
        const std::uint32_t received = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(info));
        session->bytesReceived += received;
        result = session->bytesReceived;
    }
    return result;
}

S3RE_HOOK(0x00619560, Win32_CFTPSession_OnStatusCallback, decltype(&Win32_CFTPSession_OnStatusCallback),
          Original_Win32_CFTPSession_OnStatusCallback, Win32_CFTPSession_OnStatusCallback);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests. Each case runs the original (Original_* trampoline) and ours on
// the same random memory: one static buffer (guards, the object, a second
// object, a result object and a text area) is filled the same way before
// each run, so pointer arguments are the same numbers for both. No real
// WinINet call is made: the six entry-point globals of CWininetLoader point
// at recording fakes (or are null: "not loaded"), SetLastError and
// GetLastError are replaced in S3.EXE's import table, and the loader's
// "tried" flag is set so that the CInternetHandle constructor loads
// nothing. The fakes' results come from an Rng seeded the same for both
// runs (failures included, so every ThrowWin32Error path runs;
// InternetGetLastResponseInfoA writes a code and an answer text). A thrown
// game exception is caught with SEH: its type, throw info, code and message
// text are compared, then it is deleted. Also compared: EAX (where it is
// defined), the buffer and the fake calls.
// ---------------------------------------------------------------------------

namespace {

using Any0Fn = std::uint32_t(__fastcall*)(std::uint32_t ecx, std::uint32_t edx);
using Any1Fn = std::uint32_t(__fastcall*)(std::uint32_t ecx, std::uint32_t edx, std::uint32_t a1);
using Any2Fn = std::uint32_t(__fastcall*)(std::uint32_t ecx, std::uint32_t edx, std::uint32_t a1, std::uint32_t a2);
using Any3Fn = std::uint32_t(__fastcall*)(std::uint32_t ecx, std::uint32_t edx, std::uint32_t a1, std::uint32_t a2,
                                          std::uint32_t a3);
using Any5Fn = std::uint32_t(__fastcall*)(std::uint32_t ecx, std::uint32_t edx, std::uint32_t a1, std::uint32_t a2,
                                          std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
using Any6Fn = std::uint32_t(__fastcall*)(std::uint32_t ecx, std::uint32_t edx, std::uint32_t a1, std::uint32_t a2,
                                          std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6);

template <typename Fn>
std::uintptr_t Address(Fn fn) {
    return reinterpret_cast<std::uintptr_t>(fn);
}

// ---------------------------------------------------------------- the buffer

constexpr std::size_t kGuard = 8;
constexpr std::size_t kSelf = kGuard;          // the object (0x14 bytes)
constexpr std::size_t kOther = 0x20;           // a second CInternetHandle
constexpr std::size_t kResult = 0x38;          // FTPConnect's CFTPSession
constexpr std::size_t kText = 0x60;            // texts for the string arguments
constexpr std::size_t kTextSlot = 0x20;
constexpr std::size_t kTexts = 4;
constexpr std::size_t kBytes = kText + kTextSlot * kTexts + kGuard;
alignas(16) std::uint8_t g_buffer[kBytes];

std::uint32_t Ptr(std::size_t offset) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_buffer + offset));
}

// A pointer as logged: its offset in the buffer, the object on the heap,
// or (a local of the caller: different in the two runs) its presence.
void* g_heapObject = nullptr;
std::uint32_t Where(std::uint32_t p) {
    const auto* b = reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(p));
    if (b >= g_buffer && b < g_buffer + kBytes) {
        return 0x10000u + static_cast<std::uint32_t>(b - g_buffer);
    }
    if (g_heapObject != nullptr && b == g_heapObject) {
        return 0x20000u;
    }
    return p != 0 ? 1u : 0u;
}

// ---------------------------------------------------------------- the fakes

struct Fake {
    test::Rng rng{1};
    std::vector<std::string> log;
};
Fake* g_fake = nullptr;

void Log(const char* format, ...) {
    char text[256];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    g_fake->log.emplace_back(text);
}

std::uint32_t __stdcall FakeCloseHandle(std::uint32_t h) {
    Log("Close %08x", h);
    return g_fake->rng.Chance(1, 4) ? 0 : 1 + g_fake->rng.Below(3);
}

std::uint32_t __stdcall FakeSetStatusCallback(std::uint32_t h, std::uint32_t callback) {
    Log("SetStatusCallback %08x %08x", h, callback);
    return g_fake->rng.Chance(1, 4) ? 0xFFFFFFFFu : g_fake->rng.Next32();
}

std::uint32_t __stdcall FakeOpen(std::uint32_t agent, std::uint32_t access, std::uint32_t proxy, std::uint32_t bypass,
                                 std::uint32_t flags) {
    Log("Open %x %08x %x %x %08x", Where(agent), access, Where(proxy), Where(bypass), flags);
    return g_fake->rng.Chance(1, 4) ? 0 : g_fake->rng.Next32() | 1;
}

std::uint32_t __stdcall FakeConnect(std::uint32_t internet, std::uint32_t server, std::uint32_t port,
                                    std::uint32_t user, std::uint32_t password, std::uint32_t service,
                                    std::uint32_t flags, std::uint32_t context) {
    Log("Connect %08x %x %08x %x %x %u %08x %x", internet, Where(server), port, Where(user), Where(password), service,
        flags, Where(context));
    return g_fake->rng.Chance(1, 2) ? 0 : g_fake->rng.Next32() | 1;
}

std::uint32_t __stdcall FakeResponse(std::uint32_t code, std::uint32_t buffer, std::uint32_t length) {
    const std::uint32_t size = length != 0 ? *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(length)) : 0;
    Log("Response %x %x %x size %u", Where(code), Where(buffer), Where(length), size);
    if (g_fake->rng.Chance(1, 4)) {
        return 0;
    }
    if (code != 0) {
        *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(code)) = g_fake->rng.Next32();
    }
    if (buffer != 0 && size != 0) {
        char text[64];
        const int n = g_fake->rng.Chance(1, 5)
                          ? 0
                          : std::snprintf(text, sizeof(text), "550 answer %u", g_fake->rng.Below(100000));
        std::memcpy(reinterpret_cast<char*>(static_cast<std::uintptr_t>(buffer)), n > 0 ? text : "", n + 1);
        *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(length)) = static_cast<std::uint32_t>(n);
    }
    return 1;
}

std::uint32_t __stdcall FakeFtpGetFile(std::uint32_t connection, std::uint32_t remote, std::uint32_t local,
                                       std::uint32_t fail, std::uint32_t attributes, std::uint32_t flags,
                                       std::uint32_t context) {
    Log("FtpGetFile %08x %x %x %08x %08x %08x %x", connection, Where(remote), Where(local), fail, attributes, flags,
        Where(context));
    return g_fake->rng.Chance(1, 2) ? 0 : 1 + g_fake->rng.Below(3);
}

void __stdcall FakeSetLastError(std::uint32_t error) {
    Log("SetLastError %u", error);
}

std::uint32_t __stdcall FakeGetLastError() {
    const std::uint32_t error = g_fake->rng.Chance(1, 2) ? 12003u : g_fake->rng.Below(20);
    Log("GetLastError -> %u", error);
    return error;
}

// The loader's state and entry points, set for a case and restored after.
struct LoaderState {
    std::uint8_t tried, failed;
    void* entries[6];
};

void* const* EntrySlots(std::size_t i) {
    static const std::uintptr_t addresses[6] = {
        g_wininetInternetCloseHandle.address(), g_wininetInternetSetStatusCallback.address(),
        g_wininetInternetOpenA.address(),       g_wininetInternetConnectA.address(),
        g_wininetInternetGetLastResponseInfoA.address(), g_wininetFtpGetFileA.address()};
    return reinterpret_cast<void* const*>(addresses[i]);
}

LoaderState ReadLoader() {
    LoaderState s{g_wininetLoadTried.get(), g_wininetLoadFailed.get(), {}};
    for (std::size_t i = 0; i < 6; ++i) {
        s.entries[i] = *EntrySlots(i);
    }
    return s;
}

void WriteLoader(const LoaderState& s) {
    g_wininetLoadTried.get() = s.tried;
    g_wininetLoadFailed.get() = s.failed;
    for (std::size_t i = 0; i < 6; ++i) {
        *const_cast<void**>(EntrySlots(i)) = s.entries[i];
    }
}

void* const kFakes[6] = {reinterpret_cast<void*>(&FakeCloseHandle), reinterpret_cast<void*>(&FakeSetStatusCallback),
                         reinterpret_cast<void*>(&FakeOpen),        reinterpret_cast<void*>(&FakeConnect),
                         reinterpret_cast<void*>(&FakeResponse),    reinterpret_cast<void*>(&FakeFtpGetFile)};

// ---------------------------------------------------------------- catching

struct Caught {
    bool threw = false;
    std::uint32_t vtable = 0;
    std::uint32_t info = 0;
    std::uint32_t code = 0;
    std::string message;
    std::string location;  // CHResult's location string (+0x1c)
    bool operator==(const Caught& o) const {
        return threw == o.threw && vtable == o.vtable && info == o.info && code == o.code && message == o.message &&
               location == o.location;
    }
};

int CatchFilter(const EXCEPTION_POINTERS* info, Caught* out) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    if (record->ExceptionCode != 0xE06D7363 || record->NumberParameters < 3) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    out->threw = true;
    out->info = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
    void* const object = *reinterpret_cast<void* const*>(record->ExceptionInformation[1]);
    if (object != nullptr) {
        const auto* bytes = static_cast<const std::uint8_t*>(object);
        std::memcpy(&out->vtable, bytes, 4);
        std::memcpy(&out->code, bytes + 0x18, 4);
        const auto* message = reinterpret_cast<const msvc6::String*>(bytes + 8);
        if (message->ptr != nullptr) {
            out->message.assign(message->ptr, message->len);
        }
        const auto* location = reinterpret_cast<const msvc6::String*>(bytes + 0x1c);
        if (location->ptr != nullptr) {
            out->location.assign(location->ptr, location->len);
        }
    }
    msvc6::DeleteCaughtException(object);
    return EXCEPTION_EXECUTE_HANDLER;
}

// ---------------------------------------------------------------- one case

constexpr std::uint32_t kOps = 19;
constexpr std::uint32_t kOpHandleScalarDtor = 7;
constexpr std::uint32_t kOpConnectionScalarDtor = 14;
constexpr std::uint32_t kOpAssign = 10;

struct Args {
    std::uint32_t op;
    std::uint32_t a[8];
    bool heap;     // the object is a heap block (the deleting destructors with bit 0)
    bool selfArg;  // operator= with itself
};

struct Outcome {
    std::uint32_t eax = 0;
    bool eaxIsSelf = false;
    Caught caught;
    std::vector<std::string> log;
    std::uint8_t bytes[kBytes];
};

std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, const Args& c) {
    const std::uint32_t* a = c.a;
    switch (c.op) {
        case 0: return reinterpret_cast<Any0Fn>(fn)(a[0], a[1]);
        case 1: return reinterpret_cast<Any0Fn>(fn)(a[0], 0x618a30);
        case 2: return reinterpret_cast<Any3Fn>(fn)(Ptr(kText), a[1], Ptr(kText + kTextSlot), a[3], a[4]);
        case 3: return reinterpret_cast<Any6Fn>(fn)(a[0], Ptr(kText), a[2], Ptr(kText + kTextSlot),
                                                    Ptr(kText + 2 * kTextSlot), a[5], a[6], self);
        case 4: return reinterpret_cast<Any1Fn>(fn)(Ptr(kOther), Ptr(kText + 3 * kTextSlot), Ptr(kOther + 4));
        case 5: return reinterpret_cast<Any5Fn>(fn)(a[0], Ptr(kText), Ptr(kText + kTextSlot), a[3], a[4], a[5], self);
        case 6: return reinterpret_cast<Any2Fn>(fn)(self, 0, a[0], a[1]);
        case 7:
        case 14: return reinterpret_cast<Any1Fn>(fn)(self, 0, a[0]);
        case 8:
        case 9:
        case 13: return reinterpret_cast<Any0Fn>(fn)(self, 0);
        case 10: return reinterpret_cast<Any1Fn>(fn)(self, 0, c.selfArg ? self : Ptr(kOther));
        case 11: return reinterpret_cast<Any2Fn>(fn)(self, 0, a[0], a[1]);
        case 12: return reinterpret_cast<Any3Fn>(fn)(self, 0, a[0], a[1], a[2]);
        case 15: return reinterpret_cast<Any5Fn>(fn)(self, 0, Ptr(kText), a[1], Ptr(kText + kTextSlot), 0, a[4]);
        case 16: return reinterpret_cast<Any6Fn>(fn)(self, 0, Ptr(kResult), Ptr(kText), a[2], Ptr(kText + kTextSlot),
                                                     a[4] != 0 ? Ptr(kText + 2 * kTextSlot) : 0, a[5]);
        case 17: return reinterpret_cast<Any1Fn>(fn)(self, 0, a[0]);
        default: return reinterpret_cast<Any5Fn>(fn)(self, 0, Ptr(kText), Ptr(kText + kTextSlot), a[2], a[3], a[4]);
    }
}

// The call under SEH (in a function of its own: no objects to unwind).
std::uint32_t Guarded(std::uintptr_t fn, std::uint32_t self, const Args& args, Caught* caught) {
    std::uint32_t eax = 0;
    __try {
        eax = Call(fn, self, args);
    } __except (CatchFilter(GetExceptionInformation(), caught)) {
    }
    return eax;
}

Outcome RunOne(std::uintptr_t fn, const std::uint8_t* initial, std::uint64_t seed, const Args& args,
               const LoaderState& loader) {
    Outcome out;
    std::memcpy(g_buffer, initial, kBytes);
    Fake fake;
    fake.rng = test::Rng(seed);
    g_fake = &fake;
    WriteLoader(loader);
    std::uint32_t self = Ptr(kSelf);
    if (args.heap) {
        g_heapObject = msvc6::GameOperatorNew(0x14);
        std::memcpy(g_heapObject, g_buffer + kSelf, 0x14);
        self = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_heapObject));
    }
    out.eax = Guarded(fn, self, args, &out.caught);
    out.eaxIsSelf = out.eax == self;
    if (args.heap) {
        if ((args.a[0] & 1) == 0 || out.caught.threw) {
            msvc6::GameOperatorDelete(g_heapObject);
        }
        g_heapObject = nullptr;
    }
    std::memcpy(out.bytes, g_buffer, kBytes);
    out.log = std::move(fake.log);
    g_fake = nullptr;
    return out;
}

// EAX that callers read (or that is fixed): not Close's / Destroy's
// without an owned handle (the original's leftovers), not the deleting
// destructors' on the heap (compared as "this").
bool EaxCompared(const Args& args) {
    return args.op != 8 && args.op != 9 && !args.heap;
}

// Throws seen by Compare: without and with a server answer in the message.
int g_throws[2] = {};

// Built in a function: the trampolines are set when the hooks are installed.
std::array<std::uintptr_t, kOps> Originals() {
    return {Address(Original_Win32_CWininetLoader_InternetCloseHandle),
            Address(Original_Win32_CWininetLoader_InternetSetStatusCallback),
            Address(Original_Win32_CWininetLoader_InternetOpenA),
            Address(Original_Win32_CWininetLoader_InternetConnectA),
            Address(Original_Win32_CWininetLoader_InternetGetLastResponseInfoA),
            Address(Original_Win32_CWininetLoader_FtpGetFileA),
            Address(Original_Win32_CInternetHandle_Construct),
            Address(Original_Win32_CInternetHandle_ScalarDeletingDestructor),
            Address(Original_Win32_CInternetHandle_Destroy),
            Address(Original_Win32_CInternetHandle_Close),
            Address(Original_Win32_CInternetHandle_Assign),
            Address(Original_Win32_CInternetHandle_Attach),
            Address(Original_Win32_CInternetHandle_OnStatusCallback),
            Address(Original_Win32_CInternetConnection_Construct),
            Address(Original_Win32_CInternetConnection_ScalarDeletingDestructor),
            Address(Original_Win32_CInternetConnection_Open),
            Address(Original_Win32_CInternetConnection_FTPConnect),
            Address(Original_Win32_CFTPSession_Construct),
            Address(Original_Win32_CFTPSession_GetFile)};
}

int Compare(test::Context& ctx, const std::uintptr_t (&candidates)[kOps], int cases) {
    const auto originals = Originals();
    const LoaderState saved = ReadLoader();
    SetLastErrorImport fakeSet = &FakeSetLastError;
    GetLastErrorImport fakeGet = &FakeGetLastError;
    test::PatchBytes(g_importSetLastError.address(), &fakeSet, 4);
    test::PatchBytes(g_importGetLastError.address(), &fakeGet, 4);
    int failures = 0;
    std::uint8_t initial[kBytes];
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        Args args{};
        args.op = rng.Below(kOps);
        for (std::uint32_t& v : args.a) {
            v = rng.Chance(1, 3) ? rng.Below(4) : rng.Next32();
        }
        args.selfArg = args.op == kOpAssign && rng.Chance(1, 4);
        args.heap = (args.op == kOpHandleScalarDtor || args.op == kOpConnectionScalarDtor) && rng.Chance(1, 2);
        if ((args.op == kOpHandleScalarDtor || args.op == kOpConnectionScalarDtor) && !args.heap) {
            args.a[0] &= ~1u;  // not on the static buffer
        }
        rng.Fill(initial, kBytes);
        // The object: a handle mostly set, owns 0/1/other, the vtable random.
        if (rng.Chance(1, 4)) {
            std::memset(initial + kSelf + 4, 0, 4);
        }
        initial[kSelf + 8] = static_cast<std::uint8_t>(rng.Chance(1, 3) ? 0 : rng.Chance(1, 2) ? 1 : rng.Next32());
        for (std::size_t t = 0; t < kTexts; ++t) {
            initial[kText + t * kTextSlot + rng.Below(kTextSlot)] = 0;
            initial[kText + t * kTextSlot + kTextSlot - 1] = 0;
        }
        LoaderState loader{1, static_cast<std::uint8_t>(rng.Below(2)), {}};
        for (std::size_t e = 0; e < 6; ++e) {
            loader.entries[e] = rng.Chance(1, 6) ? nullptr : kFakes[e];
        }
        const std::uint64_t seed = rng.Next64();
        const std::uintptr_t original = originals[args.op];
        const std::uintptr_t candidate = candidates[args.op] != 0 ? candidates[args.op] : original;
        const Outcome expected = RunOne(original, initial, seed, args, loader);
        const Outcome actual = RunOne(candidate, initial, seed, args, loader);
        if (expected.caught.threw) {
            ++g_throws[expected.caught.location.find("550 answer") == std::string::npos ? 0 : 1];
        }
        const bool eaxOk = EaxCompared(args) ? expected.eax == actual.eax : expected.eaxIsSelf == actual.eaxIsSelf;
        if (!S3RE_EXPECT(eaxOk) || !S3RE_EXPECT(expected.caught == actual.caught) ||
            !S3RE_EXPECT(expected.log == actual.log) ||
            !S3RE_EXPECT(std::memcmp(expected.bytes, actual.bytes, kBytes) == 0)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d op %u (eax %08x / %08x)", i, args.op, expected.eax, actual.eax);
            for (const std::string& line : expected.log) {
                ctx.Fail(__FILE__, __LINE__, "    original: %s", line.c_str());
            }
            for (const std::string& line : actual.log) {
                ctx.Fail(__FILE__, __LINE__, "    ours:     %s", line.c_str());
            }
            ++failures;
        }
    }
    test::UnpatchBytes(g_importGetLastError.address());
    test::UnpatchBytes(g_importSetLastError.address());
    WriteLoader(saved);
    return failures;
}

const std::uintptr_t kOurs[kOps] = {Address(&Win32_CWininetLoader_InternetCloseHandle),
                                    Address(&Win32_CWininetLoader_InternetSetStatusCallback),
                                    Address(&Win32_CWininetLoader_InternetOpenA),
                                    Address(&Win32_CWininetLoader_InternetConnectA),
                                    Address(&Win32_CWininetLoader_InternetGetLastResponseInfoA),
                                    Address(&Win32_CWininetLoader_FtpGetFileA),
                                    Address(&Win32_CInternetHandle_Construct),
                                    Address(&Win32_CInternetHandle_ScalarDeletingDestructor),
                                    Address(&Win32_CInternetHandle_Destroy),
                                    Address(&Win32_CInternetHandle_Close),
                                    Address(&Win32_CInternetHandle_Assign),
                                    Address(&Win32_CInternetHandle_Attach),
                                    Address(&Win32_CInternetHandle_OnStatusCallback),
                                    Address(&Win32_CInternetConnection_Construct),
                                    Address(&Win32_CInternetConnection_ScalarDeletingDestructor),
                                    Address(&Win32_CInternetConnection_Open),
                                    Address(&Win32_CInternetConnection_FTPConnect),
                                    Address(&Win32_CFTPSession_Construct),
                                    Address(&Win32_CFTPSession_GetFile)};

// Wrong: Close leaves the handle when it doesn't own it; Attach doesn't
// check the old callback; OnStatusCallback keeps the info pointer.
std::uint32_t __fastcall WrongClose(s3re::game::framework::CInternetHandle* self, void* edx) {
    if (AsHandle(self)->owns == 0) {
        return 0;
    }
    return Win32_CInternetHandle_Close(self, edx);
}

std::uint32_t __fastcall WrongAttach(void* self, void*, void* handle, std::uint32_t owns) {
    CInternetHandle* const object = AsHandle(self);
    object->owns = static_cast<std::uint8_t>(owns);
    object->handle = handle;
    return Code<SetStatusCallbackFn>(kSetStatusCallback)(handle, kStatusCallbackThunk);
}

std::uint32_t __fastcall WrongOnStatus(void* self, void*, std::uint32_t, std::uint32_t info, std::uint32_t) {
    AsHandle(self)->lastStatus = info;
    return info;
}

}  // namespace

// The status-callback thunk (b2-part2): the context is a 0x10-byte object
// with either the real CInternetHandle vtable (slot 1 OnStatusCallback
// stores the status at +0xc) or a fake one whose slot 1 records ECX and
// its arguments and returns a random value. Compared: EAX, the object and
// the recorded calls.
namespace {

struct ThunkCall {
    std::uint32_t self, status, info, length;
    bool operator==(const ThunkCall&) const = default;
};
std::vector<ThunkCall>* g_thunkCalls = nullptr;
std::uint32_t g_thunkResult = 0;

std::uint32_t __fastcall RecordingOnStatus(void* self, void*, std::uint32_t status, std::uint32_t info,
                                           std::uint32_t length) {
    g_thunkCalls->push_back({reinterpret_cast<std::uint32_t>(self), status, info, length});
    return g_thunkResult;
}

const std::uintptr_t kRecordingVtable[2] = {0, reinterpret_cast<std::uintptr_t>(&RecordingOnStatus)};

bool CompareThunk(test::Context& ctx, StatusThunkFn ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        alignas(4) std::uint8_t initial[0x10];
        rng.Fill(initial, sizeof(initial));
        const std::uintptr_t vtable = rng.Chance(1, 2) ? game::vtables::kCInternetHandle
                                                        : reinterpret_cast<std::uintptr_t>(kRecordingVtable);
        std::memcpy(initial, &vtable, 4);
        const std::uint32_t args[4] = {rng.Next32(), rng.Next32(), rng.Next32(), rng.Next32()};
        g_thunkResult = rng.Next32();
        alignas(4) std::uint8_t a[0x10];
        alignas(4) std::uint8_t b[0x10];
        std::vector<ThunkCall> callsA;
        std::vector<ThunkCall> callsB;
        // Both on the same object (the recorded ECX is its address).
        alignas(4) static std::uint8_t object[0x10];
        std::memcpy(object, initial, sizeof(object));
        g_thunkCalls = &callsA;
        const std::uint32_t eaxA = Original_Win32_CInternetHandle_StatusCallbackThunk(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(args[0])), object, args[1], args[2], args[3]);
        std::memcpy(a, object, sizeof(a));
        std::memcpy(object, initial, sizeof(object));
        g_thunkCalls = &callsB;
        const std::uint32_t eaxB =
            ours(reinterpret_cast<void*>(static_cast<std::uintptr_t>(args[0])), object, args[1], args[2], args[3]);
        std::memcpy(b, object, sizeof(b));
        g_thunkCalls = nullptr;
        if (!S3RE_EXPECT_EQ(eaxA, eaxB) || !S3RE_EXPECT_MEM_EQ(a, b, sizeof(a)) || !S3RE_EXPECT(callsA == callsB)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return false;
        }
    }
    return true;
}

// Wrong: passes info and length swapped.
std::uint32_t __stdcall WrongThunk(void* handle, void* context, std::uint32_t status, std::uint32_t info,
                                   std::uint32_t length) {
    return Win32_CInternetHandle_StatusCallbackThunk(handle, context, status, length, info);
}

}  // namespace

S3RE_TEST(Win32InternetStatusThunk_MatchOriginal) {
    CompareThunk(ctx, &Win32_CInternetHandle_StatusCallbackThunk, 2000);
}

S3RE_TEST(Win32InternetStatusThunk_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareThunk(probe, &WrongThunk, 200);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(Win32Internet_MatchOriginal) {
    g_throws[0] = g_throws[1] = 0;
    Compare(ctx, kOurs, 6000);
    // Both kinds of ThrowWin32Error ran (the inputs reach every path).
    S3RE_EXPECT(g_throws[0] > 0);
    S3RE_EXPECT(g_throws[1] > 0);
}

S3RE_TEST(Win32Internet_ComparisonDetectsWrongImplementation) {
    std::uintptr_t wrong[kOps] = {};
    wrong[9] = Address(&WrongClose);
    wrong[11] = Address(&WrongAttach);
    wrong[12] = Address(&WrongOnStatus);
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, wrong, 3000) > 0);
}

// CFTPSession::OnStatusCallback 0x619560: the same 0x14-byte session and
// received-count word for both, random statuses (half of them 0x29).
namespace {

int CompareFtpStatus(test::Context& ctx, FtpStatusCallbackFn ours, int cases) {
    std::uint32_t seed = 0x5f7a19u;
    auto next = [&seed] {
        seed = seed * 1103515245u + 12345u;
        return seed;
    };
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        std::uint8_t initial[0x18];
        for (auto& byte : initial) byte = static_cast<std::uint8_t>(next() >> 16);
        std::uint32_t receivedInit = next();
        const std::uint32_t status = (next() & 1) ? kStatusResponseReceived : (next() >> 24);
        const std::uint32_t length = next();
        alignas(4) static std::uint8_t object[0x18];
        static std::uint32_t received;
        std::uint8_t a[0x18], b[0x18];
        std::memcpy(object, initial, sizeof(object));
        received = receivedInit;
        const std::uint32_t info = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&received));
        const std::uint32_t eaxA = Original_Win32_CFTPSession_OnStatusCallback(test::AnyPointer(object), nullptr, status, info, length);
        std::memcpy(a, object, sizeof(a));
        const std::uint32_t receivedA = received;
        std::memcpy(object, initial, sizeof(object));
        received = receivedInit;
        const std::uint32_t eaxB = ours(test::AnyPointer(object), nullptr, status, info, length);
        std::memcpy(b, object, sizeof(b));
        if (!S3RE_EXPECT_EQ(eaxA, eaxB) || !S3RE_EXPECT_MEM_EQ(a, b, sizeof(a)) ||
            !S3RE_EXPECT_EQ(receivedA, received)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            ++failures;
            if (failures > 5) break;
        }
    }
    return failures;
}

// Wrong: counts every status, not only RESPONSE_RECEIVED.
std::uint32_t __fastcall WrongFtpStatus(s3re::game::framework::CInternetHandle* self, void*, std::uint32_t status, std::uint32_t info,
                                        std::uint32_t length) {
    Win32_CInternetHandle_OnStatusCallback(self, nullptr, status, info, length);
    CFTPSession* const session = reinterpret_cast<CFTPSession*>(self);
    session->bytesReceived += *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(info));
    return session->bytesReceived;
}

}  // namespace

S3RE_TEST(Win32FtpSessionOnStatusCallback_MatchOriginal) {
    CompareFtpStatus(ctx, &Win32_CFTPSession_OnStatusCallback, 2000);
}

S3RE_TEST(Win32FtpSessionOnStatusCallback_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareFtpStatus(probe, test::AnyFunction(&WrongFtpStatus), 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
