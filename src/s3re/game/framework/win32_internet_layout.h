#pragma once

// The WinINet wrappers: an internet handle and the FTP session.

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

#pragma pack(push, 1)

struct CInternetHandle {
    std::uint32_t vtable;      // +0x00
    void* handle;              // +0x04 HINTERNET (the empty CWininetLoader base shares the address)
    std::uint8_t owns;         // +0x08 closed by Close
    std::uint8_t pad09[3];     // +0x09
    std::uint32_t lastStatus;  // +0x0c the last status the status callback reported
};
static_assert(sizeof(CInternetHandle) == 0x10);

// Win32::CFTPSession (0x14 bytes).
struct CFTPSession {
    CInternetHandle base;  // +0x00
    std::uint32_t bytesReceived;  // +0x10 download progress: cleared by the constructor and GetFile, summed by OnStatusCallback
};
static_assert(offsetof(CFTPSession, bytesReceived) == 0x10);

#pragma pack(pop)

}  // namespace s3re::game::framework
