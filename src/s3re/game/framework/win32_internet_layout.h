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

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CInternetHandle* Assign(s3re::game::framework::CInternetHandle* other);
    std::uint32_t Attach(void* handle, std::uint32_t owns);
    std::uint32_t Close();
    s3re::game::framework::CInternetHandle* Construct(void* handle, std::uint32_t owns);
    void Destroy();
    std::uint32_t OnStatusCallback(std::uint32_t status, std::uint32_t arg3, std::uint32_t arg4);
    s3re::game::framework::CInternetHandle* ScalarDeletingDestructor(std::uint32_t flags);
    void* GetHandle() const;
    // </generated methods>
};
static_assert(sizeof(CInternetHandle) == 0x10);

// Win32::CFTPSession (0x14 bytes).
struct CFTPSession : CInternetHandle {
    std::uint32_t bytesReceived;  // +0x10 download progress: cleared by the constructor and GetFile, summed by OnStatusCallback

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CFTPSession* Construct(void* handle);
    std::uint32_t GetFile(const char* remote, const char* local, std::uint32_t failIfExists, std::uint32_t attributes, std::uint32_t flags);
    std::uint32_t OnStatusCallback(std::uint32_t status, std::uint32_t info, std::uint32_t length);
    // </generated methods>
};
static_assert(offsetof(CFTPSession, bytesReceived) == 0x10);

#pragma pack(pop)

}  // namespace s3re::game::framework

#include "game/framework/internet_handle_methods.h"
#include "game/framework/ftp_session_methods.h"
