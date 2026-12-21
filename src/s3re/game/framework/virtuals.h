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

// Win32::CException.
struct ExceptionVirtuals : DestructorVirtuals {
    virtual msvc6::String* Describe(msvc6::String* result) = 0;  // +0x04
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
    virtual void HandleUnhandledException(std::uint32_t kind, const void* exception) = 0;  // +0x20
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

// Win32::CMessageQueue (also a part of the application and of every
// CMessagedThread).
struct MessageQueueVirtuals : DestructorVirtuals {
    virtual void OnIdle() = 0;  // +0x04
    virtual std::uint32_t OnThreadMessage(std::uint32_t message, std::uint32_t wParam, std::uint32_t lParam) = 0;  // +0x08
};

// Win32::CWindowBase and the main windows derived from it.
struct WindowVirtuals : DestructorVirtuals {
    virtual std::uint32_t Create(const msvc6::String* title) = 0;                                          // +0x04
    virtual void* GetWindowClass(void* result) = 0;                                                        // +0x08
    virtual std::uint32_t WindowProc(HWND__* window, std::uint32_t message, std::uint32_t wParam,
                                     std::uint32_t lParam) = 0;                                            // +0x0c
    virtual std::uint32_t OnDestroy(HWND__* window) = 0;                                                     // +0x10
    virtual std::uint32_t OnActivateApp(HWND__* window, std::uint32_t active, std::uint32_t threadId) = 0;   // +0x14
    virtual std::uint32_t OnClose(HWND__* window) = 0;                                                       // +0x18
    virtual std::uint32_t OnEraseBackground(HWND__* window, std::uint32_t dc) = 0;                           // +0x1c
    virtual std::uint32_t OnPaint(HWND__* window) = 0;                                                       // +0x20
    virtual std::uint32_t OnSetCursor(HWND__* window, std::uint32_t cursorWindow, std::uint32_t hitTest,
                                      std::uint32_t message) = 0;                                          // +0x24
    virtual std::uint32_t OnSysCommand(HWND__* window, std::uint32_t command, std::uint32_t x,
                                       std::uint32_t y) = 0;                                               // +0x28
};

// CSiedlerMainWindow.
struct SiedlerWindowVirtuals : WindowVirtuals {
    virtual void OnKey(HWND__* window, std::uint32_t key, std::uint32_t down, std::uint32_t repeat, std::uint32_t flags) = 0;     // +0x2c
    virtual void OnChar(HWND__* window, std::uint32_t character, std::uint32_t repeat) = 0;                                       // +0x30
    virtual void OnSysKey(HWND__* window, std::uint32_t key, std::uint32_t down, std::uint32_t repeat, std::uint32_t flags) = 0;  // +0x34
    virtual void OnLButtonDown(HWND__* window, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y, std::uint32_t keys) = 0;  // +0x38
    virtual void OnLButtonUp(HWND__* window, std::uint32_t x, std::uint32_t y, std::uint32_t keys) = 0;                           // +0x3c
    virtual void OnRButtonDown(HWND__* window, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y, std::uint32_t keys) = 0;  // +0x40
    virtual void OnRButtonUp(HWND__* window, std::uint32_t x, std::uint32_t y, std::uint32_t keys) = 0;                           // +0x44
    virtual void OnMouseMove(HWND__* window, std::uint32_t x, std::uint32_t y, std::uint32_t keys) = 0;                           // +0x48
    virtual void OnNcMouseMove(HWND__* window, std::uint32_t x, std::uint32_t y, std::uint32_t hitTest) = 0;                      // +0x4c
    virtual void OnNcLButtonDown(HWND__* window, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y, std::uint32_t hitTest) = 0;  // +0x50
    virtual void OnNcLButtonUp(HWND__* window, std::uint32_t x, std::uint32_t y, std::uint32_t hitTest) = 0;                      // +0x54
    virtual void OnNcRButtonDown(HWND__* window, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y, std::uint32_t hitTest) = 0;  // +0x58
    virtual void OnNcRButtonUp(HWND__* window, std::uint32_t x, std::uint32_t y, std::uint32_t hitTest) = 0;                      // +0x5c
    virtual void OnNcPaint(HWND__* window, std::uint32_t region) = 0;                                                             // +0x60
    virtual std::uint32_t OnNcActivate(HWND__* window, std::uint32_t active, std::uint32_t a, std::uint32_t b) = 0;               // +0x64
    virtual void OnDisplayChange(HWND__* window, std::uint32_t bits, std::uint32_t width, std::uint32_t height) = 0;              // +0x68
    virtual void OnMciNotify(HWND__* window, std::uint32_t flags, std::uint32_t device) = 0;                                      // +0x6c
    virtual void SetGameCursor(HWND__* window, std::uint32_t id) = 0;                                                             // +0x70
    virtual void SetSoftwareCursor(HWND__* window, gfx::CMouseSurface* surface) = 0;                                              // +0x74
    virtual std::uint32_t OnMessage(HWND__* window, std::uint32_t message, std::uint32_t wParam, std::uint32_t lParam) = 0;       // +0x78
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
    virtual CWindowBase* CreateMainWindow(std::uint8_t* owns) = 0;  // +0x18
    virtual CGameDrawThread* GetDrawThread() = 0;                   // +0x1c
};

// DirectX::CDirectDraw.
struct DirectDrawVirtuals : DestructorVirtuals {
    virtual std::uint32_t Create(const void* guid) = 0;                  // +0x04
    virtual void Disconnect() = 0;                                       // +0x08
    virtual std::uint32_t RestoreLostSurfaces() = 0;                     // +0x0c CDirectDraw's RestoreSurfaces
    virtual std::uint32_t RestoreSurfaces() = 0;                         // +0x10
    virtual std::uint32_t ReleaseSurfaces(std::uint32_t keepGraphics) = 0;  // +0x14
    virtual std::uint32_t ReleasePalettes(std::uint32_t unused) = 0;     // +0x18
};

// DirectX::CGameDrawer and the drawers derived from it.
struct GameDrawerVirtuals : DirectDrawVirtuals {
    virtual std::uint32_t Initialize(void* window) = 0;                  // +0x1c
    virtual std::uint32_t Shutdown() = 0;                                // +0x20
    virtual std::uint32_t CreateOnDevice(void* device) = 0;              // +0x24
    virtual std::uint32_t SetConfiguredDisplayMode() = 0;                // +0x28
    virtual std::uint32_t CreateSurfaces(std::uint32_t keepGraphics) = 0;  // +0x2c
    virtual std::uint32_t InitSurfaces(std::uint32_t keepGraphics) = 0;  // +0x30 (CDrawer and the menu's drawer)
};

// DirectX::CSurface.
struct SurfaceVirtuals : DestructorVirtuals {
    virtual std::uint32_t Release() = 0;        // +0x04
    virtual std::uint32_t RestoreIfLost() = 0;  // +0x08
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

// Lobby::CLMMessageHandler, the part of a lobby session the protocol calls;
// the slots after 5 are the handlers of the single messages.
struct MessageHandlerVirtuals {
    virtual std::uint32_t Send(const CLMMessageBlock* block) = 0;      // +0x00
    // The filters of a received block (AL: accepted; CLobbyProtocol::FilterReceivedBlock).
    virtual std::uint32_t FilterMessageBegin(CLMMessageBlock* block) = 0;                // +0x04
    virtual std::uint32_t FilterMessage(CLMMessageBlock* block, CLMGeneric* message) = 0;  // +0x08
    virtual std::uint32_t FilterMessageEnd(CLMMessageBlock* block) = 0;                  // +0x0c
    virtual void Dispatch(CLMMessageBlock* block, CLMGeneric* message) = 0;  // +0x10
    virtual std::uint32_t OnConnectionClosed(lobby::SocketAddress* player, std::uint32_t lost,
                                             std::uint32_t kind) = 0;  // +0x14
    // The connection timeout a player asks for (CLMAdjustTimeout's value).
    virtual std::uint32_t AdjustTimeout(lobby::SocketAddress* player, std::uint32_t value) = 0;  // +0x18
    // The handlers of the server's messages, named by message id (Dispatch's
    // switch, jump table 0x5eeed4; re/classes.json, vtable 0x65d108). `key`:
    // the sender's +0x14. CLMMessageHandler's own are assertions that throw.
    virtual void OnMessage15(std::uint32_t key, CLMGeneric* message) = 0;  // +0x1c
    virtual void OnMessage32(std::uint32_t key, CLMGeneric* message) = 0;  // +0x20
    virtual void OnMessage12(std::uint32_t key, CLMGeneric* message) = 0;  // +0x24
    virtual void OnMessage37(std::uint32_t key, CLMGeneric* message) = 0;  // +0x28
    virtual void OnMessage38(std::uint32_t key, CLMGeneric* message) = 0;  // +0x2c
    virtual void OnMessage23(std::uint32_t key, CLMGeneric* message) = 0;  // +0x30
    virtual void OnMessage24(std::uint32_t key, CLMGeneric* message) = 0;  // +0x34
    virtual void OnMessage17(std::uint32_t key, CLMGeneric* message) = 0;  // +0x38
    virtual void OnMessage11(std::uint32_t key, CLMGeneric* message) = 0;  // +0x3c
    virtual void OnMessage30(std::uint32_t key, CLMGeneric* message) = 0;  // +0x40
    virtual void OnMessage34(std::uint32_t key, CLMGeneric* message) = 0;  // +0x44
    virtual void OnMessage35(std::uint32_t key, CLMGeneric* message) = 0;  // +0x48
    virtual void OnMessage05(std::uint32_t key, CLMGeneric* message) = 0;  // +0x4c
    virtual void OnMessage22(std::uint32_t key, CLMGeneric* message) = 0;  // +0x50
    virtual void OnMessage26(std::uint32_t key, CLMGeneric* message) = 0;  // +0x54
    virtual void OnMessage06(std::uint32_t key, CLMGeneric* message) = 0;  // +0x58
    virtual void OnMessage07(std::uint32_t key, CLMGeneric* message) = 0;  // +0x5c
    virtual void OnMessage08(std::uint32_t key, CLMGeneric* message) = 0;  // +0x60
    virtual void OnMessage10(std::uint32_t key, CLMGeneric* message) = 0;  // +0x64
    virtual void OnMessage04(std::uint32_t key, CLMGeneric* message) = 0;  // +0x68
    virtual void OnMessage16(std::uint32_t key, CLMGeneric* message) = 0;  // +0x6c
    virtual void OnMessage13(std::uint32_t key, CLMGeneric* message) = 0;  // +0x70
    virtual void OnMessage18(std::uint32_t key, CLMGeneric* message) = 0;  // +0x74
    virtual void OnMessage09(std::uint32_t key, CLMGeneric* message) = 0;  // +0x78
    virtual void OnMessage27(std::uint32_t key, CLMGeneric* message) = 0;  // +0x7c
    virtual void OnMessage14(std::uint32_t key, CLMGeneric* message) = 0;  // +0x80
    virtual void OnMessage36(std::uint32_t key, CLMGeneric* message) = 0;  // +0x84
    virtual void OnMessage21(std::uint32_t key, CLMGeneric* message) = 0;  // +0x88
    virtual void OnMessage20(std::uint32_t key, CLMGeneric* message) = 0;  // +0x8c
    virtual void OnMessage25(std::uint32_t key, CLMGeneric* message) = 0;  // +0x90
    virtual void OnMessage33(std::uint32_t key, CLMGeneric* message) = 0;  // +0x94
    virtual void OnMessage29(std::uint32_t key, CLMGeneric* message) = 0;  // +0x98
    virtual void OnMessage28(std::uint32_t key, CLMGeneric* message) = 0;  // +0x9c
    virtual void OnMessage31(std::uint32_t key, CLMGeneric* message) = 0;  // +0xa0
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

// DirectX::CPlayer.
struct PlayerVirtuals : DestructorVirtuals {
    virtual std::uint32_t Clear() = 0;  // +0x04
    virtual std::uint32_t GetPlayerData(void* data, std::uint32_t* size, std::uint32_t flags) = 0;  // +0x08
};

// DirectX::CGameNetSession and CNetSession. The handlers get the DirectPlay
// system message (DPMSG_*).
struct NetSessionVirtuals : DestructorVirtuals {
    virtual std::uint32_t ReportError(std::uint32_t code) = 0;                                    // +0x04
    virtual CPlayer* CreateRemotePlayer(std::uint32_t id, const DirectPlayName* name) = 0;        // +0x08
    virtual void OnCreatePlayer(const void* message) = 0;                                         // +0x0c
    virtual void OnDestroyPlayer(const void* message) = 0;                                        // +0x10
    virtual void OnCreateGroup(const void* message) = 0;                                          // +0x14
    virtual void OnDestroyGroup(const void* message) = 0;                                         // +0x18
    virtual void OnSessionLost(const void* message) = 0;                                          // +0x1c
    virtual void OnSetSessionDesc(const void* message) = 0;                                       // +0x20
    virtual void OnSetPlayerData(const void* message) = 0;                                        // +0x24
    virtual void OnSetGroupData(const void* message) = 0;                                         // +0x28
    virtual void OnHost(const void* message) = 0;                                                 // +0x2c
};

// An object of a class we only delete through its vtable.
inline DestructorVirtuals& DestructorOf(void* object) { return *static_cast<DestructorVirtuals*>(object); }
inline DestructorVirtuals& DestructorOf(std::uintptr_t object) { return *reinterpret_cast<DestructorVirtuals*>(object); }

}  // namespace s3re::game::framework
