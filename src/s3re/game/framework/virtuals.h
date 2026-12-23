#pragma once

// The virtual functions of the Win32 and DirectX framework's classes, as the
// compiler calls them: the slots of the vtables in order
// (msvc6/vtable_tables.cpp lists every class's functions). Our structs keep
// their vtable pointer as a field, so a virtual call goes through one of
// these views: thread->Virtual().Step().

#include "game/class_types.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework { struct WaveFormat; }

namespace s3re::game::framework {

// Any object whose class has a virtual destructor in slot 0.
struct DestructorVirtuals {
    virtual std::uint32_t DeletingDestructor(std::uint32_t flags) = 0;  // +0x00 bit 0: free the memory too
};

// Win32::CWin32Handle (also the handle part of a CWaitable, at +4).
struct HandleVirtuals : DestructorVirtuals {
    virtual std::uint32_t Close() = 0;  // +0x04
};

// Win32::CWin32Waitable.
struct WaitableVirtuals {
    virtual std::uint32_t Wait(std::uint32_t timeout, std::uint32_t throwOnTimeout) = 0;  // +0x00
    virtual std::uint32_t WaitForDispatchingMessages(std::uint32_t queue, std::uint32_t timeout,
                                                     std::uint32_t wakeMask) = 0;  // +0x04
    virtual std::uint32_t MsgWaitFor(std::uint32_t timeout, std::uint32_t wakeMask) = 0;  // +0x08
};

// Win32::CThread.
struct ThreadVirtuals : WaitableVirtuals {
    virtual std::uint32_t IsMessagedThread() = 0;  // +0x0c
    virtual void OnStart() = 0;                    // +0x10
    virtual std::uint32_t Main() = 0;              // +0x14 its result is the thread's exit code
    virtual void OnExit() = 0;                     // +0x18
    virtual std::uint32_t Execute() = 0;           // +0x1c
    virtual void HandleUnhandledException(std::uint32_t kind, void* exception) = 0;  // +0x20
};

// DirectX::CGameThread.
struct GameThreadVirtuals : ThreadVirtuals {
    virtual void Step() = 0;                           // +0x24
    virtual void OnActivate(std::uint32_t active) = 0;  // +0x28
};

// DirectX::CGameDrawThread.
struct GameDrawThreadVirtuals : GameThreadVirtuals {
    virtual std::uint32_t StartWithWindow(void* window) = 0;     // +0x2c
    virtual CGameDrawer* CreateDrawer() = 0;                     // +0x30
    virtual std::uint32_t Draw(std::uint32_t fullRedraw) = 0;    // +0x34
};

// The application: DirectX::CGameApp and CConsoleThread.
struct AppVirtuals {
    virtual std::uint32_t Start(std::uint32_t instance, std::uint32_t commandLine, std::uint32_t show) = 0;  // +0x00
    virtual std::uint32_t OnException(std::uint32_t kind, std::uint32_t exception) = 0;  // +0x04
    virtual std::uint32_t SetActive(std::uint32_t active) = 0;                           // +0x08
    virtual std::uint32_t StopThreads() = 0;                                             // +0x0c
    virtual std::uint32_t Initialize() = 0;                                              // +0x10
    virtual std::uint32_t Shutdown() = 0;                                                // +0x14
};

// DirectX::CGameAppDraw: an application with a main window and a draw thread.
struct GameAppDrawVirtuals : AppVirtuals {
    virtual CWindow* CreateMainWindow(std::uint8_t* owns) = 0;  // +0x18
    virtual CGameDrawThread* GetDrawThread() = 0;                   // +0x1c
};

// A standard exception (std::exception).
struct StdExceptionVirtuals : DestructorVirtuals {
    virtual const char* what() const = 0;  // +0x04
};

// Lobby::CUDPSession and LobbyClient::CLobbySession (slot 0 waits, so the
// destructor is in slot 1).
struct UdpSessionVirtuals {
    virtual std::uint32_t Wait(std::uint32_t timeout, std::uint32_t throwOnTimeout) = 0;  // +0x00
    virtual std::uint32_t DeletingDestructor(std::uint32_t flags) = 0;                    // +0x04
};

// Win32::CInternetHandle.
struct InternetHandleVirtuals : DestructorVirtuals {
    virtual std::uint32_t OnStatusCallback(std::uint32_t status, std::uint32_t info, std::uint32_t length) = 0;  // +0x04
};

// DirectX::CDirectSound.
struct DirectSoundVirtuals : DestructorVirtuals {
    virtual std::uint32_t RestoreIfActive() = 0;  // +0x04
    virtual std::uint32_t ReleaseBuffers() = 0;   // +0x08
    virtual std::uint32_t RestoreBuffers() = 0;   // +0x0c
};

// DirectX::CDirectSoundBuffer.
struct SoundBufferVirtuals : DestructorVirtuals {
    virtual std::uint32_t Release() = 0;     // +0x04
    virtual std::uint32_t Restore() = 0;     // +0x08
    virtual std::uint32_t RestoreAll() = 0;  // +0x0c
};

// DirectX::CSoundFile.
struct SoundFileVirtuals : DestructorVirtuals {
    virtual std::uint32_t Open() = 0;                                        // +0x04
    virtual std::uint32_t Close() = 0;                                       // +0x08
    virtual std::uint32_t GetFormat(WaveFormat* format, std::uint32_t* bytes) = 0;  // +0x0c
    virtual std::uint32_t Read(std::uint32_t bytes, void* to) = 0;           // +0x10
};

// An object of a class we only delete through its vtable.
inline DestructorVirtuals& DestructorOf(void* object) { return *static_cast<DestructorVirtuals*>(object); }
inline DestructorVirtuals& DestructorOf(std::uintptr_t object) { return *reinterpret_cast<DestructorVirtuals*>(object); }

}  // namespace s3re::game::framework
