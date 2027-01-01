#pragma once

// The Win32 synchronization objects, the game's thread classes and the application classes (Win32\Classes.cpp,
// DirectX\Gamebase.cpp, DirectX\Drawthread.cpp). CThread -> CGameThread -> CGameDrawThread; the logic, net and menu
// threads derive from these.

#include "containers/vector.h"
#include "msvc6/virtual_class.h"
#include "system/handles.h"
#include "game/framework/object.h"
#include "game/class_types.h"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <type_traits>
#include <memory>

namespace s3re::game::framework {

using Win32Handle = void*;

// A Windows handle and whether the object owns it.
struct CWin32Handle : CObject {
    CWin32Handle(Win32Handle handle, std::uint32_t owned);  // 0x60be60
    ~CWin32Handle() noexcept(false) override;               // 0x60beb0
    // 0x60bf20
    virtual void Close();

    Win32Handle handle;
    std::uint32_t owned;  // 1: closed by Close

    void* Set(void* handle, std::uint32_t owned);

    Win32Handle GetHandle() const;
};

// A file's handle (win32_mapping.cpp).
struct CFile : CWin32Handle {
    CFile();  // 0x6195c0
    void Open(const char* name, std::uint32_t access, std::uint32_t share, void* security, std::uint32_t disposition,
              std::uint32_t flags, void* templateFile);
    void Read(void* buffer, std::uint32_t size, std::uint32_t* done, void* overlapped);
    void Write(const void* buffer, std::uint32_t size, std::uint32_t* done, void* overlapped);
    std::uint32_t Seek(std::int32_t low, std::int32_t* high, std::uint32_t method);
    std::uint32_t GetSize(std::uint32_t* high);
};

// A critical section.
struct CCriticalSection {
    CCriticalSection();   // 0x60d650
    ~CCriticalSection();  // 0x60d660
    CCriticalSection(const CCriticalSection&) = delete;
    CCriticalSection& operator=(const CCriticalSection&) = delete;

    alignas(void*) std::uint8_t section[0x28];  // (Windows wants it aligned)

    void Enter();
    void Leave();
};
static_assert(sizeof(CCriticalSection) == 0x28);

// A scoped lock on the stack. Lock and Unlock are called by hand where the order against other destructors matters.
struct CLock {
    CCriticalSection* section;  // the locked section

    void Lock(CCriticalSection* section);
    void Unlock();
};

// The root of everything a thread can wait for.
struct CWaitable {
    CWaitable();
    virtual bool Wait(std::uint32_t timeout, bool throwOnTimeout) = 0;
};

// An object a thread can wait for, with its handle.
struct CWin32Waitable : CWaitable, CWin32Handle {
    CWin32Waitable(Win32Handle handle, std::uint32_t owned);         // 0x60bf50
    ~CWin32Waitable() noexcept(false) override;                      // 0x60bfe0
    bool Wait(std::uint32_t timeout, bool throwOnTimeout) override;  // 0x60c060
    virtual CWin32Waitable* WaitForDispatchingMessages(CMessageQueue* queue, std::uint32_t timeout,
                                                       std::uint32_t wakeMask);  // 0x60c2c0
    virtual void MsgWaitFor(std::uint32_t timeout, std::uint32_t wakeMask);      // 0x60c3e0

    // the objects waited for together with it, or null
    std::unique_ptr<CWaitableBag> bag;
};

// The waitable object whose handle part is `handle`.
template <typename Object>
Object* ObjectOfHandle(CWin32Handle* handle) {
    return &static_cast<Object&>(*handle);
}

// The objects a thread waits for (CWaitableBag) or the application's threads (CGameThreadBag), in the order they came.
// The bag owns them: its destructor deletes those still in it.
template <typename T>
struct CWin32WaitableBag : containers::Vector<T*> {
    CWin32WaitableBag() = default;
    CWin32WaitableBag(const CWin32WaitableBag&) = delete;
    CWin32WaitableBag& operator=(const CWin32WaitableBag&) = delete;
    ~CWin32WaitableBag() noexcept(false) { containers::DeleteAll(*this); }
};
using CGameThreadBag = CWin32WaitableBag<CGameThread>;

struct CWaitableBag : CWin32WaitableBag<CWin32Waitable> {
    // Each waits until one of the waitables is signalled and returns it (win32_waitable_bag.cpp).
    //
    // At the time-out: null, or an exception when asked to.
    CWin32Waitable* WaitFor(std::uint32_t timeout, bool throwOnTimeout);  // 0x463100
    // Window messages that arrive meanwhile go to the queue.
    CWin32Waitable* WaitForDispatchingMessages(CMessageQueue* queue, std::uint32_t timeout,
                                               std::uint32_t wakeMask);  // 0x60da30
    // Null when a window message arrives first.
    CWin32Waitable* MsgWaitFor(std::uint32_t timeout, std::uint32_t wakeMask);  // 0x60dcd0
};

// A Windows event.
struct CEvent : CWin32Waitable {
    CEvent();  // 0x60c510

