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

#include "game/framework/win32_api_idioms.h"
#include "game/framework/win32_internet_layout.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "system/exceptions.h"
#include "system/program.h"
#include "game/call.h"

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
std::uint32_t __fastcall Win32_CWininetLoader_InternetGetLastResponseInfoA(std::uint32_t* error, char* buffer,
                                                                           std::uint32_t* length);  // below
framework::CWininetLoader* __fastcall Win32_CWininetLoader_Construct(framework::CWininetLoader* self, void*);             // framework/win32_wininet_loader.cpp
void __fastcall Win32_CInternetHandle_Destroy(s3re::game::framework::CInternetHandle* self, void*);      // framework/win32_internet.cpp
std::uint32_t __fastcall Win32_CInternetHandle_Close(s3re::game::framework::CInternetHandle* self, void*);        // framework/win32_internet.cpp
framework::CFTPSession* __fastcall Win32_CFTPSession_Construct(s3re::game::framework::CFTPSession* self, void*, void* handle);  // framework/win32_internet.cpp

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
constexpr std::uintptr_t kHandleDestroyThunk = 0x00464de0;  // jmp ~CInternetHandle
S3RE_CODE_CONSTANT std::uintptr_t kStatusCallbackThunk = S3RE_CODE(0x00618a30, Win32_CInternetHandle_StatusCallbackThunk);  // the INTERNET_STATUS_CALLBACK (stdcall, 5 arguments)
constexpr std::uint32_t kStatusResponseReceived = 0x29;  // INTERNET_STATUS_RESPONSE_RECEIVED (41)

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

using MemberFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using SetStatusCallbackFn = std::uint32_t(__fastcall*)(void* handle, std::uintptr_t callback);

// The loader wrappers' "not loaded" result.
std::uint32_t NotLoaded() {
    SetLastSystemError(kErrorModNotFound);
    return 0;
}

// The location is destroyed while the exception unwinds (its EH state in
// the original, b2-part4).
void Throw(const char* expression, std::uint32_t line, std::uint32_t error, const String* location) {
    framework::DestroyedOnUnwind(const_cast<String*>(location), [&] {
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
            expression, texts::kInternetFile.c_str(), line, error, location);
    });
}

