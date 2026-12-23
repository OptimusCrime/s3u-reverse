#pragma once

// Menus::priv::CFTPThread: the thread that fetches a file by FTP: the
// game's patches, or the lobby's banner (net/ftp_thread_*.cpp).

#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/framework/win32_internet_layout.h"
#include "msvc6/string.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::menus {

// A Win32::CInternetHandle and the field a derived class adds.
struct InternetHandle {
    std::uint32_t words[4];
    std::uint32_t unk10;
};
static_assert(sizeof(InternetHandle) == 0x14);

#pragma pack(push, 1)
// A Win32::CMessagedThread (its vbtable leads to the Win32::CThread virtual
// base; the started event at +4).
struct CFTPThread : framework::CMessagedThread {
    // (Built and destroyed by hand in the constructor's and destructor's functions.)
    msvc6::ObjectBytes<framework::CInternetConnection> connection;  // +0x08
    msvc6::ObjectBytes<framework::CFTPSession> session;  // +0x18
    std::uint32_t owner;             // +0x2c (0: patches; otherwise the lobby banner)
    msvc6::String host;              // +0x30
    msvc6::String path;              // +0x40
    watcom::StringVector files;        // +0x50 WCValOrderedVector<String>
    watcom::IntVector versions;     // +0x6c the files' versions (registered with patches)
    std::uint32_t progress;          // +0x88
    std::uint8_t done;               // +0x8c
    std::uint8_t unk08d[3];
    std::uint32_t error;             // +0x90 the caught error's code
    msvc6::String status;            // +0x94

    // The Win32::CThread part and the message queue (the virtual bases).
    framework::CThread* ThreadPart() { return framework::VirtualBase<framework::CThread>(&vbtable, 1); }
    framework::CMessageQueue* QueuePart() { return framework::VirtualBase<framework::CMessageQueue>(&vbtable, 2); }
    // Waits up to `timeout` ms for the thread's end (CWaitable's Wait).
    void Stop(std::uint32_t timeout, std::uint32_t throwOnTimeout) { ThreadPart()->Wait(timeout, throwOnTimeout); }
    void Delete() { delete ThreadPart(); }

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::menus::CFTPThread* ConstructFile(const s3re::msvc6::String* url, std::uint32_t value, std::uint32_t owner, std::uint32_t mostDerived);
    s3re::game::menus::CFTPThread* ConstructFiles(const s3re::msvc6::String* url, const s3re::watcom::VectorBase* files, const s3re::watcom::VectorBase* sizes, std::uint32_t owner, std::uint32_t mostDerived);
    void CloseConnection();
    std::uint32_t Position();
    s3re::msvc6::String* ResponseText(s3re::msvc6::String* result);
    std::uint32_t GetError() const;
    std::uint8_t IsDone() const;
    // </generated methods>
};
static_assert(offsetof(CFTPThread, session) == 0x18);
static_assert(offsetof(CFTPThread, owner) == 0x2c);
static_assert(offsetof(CFTPThread, files) == 0x50);
static_assert(offsetof(CFTPThread, versions) == 0x6c);
static_assert(offsetof(CFTPThread, progress) == 0x88);
static_assert(offsetof(CFTPThread, done) == 0x8c);
static_assert(offsetof(CFTPThread, status) == 0x94);
static_assert(sizeof(CFTPThread) == 0xa4);
#pragma pack(pop)

// The whole object when it is the most derived one: the virtual bases.
#pragma pack(push, 1)
struct CFTPThreadObject : CFTPThread {
    std::uint32_t vtordisp;           // +0xa4
    framework::CThread thread;        // +0xa8
    framework::CMessageQueue message_queue;  // +0xd0
};
#pragma pack(pop)
static_assert(offsetof(CFTPThreadObject, thread) == 0xa8);
static_assert(offsetof(CFTPThreadObject, message_queue) == 0xd0);

}  // namespace s3re::game::menus

namespace s3re::game {

// The download thread for a list of files on one server (url: its folder),
// and for one file given by its full address. `mostDerived` builds the
// virtual bases too.
menus::CFTPThread* __fastcall CFTPThread_ConstructFiles(menus::CFTPThread* self, void* edx, const msvc6::String* url,
                                                        const watcom::VectorBase* files,
                                                        const watcom::VectorBase* sizes, std::uint32_t owner,
                                                        std::uint32_t mostDerived);
menus::CFTPThread* __fastcall CFTPThread_ConstructFile(menus::CFTPThread* self, void* edx, const msvc6::String* url,
                                                       std::uint32_t value, std::uint32_t owner,
                                                       std::uint32_t mostDerived);

}  // namespace s3re::game
#include "game/net/ftp_thread_methods.h"