    void Create(SecurityAttributes* security, std::uint32_t manualReset, std::uint32_t initialState, const char* name);
    void Pulse();
    std::uint32_t Reset();
    std::uint32_t Set();
};

// A Windows semaphore.
struct CSemaphore : CWin32Waitable {
    CSemaphore();  // 0x60c770
    void Release(std::uint32_t count);
    void Create(SecurityAttributes* security, std::uint32_t initial, std::uint32_t maximum, const char* name);
};

// A Windows mutex.
struct CMutex : CWin32Waitable {
    CMutex();  // 0x60c9e0
    void Create(SecurityAttributes* security, std::uint32_t initialOwner, const char* name);
};

// A thread with its start parameters.
struct CThread : CWin32Waitable {
    // 0x60df70
    CThread(std::uint32_t a, std::uint32_t b);
    ~CThread() noexcept(false) override;  // 0x60dff0
    virtual bool IsMessagedThread();      // 0x610310
    virtual void OnStart();               // 0x610370
    virtual std::uint32_t Main();         // 0x610310; its result is the exit code
    virtual void OnExit();                // (empty)
    virtual std::uint32_t Execute();      // 0x60e2d0
    virtual void HandleUnhandledException(const std::exception_ptr& exception);  // 0x60e5e0

    std::uint32_t threadId;
    std::uint32_t
        state;  // 1 after construction, 5 while OnStart runs, then (state & ~1) | 2 for Main and OnExit, 0x12 after the end
    std::uint32_t unk1c;  // first constructor argument
    std::uint32_t unk20;  // second constructor argument
    CThread* parent;      // the parent thread (Start's argument; HandleUnhandledException tells it)

    std::uint32_t Equal(const void* other);
    void SetPriority(std::uint32_t priority);
    void Start(CThread* parameter);
};

// A thread's Windows message queue (not the logic/net MessageQueue of logic_thread_layout.h).
struct CMessageQueue : CObject {
    explicit CMessageQueue(SystemWindow* ownerWindow);  // 0x60d690
    ~CMessageQueue() noexcept(false) override = default;
    virtual void OnIdle();  // 0x60d720 (asserts: a class with idle work overrides it)
    // A message posted to the thread, not to a window: ignored.
    virtual std::uint32_t OnThreadMessage(std::uint32_t /*message*/, std::uintptr_t /*wParam*/,
                                          std::uintptr_t /*lParam*/) {
        return 0;
    }  // 0x41abd0

    SystemWindow* window;  // only messages for this window (null: all)

    bool HasPendingMessage() const;
    std::uint32_t ProcessMessage(std::uint32_t* quitCode);
    std::uint32_t Run();
    std::uint32_t RunWithIdle();
};

// A thread with a Windows message queue of its own. The CThread and the CMessageQueue are virtual bases: a class that
// is both this and a CApplication has one of each.
struct CMessagedThread : virtual CThread, virtual CMessageQueue {
    // 0x60f290
    CMessagedThread(std::uint32_t a, std::uint32_t b);
    ~CMessagedThread() noexcept(false) override;  // 0x60f340
    bool IsMessagedThread() override;             // 0x466200
    void OnStart() override;                      // 0x60f430
    std::uint32_t Main() override;                // 0x60f470

    CEvent startedEvent;  // (each Start makes and closes it)

    void Post(std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam);
    void Start(void* parent);
};

// A thread whose Main calls Step until it is told to quit; stepping stops while the game's window is inactive.
struct CGameThread : CThread {
    CGameThread();                            // 0x5b5f60
    ~CGameThread() noexcept(false) override;  // 0x5b60a0
    void OnStart() override;                  // 0x5b6160
    std::uint32_t Main() override;            // 0x5b63d0
    void OnExit() override;                   // 0x5b6470
    virtual void Step() = 0;                  // one round of the thread's work
    virtual void OnActivate(bool nowActive);  // 0x5b6520

    std::uint8_t active;         // the application is active
    std::uint8_t wait_inactive;  // an inactive thread waits on its event instead of stepping
    std::uint8_t unk2a[2];
    std::uint32_t requests;         // bit 1 quit, 2 activation change, 4 stop
    std::uint8_t requested_active;  // the activation SetActive asked for
    std::uint8_t unk31[3];
    CCriticalSection section;   // guards requests
    CEvent event;               // set while active
    std::uint32_t stop_result;  // what Main returns after a stop request
    std::int32_t com_count;     // COM initializations not undone yet

