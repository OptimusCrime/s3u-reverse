#pragma once

// The WinINet wrappers: an internet handle, the opened internet and the FTP
// session, real C++ virtual classes (docs/virtual_classes_plan.md). RTTI
// base: Win32::priv::CWininetLoader (empty, no vtable, at +4; its
// constructor is called by CInternetHandle's).

#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

#pragma pack(push, 1)

// Win32::priv::CWininetLoader: loads wininet.dll the first time one is made
// (its members are the calls through the loaded functions).
struct CWininetLoader {};

struct CInternetHandle : CWininetLoader {
    CInternetHandle(void* internet, std::uint32_t ownsIt);  // 0x618510
    CInternetHandle(const CInternetHandle&) = delete;
    CInternetHandle& operator=(const CInternetHandle&) = delete;  // (Assign)
    virtual ~CInternetHandle() noexcept(false);             // slot 0 (0x618540); 0x618560
    virtual std::uint32_t OnStatusCallback(std::uint32_t status, const void* info, std::uint32_t length);  // slot 1 (0x618a20)
    S3RE_GAME_HEAP_OPERATORS

    // (the vptr)              // +0x00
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
    s3re::game::framework::CInternetHandle* ScalarDeletingDestructor(std::uint32_t flags);
    void* GetHandle() const;
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CInternetHandle, handle) == 0x04);
static_assert(sizeof(void*) != 4 || offsetof(CInternetHandle, lastStatus) == 0x0c);
static_assert(sizeof(void*) != 4 || sizeof(CInternetHandle) == 0x10);

// Win32::CInternetConnection: the opened internet. It and CFTPSession have
// no destructor of their own (slot 0 is 0x618a70 for both).
struct CInternetConnection : CInternetHandle {
    CInternetConnection();  // 0x618a50
};
static_assert(sizeof(void*) != 4 || sizeof(CInternetConnection) == 0x10);

// Win32::CFTPSession (0x14 bytes).
struct CFTPSession : CInternetHandle {
    explicit CFTPSession(void* internet);  // 0x619110
    std::uint32_t OnStatusCallback(std::uint32_t status, const void* info, std::uint32_t length) override;  // slot 1 (0x619560)

    std::uint32_t bytesReceived;  // +0x10 download progress: cleared by the constructor and GetFile, summed by OnStatusCallback

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CFTPSession* Construct(void* handle);
    std::uint32_t GetFile(const char* remote, const char* local, std::uint32_t failIfExists, std::uint32_t attributes, std::uint32_t flags);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CFTPSession, bytesReceived) == 0x10);

#pragma pack(pop)

}  // namespace s3re::game::framework

#include "game/framework/internet_handle_methods.h"
#include "game/framework/ftp_session_methods.h"
