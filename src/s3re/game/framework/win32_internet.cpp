// The framework's wrappers of WinINet (Win32\Internet.cpp): a handle, the opened internet, an FTP session. The lobby's
// FTP thread downloads updates with them. Every function is called through the pointers that win32_wininet_loader.cpp
// loaded.

#include "game/framework/win32_internet.h"
#include "game/framework/win32_throwers.h"
#include "game/framework/win32_wininet_loader.h"
#include "game/framework/win32_api_idioms.h"
#include "game/framework/win32_internet_layout.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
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

namespace s3re::game {

std::uint32_t Win32_CInternetHandle_StatusCallbackThunk(void*, void* context, std::uint32_t status, const void* info,
                                                        std::uint32_t length);

std::uint32_t Win32_CWininetLoader_InternetGetLastResponseInfoA(std::uint32_t* error, char* buffer,
                                                                std::uint32_t* length);  // below

namespace framework {}  // namespace framework

namespace {

using framework::CFTPSession;
using framework::CInternetHandle;

constexpr std::uint32_t kStatusResponseReceived = 0x29;  // INTERNET_STATUS_RESPONSE_RECEIVED (41)

constexpr std::uint32_t kErrorModNotFound = 126;               // ERROR_MOD_NOT_FOUND
constexpr std::uint32_t kErrorInternetExtendedError = 12003;   // ERROR_INTERNET_EXTENDED_ERROR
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

// What the wrappers return when wininet.dll is not loaded.
std::uint32_t NotLoaded() {
    SetLastSystemError(kErrorModNotFound);
    return 0;
}

void Throw(const char* expression, std::uint32_t line, std::uint32_t error, const std::string* location) {
    Win32_ThrowWin32Error(expression, texts::kInternetFile.c_str(), line, error, location);
}

// A failed check: throws the system's last error.
void ThrowLastError(const char* expression, std::uint32_t line) {
    std::string location = texts::kEmpty.c_str();
    const std::uint32_t error = LastSystemError();
    Throw(expression, line, error, &location);
}

void AssignAnswer(std::string* location, const char* text) {
    std::string fromText = text;
    *location = fromText;
}

// The failure of a connection or download when the server answered: its answer becomes the exception's code
// (FTPConnect) and text. `answerCode` null: the code is ERROR_INTERNET_EXTENDED_ERROR (GetFile).
void ThrowServerAnswer(const char* infoExpression, std::uint32_t infoLine, const char* where, std::uint32_t line,
                       bool answerCode) {
    std::uint32_t code = 0;  // uninitialized in the original; written by the call before any use
    std::uint32_t length = kAnswerSize;
    char answer[kAnswerSize];
    if (Win32_CWininetLoader_InternetGetLastResponseInfoA(&code, answer, &length) == 0) {
        ThrowLastError(infoExpression, infoLine);
        return;  // not reached
    }
    std::string location;
    AssignAnswer(&location, answer);
    Throw(where, line, answerCode ? code : kErrorInternetExtendedError, &location);
}

}  // namespace

// --- The calls through the loaded wininet.dll

// Closes a WinINet handle through the loaded wininet.dll.
std::uint32_t Win32_CWininetLoader_InternetCloseHandle(void* handle) {
    const auto entry = framework::ProcedureAs<std::uint32_t (*)(void*)>(g_wininetInternetCloseHandle.get());
    return entry != nullptr ? entry(handle) : NotLoaded();
}

// Installs a handle's status callback through the loaded wininet.dll.
std::uint32_t Win32_CWininetLoader_InternetSetStatusCallback(void* handle, std::uintptr_t callback) {
    const auto entry =
        framework::ProcedureAs<std::uint32_t (*)(void*, std::uintptr_t)>(g_wininetInternetSetStatusCallback.get());
    return entry != nullptr ? entry(handle, callback) : NotLoaded();
}

// Opens a WinINet session through the loaded wininet.dll.
void* Win32_CWininetLoader_InternetOpenA(const char* agent, std::uint32_t accessType, const char* proxy,
                                         const char* proxyBypass, std::uint32_t flags) {
    using Entry = void* (*)(const char*, std::uint32_t, const char*, const char*, std::uint32_t);
    const auto entry = framework::ProcedureAs<Entry>(g_wininetInternetOpenA.get());
    if (entry == nullptr) {
        NotLoaded();
        return nullptr;
    }
    return entry(agent, accessType, proxy, proxyBypass, flags);
}

// Connects to a server (the lobby's FTP server) through the loaded wininet.dll.
void* Win32_CWininetLoader_InternetConnectA(void* internet, const char* server, std::uint32_t port, const char* user,
                                            const char* password, std::uint32_t service, std::uint32_t flags,
                                            void* context) {
    using Entry =
        void* (*)(void*, const char*, std::uint32_t, const char*, const char*, std::uint32_t, std::uint32_t, void*);
    const auto entry = framework::ProcedureAs<Entry>(g_wininetInternetConnectA.get());
    if (entry == nullptr) {
        NotLoaded();
        return nullptr;
    }
    return entry(internet, server, port, user, password, service, flags, context);
}

// Reads the server's last answer through the loaded wininet.dll.
std::uint32_t Win32_CWininetLoader_InternetGetLastResponseInfoA(std::uint32_t* error, char* buffer,
                                                                std::uint32_t* length) {
    using Entry = std::uint32_t (*)(std::uint32_t*, char*, std::uint32_t*);
    const auto entry = framework::ProcedureAs<Entry>(g_wininetInternetGetLastResponseInfoA.get());
    return entry != nullptr ? entry(error, buffer, length) : NotLoaded();
}

// Downloads a file over FTP through the loaded wininet.dll.
std::uint32_t Win32_CWininetLoader_FtpGetFileA(void* connection, const char* remote, const char* local,
                                               std::uint32_t failIfExists, std::uint32_t attributes,
                                               std::uint32_t flags, void* context) {
    using Entry =
        std::uint32_t (*)(void*, const char*, const char*, std::uint32_t, std::uint32_t, std::uint32_t, void*);
    const auto entry = framework::ProcedureAs<Entry>(g_wininetFtpGetFileA.get());
    return entry != nullptr ? entry(connection, remote, local, failIfExists, attributes, flags, context) : NotLoaded();
}

S3RE_FUNCTION(0x006183f0, Win32_CWininetLoader_InternetCloseHandle);
S3RE_FUNCTION(0x00618410, Win32_CWininetLoader_InternetSetStatusCallback);
S3RE_FUNCTION(0x00618430, Win32_CWininetLoader_InternetOpenA);
S3RE_FUNCTION(0x00618460, Win32_CWininetLoader_InternetConnectA);
S3RE_FUNCTION(0x006184a0, Win32_CWininetLoader_InternetGetLastResponseInfoA);
S3RE_FUNCTION(0x006184d0, Win32_CWininetLoader_FtpGetFileA);

// --- CInternetHandle

// Makes the owner of a WinINet handle (loads wininet.dll first).
framework::CInternetHandle::CInternetHandle(void* internet, std::uint32_t ownsIt) {
    Win32_CWininetLoader_Construct(&static_cast<CWininetLoader&>(*this));  // the empty base at +4
    handle = internet;
    owns = static_cast<std::uint8_t>(ownsIt);
}

framework::CInternetHandle::~CInternetHandle() noexcept(false) {
    if (handle != nullptr) {
        Close();
    }
}

// Closes the WinINet handle if this object owns it, and forgets it.
std::uint32_t framework::CInternetHandle::Close() {
    CInternetHandle* const object = this;
    std::uint32_t result = 0;
    if (object->owns != 0) {
        result = Win32_CWininetLoader_InternetCloseHandle(object->handle);
        if (result == 0) {
            ThrowLastError(texts::kVerifyResult.c_str(), kLineClose);
        }
    }
    object->owns = 0;
    object->handle = nullptr;
    return result;
}

// Hands a handle (and its ownership) over from another object.
framework::CInternetHandle* framework::CInternetHandle::Assign(CInternetHandle* other) {
    if (other != this) {
        CInternetHandle* const target = this;
        CInternetHandle* const source = other;
        target->handle = source->handle;
        target->owns = source->owns;
        source->owns = 0;
    }
    return this;
}

// Takes a new WinINet handle and routes its status callbacks to this object.
std::uint32_t framework::CInternetHandle::Attach(void* handle, std::uint32_t owns) {
    CInternetHandle* const object = this;
    object->owns = static_cast<std::uint8_t>(owns);
    object->handle = handle;
    const std::uint32_t old =
        Win32_CWininetLoader_InternetSetStatusCallback(handle, CallAddress(&Win32_CInternetHandle_StatusCallbackThunk));
    if (old == kInvalidStatusCallback) {
        ThrowLastError(texts::kOldCallbackValid.c_str(), kLineAttach);
    }
    return old;
}

// Remembers the last status WinINet reported for the handle.
std::uint32_t framework::CInternetHandle::OnStatusCallback(std::uint32_t status, const void*, std::uint32_t) {
    lastStatus = status;
    return status;
}

S3RE_METHOD(0x00618510, framework::CInternetHandle::CInternetHandle);
S3RE_METHOD(0x00618580, framework::CInternetHandle::Close);
S3RE_METHOD(0x006187c0, framework::CInternetHandle::Assign);
S3RE_METHOD(0x006187e0, framework::CInternetHandle::Attach);
S3RE_METHOD(0x00618a20, framework::CInternetHandle::OnStatusCallback);

// WinINet's status callback for the framework's internet handles: passes each status report on to the handle it belongs
// to.
std::uint32_t Win32_CInternetHandle_StatusCallbackThunk(void*, void* context, std::uint32_t status, const void* info,
                                                        std::uint32_t length) {
    return static_cast<CInternetHandle*>(context)->OnStatusCallback(status, info, length);
}

S3RE_FUNCTION(0x00618a30, Win32_CInternetHandle_StatusCallbackThunk);

// --- CInternetConnection and CFTPSession

framework::CInternetConnection::CInternetConnection() : CInternetHandle(nullptr, 1) {}

// Opens the WinINet session (InternetOpenA) the FTP download uses.
std::uint32_t Win32_CInternetConnection_Open(s3re::game::framework::CInternetHandle* self, const char* agent,
                                             std::uint32_t accessType, const char* proxy, const char* proxyBypass,
                                             std::uint32_t flags) {
    void* const handle = Win32_CWininetLoader_InternetOpenA(agent, accessType, proxy, proxyBypass, flags);
    if (handle == nullptr) {
        ThrowLastError(texts::kVerifyNotNull.c_str(), kLineOpen);
    }
    return self->Attach(handle, 1);
}

// Connects the session to an FTP server and returns the connection; a refused connection becomes an exception with the
// server's answer.
framework::CFTPSession Win32_CInternetConnection_FTPConnect(s3re::game::framework::CInternetHandle* self,
                                                            const char* server, std::uint32_t port, const char* user,
                                                            const char* password, std::uint32_t flags) {
    void* const connection =
        Win32_CWininetLoader_InternetConnectA(self->handle, server, port, user, password, kServiceFtp, flags, self);
    if (connection == nullptr) {
        if (LastSystemError() == kErrorInternetExtendedError) {
            ThrowServerAnswer(texts::kVerifyRetval.c_str(), kLineConnectAnswer, texts::kFtpConnectWhere.c_str(),
                              kLineConnectServer, true);
        }
        ThrowLastError(texts::kVerifyNotNull.c_str(), kLineConnect);
    }
    return framework::CFTPSession(connection);
}

// Makes the object of one FTP connection (the handle is not owned).
framework::CFTPSession::CFTPSession(void* internet) : CInternetHandle(internet, 0), bytesReceived(0) {}

// Downloads one file from the FTP server; a failure becomes an exception with the server's answer.
std::uint32_t framework::CFTPSession::GetFile(const char* remote, const char* local, std::uint32_t failIfExists,
                                              std::uint32_t attributes, std::uint32_t flags) {
    CFTPSession* const session = this;
    session->bytesReceived = 0;
    const std::uint32_t result =
        Win32_CWininetLoader_FtpGetFileA(session->handle, remote, local, failIfExists, attributes, flags, this);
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

S3RE_FUNCTION(0x00618a90, Win32_CInternetConnection_Open);
S3RE_FUNCTION(0x00618cf0, Win32_CInternetConnection_FTPConnect);
S3RE_METHOD(0x00619110, framework::CFTPSession::CFTPSession);
S3RE_METHOD(0x00619140, framework::CFTPSession::GetFile);

// The FTP session's status callback: besides remembering the status, counts the bytes received so far (the download
// progress the lobby's FTP thread shows, probably).
std::uint32_t framework::CFTPSession::OnStatusCallback(std::uint32_t status, const void* info, std::uint32_t length) {
    std::uint32_t result = CInternetHandle::OnStatusCallback(status, info, length);
    if (status == kStatusResponseReceived) {
        bytesReceived += *static_cast<const std::uint32_t*>(info);
        result = bytesReceived;
    }
    return result;
}

S3RE_METHOD(0x00619560, framework::CFTPSession::OnStatusCallback);

}  // namespace s3re::game