    void RequestQuit();
    void RequestStop(std::uint32_t result);
    void SetActive(bool active);
    void Start();
};

struct CGameDrawer;

// A game thread that draws a frame per step through its CGameDrawer.
struct CGameDrawThread : CGameThread {
    CGameDrawThread();                                         // 0x5b6530
    ~CGameDrawThread() noexcept(false) override;               // 0x5b65a0
    void OnStart() override;                                   // 0x5b65d0
    void OnExit() override;                                    // 0x5b6670
    void Step() override;                                      // 0x5b66a0
    void OnActivate(bool nowActive) override;                  // 0x5b6710
    virtual void StartWithWindow(void* window);                // 0x5b65c0
    virtual CGameDrawer* CreateDrawer() = 0;                   // makes `drawer`
    virtual std::uint32_t Draw(std::uint32_t fullRedraw) = 0;  // one frame

    std::unique_ptr<CGameDrawer> drawer;
    void* window;
    std::uint32_t frames;       // Step count
    std::uint32_t full_redraw;  // the next frame is drawn completely

    std::uint32_t RequestFullRedraw();
};

// The application classes (Win32\Classes.cpp, DirectX\Gamebase.cpp). The application object is the main thread: each
// has the CThread as a virtual base, the windowed ones also the CMessageQueue.

// The program.
struct CApplication : virtual CThread {
    explicit CApplication(void* programInstance);  // 0x60ec50
    ~CApplication() noexcept(false) override;      // 0x60ed50
    // 0x60ed90 (asserts: an application isn't started but run)
    virtual void Start();
    void OnStart() override { CThread::OnStart(); }  // 0x60e5d0
    void OnExit() override { CThread::OnExit(); }
    std::uint32_t Execute() override { return CThread::Execute(); }               // 0x60f000
    void HandleUnhandledException(const std::exception_ptr& exception) override;  // 0x60f010
    std::uint64_t ChecksumCode();
    void DetachFromMedium(bool all);

    // the program's instance handle
    void* instance;
};

// A CApplication that is also a CMessagedThread (both share the one CThread).
struct CWindowedApp : CApplication, CMessagedThread {
    CWindowedApp(void* instance, const char* programCommandLine, std::uint32_t show);  // 0x60f6b0
    ~CWindowedApp() noexcept(false) override;                                          // 0x60f7c0
    void Start() override;                                                             // 0x60f860
    [[noreturn]] void OnException(const std::exception_ptr& exception);                // 0x60f8b0
    void OnStart() override;                                                           // 0x60f880
    std::uint32_t Main() override { return CMessagedThread::Main(); }                  // 0x5b8710
    std::uint32_t Execute() override { return CApplication::Execute(); }               // 0x40a7d0
    // 0x60f940
    std::uint32_t OnThreadMessage(std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) override;

    const char* commandLine;    // the program's command line
    std::uint32_t showCommand;  // WinMain's nCmdShow
};

// A CWindowedApp with an active flag.
struct CDirectXApplication : CWindowedApp {
    CDirectXApplication(void* instance, const char* programCommandLine, std::uint32_t show);  // 0x5b8c50
    virtual void SetActive(bool nowActive);                                                   // 0x5b8c30
    void OnStart() override;                                                                  // 0x5b8d40
    void OnExit() override;                                                                   // 0x5b8fb0
    bool IsActive() const;

    std::uint8_t active;  // the application is active (0 after construction)
    std::uint8_t unk1d[3];
};

// The application with its game threads.
struct CGameApp : CDirectXApplication {
    CGameApp(void* instance, const char* programCommandLine, std::uint32_t show);  // 0x5b52a0
    ~CGameApp() noexcept(false) override;                                          // 0x5b53d0
    void SetActive(bool nowActive) override;                                       // 0x5b5620
    virtual void StopThreads();                                                    // 0x5b5730
    virtual std::uint32_t Initialize();                                            // 0x5b5550
    virtual void Shutdown();                                                       // 0x5b5610
    void OnStart() override;                                                       // 0x5b5510
    void OnExit() override;                                                        // 0x5b5530
    void AddThread(s3re::game::framework::CGameThread* thread);

    CGameThreadBag threads;
};

// A game application with a main window.
struct CGameAppDraw : CGameApp {
    CGameAppDraw(void* instance, const char* programCommandLine, std::uint32_t show);  // 0x5b58d0
    ~CGameAppDraw() noexcept(false) override;                                          // 0x5b59d0
    std::uint32_t Initialize() override;                                               // 0x5b5a40
    void Shutdown() override;                                                          // 0x5b5cb0
    // the main window (the class above keeps it)
    virtual CWindow* CreateMainWindow() = 0;
    virtual CGameDrawThread* GetDrawThread() = 0;
    void OnStart() override;  // 0x5b5a30

    CWindow* mainWindow;
};

}  // namespace s3re::game::framework
