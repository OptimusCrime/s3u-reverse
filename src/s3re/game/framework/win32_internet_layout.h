#pragma once

// The WinINet wrappers: an internet handle, the opened internet and the FTP session.

#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

// Loads wininet.dll the first time one is made.
struct CWininetLoader {};

struct CInternetHandle : CWininetLoader {
    CInternetHandle(void* internet, std::uint32_t ownsIt);  // 0x618510
    CInternetHandle(const CInternetHandle&) = delete;
    CInternetHandle& operator=(const CInternetHandle&) = delete;  // (Assign)
    virtual ~CInternetHandle() noexcept(false);                   // 0x618560
    // 0x618a20
    virtual std::uint32_t OnStatusCallback(std::uint32_t status, const void* info, std::uint32_t length);

    void* handle;       // HINTERNET (the empty CWininetLoader base shares the address)
    std::uint8_t owns;  // closed by Close
    std::uint8_t pad09[3];
    std::uint32_t lastStatus;  // the last status the status callback reported

    void Assign(CInternetHandle* other);
    void Attach(void* handle, std::uint32_t owns);
    void Close();

    void* GetHandle() const;
};

struct CFTPSession;

// The opened internet.
struct CInternetConnection : CInternetHandle {
    CInternetConnection();  // 0x618a50
    void Open(const char* agent, std::uint32_t accessType, const char* proxy, const char* proxyBypass,
              std::uint32_t flags);
    framework::CFTPSession FTPConnect(const char* server, std::uint32_t port, const char* user, const char* password,
                                      std::uint32_t flags);
};

// An FTP session.
struct CFTPSession : CInternetHandle {
    explicit CFTPSession(void* internet);  // 0x619110
    // 0x619560
    std::uint32_t OnStatusCallback(std::uint32_t status, const void* info, std::uint32_t length) override;

    // download progress: cleared by the constructor and GetFile, summed by OnStatusCallback
    std::uint32_t bytesReceived;

    void GetFile(const char* remote, const char* local, std::uint32_t failIfExists, std::uint32_t attributes,
                 std::uint32_t flags);
    std::uint32_t BytesReceived() const;
};

}  // namespace s3re::game::framework