// A failed check: ThrowWin32Error(expression, line, GetLastError(), "").
void ThrowLastError(const char* expression, std::uint32_t line) {
    String location;
    framework::MakeEmpty(&location, 0);
    framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(), 0);
    const std::uint32_t error = LastSystemError();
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
    if (S3RE_CALL(kLastResponseInfo, Win32_CWininetLoader_InternetGetLastResponseInfoA)(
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
    const auto entry = framework::ProcedureAs<std::uint32_t(__stdcall*)(void*)>(g_wininetInternetCloseHandle.get());
    return entry != nullptr ? entry(handle) : NotLoaded();
}

// Purpose: installs a handle's status callback through the loaded wininet.dll.
std::uint32_t __fastcall Win32_CWininetLoader_InternetSetStatusCallback(void* handle, std::uintptr_t callback) {
    const auto entry = framework::ProcedureAs<std::uint32_t(__stdcall*)(void*, std::uintptr_t)>(
        g_wininetInternetSetStatusCallback.get());
    return entry != nullptr ? entry(handle, callback) : NotLoaded();
}

// Purpose: opens a WinINet session through the loaded wininet.dll.
void* __fastcall Win32_CWininetLoader_InternetOpenA(const char* agent, std::uint32_t accessType, const char* proxy,
                                                   const char* proxyBypass, std::uint32_t flags) {
    using Entry = void*(__stdcall*)(const char*, std::uint32_t, const char*, const char*, std::uint32_t);
    const auto entry = framework::ProcedureAs<Entry>(g_wininetInternetOpenA.get());
    if (entry == nullptr) {
        NotLoaded();
        return nullptr;
    }
    return entry(agent, accessType, proxy, proxyBypass, flags);
}

// Purpose: connects to a server (the lobby's FTP server) through the
// loaded wininet.dll.
void* __fastcall Win32_CWininetLoader_InternetConnectA(void* internet, const char* server, std::uint32_t port,
                                                      const char* user, const char* password, std::uint32_t service,
                                                      std::uint32_t flags, void* context) {
    using Entry = void*(__stdcall*)(void*, const char*, std::uint32_t, const char*, const char*, std::uint32_t,
                                    std::uint32_t, void*);
    const auto entry = framework::ProcedureAs<Entry>(g_wininetInternetConnectA.get());
    if (entry == nullptr) {
        NotLoaded();
        return nullptr;
    }
    return entry(internet, server, port, user, password, service, flags, context);
}

// Purpose: reads the server's last answer through the loaded wininet.dll.
std::uint32_t __fastcall Win32_CWininetLoader_InternetGetLastResponseInfoA(std::uint32_t* error, char* buffer,
                                                                           std::uint32_t* length) {
    using Entry = std::uint32_t(__stdcall*)(std::uint32_t*, char*, std::uint32_t*);
    const auto entry = framework::ProcedureAs<Entry>(g_wininetInternetGetLastResponseInfoA.get());
    return entry != nullptr ? entry(error, buffer, length) : NotLoaded();
}

// Purpose: downloads a file over FTP through the loaded wininet.dll.
std::uint32_t __fastcall Win32_CWininetLoader_FtpGetFileA(void* connection, const char* remote, const char* local,
                                                          std::uint32_t failIfExists, std::uint32_t attributes,
                                                          std::uint32_t flags, void* context) {
    using Entry = std::uint32_t(__stdcall*)(void*, const char*, const char*, std::uint32_t, std::uint32_t,
                                            std::uint32_t, void*);
    const auto entry = framework::ProcedureAs<Entry>(g_wininetFtpGetFileA.get());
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
framework::CInternetHandle* __fastcall Win32_CInternetHandle_Construct(s3re::game::framework::CInternetHandle* self, void*, void* handle, std::uint32_t owns) {
    return ::new (self) CInternetHandle(handle, owns);
}

framework::CInternetHandle::CInternetHandle(void* internet, std::uint32_t ownsIt) {
    S3RE_ORIGINAL_VTABLE(this, kCInternetHandle);
    S3RE_CALL(kLoaderConstruct, Win32_CWininetLoader_Construct)(&static_cast<CWininetLoader&>(*this), nullptr);  // the empty base at +4
    handle = internet;
    owns = static_cast<std::uint8_t>(ownsIt);
}

// Purpose: destroys an Internet handle object and frees it when asked.
framework::CInternetHandle* __fastcall Win32_CInternetHandle_ScalarDeletingDestructor(s3re::game::framework::CInternetHandle* self, void*, std::uint32_t flags) {
    static_cast<framework::CInternetHandle*>(self)->Destroy();
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: closes the handle when the object goes away.
void __fastcall Win32_CInternetHandle_Destroy(s3re::game::framework::CInternetHandle* self, void*) {
    self->CInternetHandle::~CInternetHandle();
}

framework::CInternetHandle::~CInternetHandle() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCInternetHandle);
    if (handle != nullptr) {
        Close();
    }
}

// Purpose: closes the WinINet handle if this object owns it, and forgets it.
std::uint32_t __fastcall Win32_CInternetHandle_Close(s3re::game::framework::CInternetHandle* self, void*) {
    CInternetHandle* const object = self;
    std::uint32_t result = 0;
    if (object->owns != 0) {
        result = S3RE_CALL(kCloseHandle, Win32_CWininetLoader_InternetCloseHandle)(object->handle);
        if (result == 0) {
            ThrowLastError(texts::kVerifyResult.c_str(), kLineClose);
        }
    }
    object->owns = 0;
    object->handle = nullptr;
    return result;
}

// Purpose: hands a handle (and its ownership) over from another object.
framework::CInternetHandle* __fastcall Win32_CInternetHandle_Assign(s3re::game::framework::CInternetHandle* self, void*, CInternetHandle* other) {
    if (other != self) {
        CInternetHandle* const target = self;
        CInternetHandle* const source = other;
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
    const std::uint32_t old = S3RE_CALL(kSetStatusCallback, Win32_CWininetLoader_InternetSetStatusCallback)(handle, kStatusCallbackThunk);
    if (old == kInvalidStatusCallback) {
        ThrowLastError(texts::kOldCallbackValid.c_str(), kLineAttach);
    }
    return old;
}

// Purpose: remembers the last status WinINet reported for the handle.
std::uint32_t __fastcall Win32_CInternetHandle_OnStatusCallback(s3re::game::framework::CInternetHandle* self, void*, std::uint32_t status,
                                                                const void*, std::uint32_t) {
    self->lastStatus = status;
    return status;
}

using StatusCallbackFn = std::uint32_t(__fastcall*)(s3re::game::framework::CInternetHandle* self, void* edx, std::uint32_t status, const void* info,
                                                    std::uint32_t length);

S3RE_HOOK(0x00618510, Win32_CInternetHandle_Construct, decltype(&Win32_CInternetHandle_Construct), Original_Win32_CInternetHandle_Construct,
          Win32_CInternetHandle_Construct);
S3RE_HOOK(0x00618540, Win32_CInternetHandle_ScalarDeletingDestructor, decltype(&Win32_CInternetHandle_ScalarDeletingDestructor),
          Original_Win32_CInternetHandle_ScalarDeletingDestructor, Win32_CInternetHandle_ScalarDeletingDestructor);
S3RE_HOOK(0x00618560, Win32_CInternetHandle_Destroy,decltype(&Win32_CInternetHandle_Destroy), Original_Win32_CInternetHandle_Destroy,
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
                                                                  const void* info, std::uint32_t length) {
    return static_cast<CInternetHandle*>(context)->OnStatusCallback(status, info, length);
}

using StatusThunkFn = decltype(&Win32_CInternetHandle_StatusCallbackThunk);
S3RE_HOOK(0x00618a30, Win32_CInternetHandle_StatusCallbackThunk, StatusThunkFn,
          Original_Win32_CInternetHandle_StatusCallbackThunk, Win32_CInternetHandle_StatusCallbackThunk);

// ---------------------------------------------------------------------------
// Win32::CInternetConnection and Win32::CFTPSession
// ---------------------------------------------------------------------------

// Purpose: makes an (unopened) WinINet session object.
framework::CInternetHandle* __fastcall Win32_CInternetConnection_Construct(s3re::game::framework::CInternetHandle* self, void*) {
    return ::new (self) framework::CInternetConnection();
}

framework::CInternetConnection::CInternetConnection() : CInternetHandle(nullptr, 1) {
    S3RE_ORIGINAL_VTABLE(this, kCInternetConnection);
}

// Purpose: destroys a session or FTP connection object and frees it when
// asked.
framework::CInternetHandle* __fastcall Win32_CInternetConnection_ScalarDeletingDestructor(s3re::game::framework::CInternetHandle* self, void*, std::uint32_t flags) {
    S3RE_CALL(kHandleDestroyThunk, Win32_CInternetHandle_Destroy)(self, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: opens the WinINet session (InternetOpenA) the FTP download uses.
std::uint32_t __fastcall Win32_CInternetConnection_Open(s3re::game::framework::CInternetHandle* self, void*, const char* agent,
                                                        std::uint32_t accessType, const char* proxy,
                                                        const char* proxyBypass, std::uint32_t flags) {
    void* const handle =
        S3RE_CALL(kOpen, Win32_CWininetLoader_InternetOpenA)(agent, accessType, proxy, proxyBypass, flags);
    if (handle == nullptr) {
        ThrowLastError(texts::kVerifyNotNull.c_str(), kLineOpen);
    }
    return self->Attach(handle, 1);
}

// Purpose: connects the session to an FTP server and returns the
// connection; a refused connection becomes an exception with the server's
// answer.
framework::CFTPSession* __fastcall Win32_CInternetConnection_FTPConnect(s3re::game::framework::CInternetHandle* self, void*, s3re::game::framework::CFTPSession* result, const char* server,
                                                      std::uint32_t port, const char* user, const char* password,
                                                      std::uint32_t flags) {
    void* const connection = S3RE_CALL(kConnect, Win32_CWininetLoader_InternetConnectA)(
        self->handle, server, port, user, password, kServiceFtp, flags, self);
    if (connection == nullptr) {
        if (LastSystemError() == kErrorInternetExtendedError) {
            ThrowServerAnswer(texts::kVerifyRetval.c_str(), kLineConnectAnswer, texts::kFtpConnectWhere.c_str(),
                              kLineConnectServer, true);
        }
        ThrowLastError(texts::kVerifyNotNull.c_str(), kLineConnect);
    }
    result->Construct(connection);
    return result;
}

// Purpose: makes the object of one FTP connection (the handle is not owned).
framework::CFTPSession* __fastcall Win32_CFTPSession_Construct(s3re::game::framework::CFTPSession* self, void*, void* handle) {
    return ::new (self) CFTPSession(handle);
}

framework::CFTPSession::CFTPSession(void* internet) : CInternetHandle(internet, 0), bytesReceived(0) {
    S3RE_ORIGINAL_VTABLE(this, kCFTPSession);
}

// Purpose: downloads one file from the FTP server; a failure becomes an
// exception with the server's answer.
std::uint32_t __fastcall Win32_CFTPSession_GetFile(s3re::game::framework::CFTPSession* self, void*, const char* remote, const char* local,
                                                   std::uint32_t failIfExists, std::uint32_t attributes,
                                                   std::uint32_t flags) {
    CFTPSession* const session = self;
    session->bytesReceived = 0;
    const std::uint32_t result = S3RE_CALL(kFtpGetFile, Win32_CWininetLoader_FtpGetFileA)(
        session->handle, remote, local, failIfExists, attributes, flags, self);
    if (result == 0) {
        if (LastSystemError() == kErrorInternetExtendedError) {
            ThrowServerAnswer(texts::kResultExpression.c_str(), kLineGetFileAnswer, texts::kGetFileWhere.c_str(),
                              kLineGetFileServer, false);
        } else {
            ThrowLastError(texts::kVerifyResult.c_str(), kLineGetFile);
        }
    }
    return result;
}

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

using FtpStatusCallbackFn = std::uint32_t(__fastcall*)(s3re::game::framework::CFTPSession* self, void* edx, std::uint32_t status, const void* info,
                                                       std::uint32_t length);

// Purpose: the FTP session's status callback: besides remembering the
// status, counts the bytes received so far (the download progress the
// lobby's FTP thread shows, probably).
std::uint32_t __fastcall Win32_CFTPSession_OnStatusCallback(s3re::game::framework::CFTPSession* self, void*, std::uint32_t status,
                                                            const void* info, std::uint32_t length) {
    std::uint32_t result = self->CInternetHandle::OnStatusCallback(status, info, length);
    if (status == kStatusResponseReceived) {
        self->bytesReceived += *static_cast<const std::uint32_t*>(info);
        result = self->bytesReceived;
    }
    return result;
}

S3RE_HOOK(0x00619560, Win32_CFTPSession_OnStatusCallback, decltype(&Win32_CFTPSession_OnStatusCallback),
          Original_Win32_CFTPSession_OnStatusCallback, Win32_CFTPSession_OnStatusCallback);

}  // namespace s3re::game
