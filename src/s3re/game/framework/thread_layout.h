#pragma once

// The Win32 synchronization objects and the game's thread classes
// (Win32\Classes.cpp, DirectX\Gamebase.cpp, DirectX\Drawthread.cpp):
// CThread -> CGameThread -> CGameDrawThread; the logic, net and menu
// threads derive from these. Free of <windows.h>, so the simulation's
// headers can include it. Every struct is packed and checked.

#include "common/word_size.h"
#include "msvc6/virtual_base.h"
#include "msvc6/virtual_class.h"
#include "system/handles.h"
#include "watcom/value_slist.h"
#include "game/framework/object.h"
#include "game/class_types.h"
#include "game/framework/virtuals.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace s3re::game::framework {

// A Windows HANDLE (<windows.h>: typedef void* HANDLE; this header is free
// of <windows.h>, win32_classes.cpp checks that the types agree).
using Win32Handle = void*;

// Win32::CWin32Handle: a Windows handle and whether the object owns it.
// RTTI base: Win32::CObject (re/classes.json).
struct CWin32Handle : CObject {
    CWin32Handle(Win32Handle handle, std::uint32_t owned);  // 0x60be60
    ~CWin32Handle() noexcept(false) override;               // 0x60beb0; slot 0: 0x60be90
    virtual std::uint32_t Close();                          // slot 1: 0x60bf20 (EAX: CloseHandle's result, else the handle)

    Win32Handle handle;    // +0x04
    std::uint32_t owned;   // +0x08 1: closed by Close (probably "close on destruction")

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CWin32Handle* Construct(void* handle, std::uint32_t b);
    void Destroy();
    void* Set(void* handle, std::uint32_t owned);
    s3re::game::framework::Win32Handle GetHandle() const;
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CWin32Handle) == 0xc);

// Win32::CFile: a file's handle (CreateFileA, win32_mapping.cpp).
struct CFile : CWin32Handle {
    CFile();  // 0x6195c0; slot 0: 0x6195e0
};
static_assert(sizeof(void*) != 4 || sizeof(CFile) == 0xc);

// Win32::CCriticalSection: a Windows CRITICAL_SECTION.
struct CCriticalSection {
#if S3RE_64BIT()
    alignas(void*) std::uint8_t section[0x28];  // (Windows wants it aligned)
#else
    std::uint8_t section[0x18];  // +0x00
#endif

    // <generated methods: python tools/class_methods.py gen>
    void* Construct();
    void Destroy();
    std::uint32_t Enter();
    std::uint32_t Leave();
    // </generated methods>
};
static_assert(sizeof(CCriticalSection) == (sizeof(void*) == 4 ? 0x18 : 0x28));

// Win32::CLock: a scoped lock on the stack. Lock is the original's
// constructor and Unlock its destructor; our code calls them itself where
// EAX or the order against other destructors matters.
struct CLock {
    CCriticalSection* section;  // +0x00 the locked section

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CLock* Lock(s3re::game::framework::CCriticalSection* section);
    void Unlock();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CLock) == 4);

// Win32::CWaitable: the root of everything a thread can wait for.
struct CWaitable {
    CWaitable();
    virtual std::uint32_t Wait(std::uint32_t timeout, std::uint32_t throwOnTimeout) = 0;  // slot 0
};
static_assert(sizeof(void*) != 4 || sizeof(CWaitable) == 4);

// Win32::CWin32Waitable (an object a thread can wait for): a CWaitable
// and, at +4 with a vtable of its own, the CWin32Handle waited for.
struct CWin32Waitable : CWaitable, CWin32Handle {
    S3RE_GAME_HEAP_OPERATORS
    CWin32Waitable(Win32Handle handle, std::uint32_t owned);  // 0x60bf50
    ~CWin32Waitable() noexcept(false) override;               // 0x60bfe0; the handle part's slot 0: 0x60bf90
    std::uint32_t Wait(std::uint32_t timeout, std::uint32_t throwOnTimeout) override;  // slot 0: 0x60c060
    virtual CWin32Waitable* WaitForDispatchingMessages(CMessageQueue* queue, std::uint32_t timeout,
                                                       std::uint32_t wakeMask);        // slot 1: 0x60c2c0
    virtual std::uint32_t MsgWaitFor(std::uint32_t timeout, std::uint32_t wakeMask);   // slot 2: 0x60c3e0

    // +0x10 the objects waited for together with it, or null (owned;
    // ~CWin32Waitable 0x60bfe0 clears and deletes it)
    CWin32WaitableBag<CWin32Waitable>* bag;

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CWin32Waitable* Construct(void* handle, std::uint32_t b);
    std::uint32_t IsSame(void* other);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CWin32Waitable, handle) == 0x08);  // (the CWin32Handle part is at +0x04)
static_assert(sizeof(void*) != 4 || offsetof(CWin32Waitable, bag) == 0x10);
static_assert(sizeof(void*) != 4 || sizeof(CWin32Waitable) == 0x14);

// The waitable object (a CWin32Waitable or a class derived from it) whose
// CWin32Handle part is `handle`: the destructors of these classes get that
// part (+4) as their `this`.
template <typename Object>
Object* ObjectOfHandle(CWin32Handle* handle) {
    return &static_cast<Object&>(*handle);
}

// Win32::CWin32WaitableBag<T>: a list of objects derived from CWin32Waitable
// that a thread waits for (T = CWin32Waitable) or that belong to the application
// (T = CGameThread). The bag owns them: its destructor deletes those still
// in it. A CObject and, at +4 with a vtable of its own, the list. The
// original has the constructor inlined everywhere; the two instances' own
// vtables: StoreOriginalVtable at the end of this file.
template <typename T>
struct CWin32WaitableBag : CObject, watcom::WCPtrSList<T> {
    S3RE_GAME_HEAP_OPERATORS
    CWin32WaitableBag();
    ~CWin32WaitableBag() noexcept(false) override;  // 0x463020, 0x5b8460; slot 0: 0x4639a0, 0x5b8440
};
using CWaitableBag = CWin32WaitableBag<CWin32Waitable>;
using CGameThreadBag = CWin32WaitableBag<CGameThread>;

template <typename T>
CWin32WaitableBag<T>::CWin32WaitableBag() {
    constexpr std::int32_t kExceptions = 0x7f;  // (every error throws; the error hook is empty here)
    watcom::StoreOriginalVtable(this);
    this->exceptions = kExceptions;
}

template <typename T>
CWin32WaitableBag<T>::~CWin32WaitableBag() noexcept(false) {
    watcom::StoreOriginalVtable(this);
    watcom::IsvSList* const list = this;
    while (list->last != nullptr) {
        watcom::SLink* const link = list->Get(0);
        if (link == nullptr) {
            continue;
        }
        T* const waitable = static_cast<T*>(link->element);
        list->DestroyLink(link);
        delete waitable;
    }
    list->ClearAndDestroy();
}

// Win32::CEvent: a CWin32Waitable whose handle is a Windows event.
struct CEvent : CWin32Waitable {
    CEvent();  // 0x60c510; the handle part's slot 0: 0x60ca00 (CMutex's and CSemaphore's too)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CEvent* Construct();
    void Create(s3re::SecurityAttributes* security, std::uint32_t manualReset, std::uint32_t initialState, const char* name);
    void Pulse();
    std::uint32_t Reset();
    std::uint32_t Set();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CEvent) == 0x14);

// Win32::CSemaphore: a CWin32Waitable whose handle is a Windows semaphore.
struct CSemaphore : CWin32Waitable {
    CSemaphore();  // 0x60c770
};
static_assert(sizeof(void*) != 4 || sizeof(CSemaphore) == 0x14);

// Win32::CMutex: a CWin32Waitable whose handle is a Windows mutex.
struct CMutex : CWin32Waitable {
    CMutex();  // 0x60c9e0
};
static_assert(sizeof(void*) != 4 || sizeof(CMutex) == 0x14);

// Win32::CThread: a CWin32Waitable plus the thread's start parameters.
struct CThread : CWin32Waitable {
    // 0x60df70; as a virtual base with S3RE_ORIGINAL_VBTABLE. (One constructor: an inline one that
    // delegates to it needs the compiler's vtable, which the injected Release build doesn't have.)
    CThread(std::uint32_t a, std::uint32_t b, msvc6::FromMostDerived = {});
    ~CThread() noexcept(false) override;        // 0x60dff0; the handle part's slot 0: 0x60dfc0
    virtual std::uint32_t IsMessagedThread();   // slot 3: 0x610310
    virtual void OnStart();                     // slot 4: 0x60e5d0 (a jump to 0x610370)
    virtual std::uint32_t Main();               // slot 5: 0x610310 (folded: returns 0); its result is the exit code
    virtual void OnExit();                      // slot 6: 0x428720 (folded: empty)
    virtual std::uint32_t Execute();            // slot 7: 0x60e2d0
    virtual void HandleUnhandledException(std::uint32_t kind, void* exception);  // slot 8: 0x60e5e0

    std::uint32_t threadId;  // +0x14 (PostThreadMessage 0x60f480 posts to it)
    std::uint32_t state;     // +0x18 1 after construction; Execute 0x60e2d0: 5 while OnStart runs, then
                             //       (state & ~1) | 2 for Main and OnExit, 0x12 when the body has ended
    std::uint32_t unk1c;   // +0x1c first constructor argument
    std::uint32_t unk20;   // +0x20 second constructor argument
    CThread* unk24;   // +0x24 the parent thread (CThread::Start's argument; HandleUnhandledException tells it)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CThread* Construct(std::uint32_t a, std::uint32_t b);
    std::uint32_t Equal(const void* other);
    std::uint32_t SetPriority(std::uint32_t priority);
    std::uint32_t Start(s3re::game::framework::CThread* parameter);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CThread, threadId) == 0x14);
static_assert(sizeof(void*) != 4 || offsetof(CThread, unk1c) == 0x1c);
static_assert(sizeof(void*) != 4 || offsetof(CThread, unk24) == 0x24);
static_assert(sizeof(void*) != 4 || sizeof(CThread) == 0x28);

// Win32::CMessageQueue (a thread's Windows message queue wrapper; not the
// logic/net MessageQueue of logic_thread_layout.h). RTTI base: Win32::CObject.
struct CMessageQueue : CObject {
    explicit CMessageQueue(SystemWindow* ownerWindow);  // 0x60d690
    ~CMessageQueue() noexcept(false) override = default;  // slot 0: 0x5b9e20 (~CObject)
    virtual void OnIdle();  // slot 1: 0x60d720 (asserts: a class with idle work overrides it)
    // A message posted to the thread, not to a window: ignored.
    virtual std::uint32_t OnThreadMessage(std::uint32_t /*message*/, std::uintptr_t /*wParam*/, std::uintptr_t /*lParam*/) { return 0; }  // slot 2: 0x41abd0

    SystemWindow* window;  // +0x04 the window filter passed to GetMessageA (null = all windows)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CMessageQueue* Construct(s3re::SystemWindow* window);
    std::uint32_t HasPendingMessage() const;
    std::uint32_t ProcessMessage(std::uint32_t* quitCode);
    std::uint32_t Run();
    std::uint32_t RunWithIdle();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CMessageQueue, window) == 0x04);
static_assert(sizeof(void*) != 4 || sizeof(CMessageQueue) == 8);

// Win32::CMessagedThread: a thread with a Windows message queue of its own.
// The CThread and the CMessageQueue are virtual bases (msvc6/virtual_base.h):
// a class that is both this and a CApplication has one of each.
struct CMessagedThread : virtual CThread, virtual CMessageQueue {
    S3RE_GAME_HEAP_OPERATORS  // (both bases have them)
    CMessagedThread(std::uint32_t a, std::uint32_t b);  // 0x60f290 (a, b: the CThread's, when the object is just this)
    virtual ~CMessagedThread() noexcept(false);         // 0x60f340; slot 0: 0x610210
    std::uint32_t IsMessagedThread() override;          // slot 3: 0x466200
    void OnStart() override;                            // slot 4: 0x60f430
    std::uint32_t Main() override;                      // slot 5: 0x60f470

    CEvent* startedEvent;         // +0x04

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CMessagedThread* Construct(std::uint32_t a, std::uint32_t b, std::uint32_t mostDerived);
    std::uint32_t Post(std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam);
    std::uint32_t Start(void* parent);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CMessagedThread, startedEvent) == 0x04);
static_assert(sizeof(void*) != 4 || sizeof(CMessagedThread) == 0x3c);

// DirectX::CGameThread (0x44 bytes): a thread whose Main calls Step until it
// is told to quit; stepping stops while the game's window is inactive.
struct CGameThread : CThread {
    CGameThread();                             // 0x5b5f60
    ~CGameThread() noexcept(false) override;   // 0x5b60a0; the handle part's slot 0: 0x5b6070
    void OnStart() override;                   // slot 4: 0x5b6160
    std::uint32_t Main() override;             // slot 5: 0x5b63d0
    void OnExit() override;                    // slot 6: 0x5b6470
    virtual std::uint32_t Step() = 0;          // slot 9: one round of the thread's work (EAX: not used)
    virtual std::uint32_t OnActivate(std::uint32_t active);  // slot 10: 0x5b6520 (EAX: not used)

    std::uint8_t active;           // +0x28 the application is active
    std::uint8_t wait_inactive;    // +0x29 an inactive thread waits on its event instead of stepping
    std::uint8_t unk2a[2];
    std::uint32_t requests;        // +0x2c bit 1 quit, 2 activation change, 4 stop
    std::uint8_t requested_active;  // +0x30 the activation SetActive asked for
    std::uint8_t unk31[3];
    CCriticalSection* section;     // +0x34 guards requests (owned)
    CEvent* event;                 // +0x38 set while active (owned)
    std::uint32_t stop_result;     // +0x3c what Main returns after a stop request
    std::int32_t com_count;        // +0x40 iCoInitOpen: COM initializations not undone yet

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CGameThread* Construct();
    void RequestQuit();
    void RequestStop(std::uint32_t result);
    std::uint32_t SetActive(std::uint32_t active);
    std::uint32_t Start();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CGameThread, active) == 0x28);
static_assert(sizeof(void*) != 4 || offsetof(CGameThread, requests) == 0x2c);
static_assert(sizeof(void*) != 4 || offsetof(CGameThread, section) == 0x34);
static_assert(sizeof(void*) != 4 || offsetof(CGameThread, stop_result) == 0x3c);
static_assert(sizeof(void*) != 4 || sizeof(CGameThread) == 0x44);

struct CGameDrawer;

// DirectX::CGameDrawThread (0x54 bytes): a game thread that draws a frame
// per step through its CGameDrawer.
struct CGameDrawThread : CGameThread {
    CGameDrawThread();                             // 0x5b6530
    ~CGameDrawThread() noexcept(false) override;   // 0x5b65a0; the handle part's slot 0: 0x5b6570
    void OnStart() override;                       // slot 4: 0x5b65d0
    void OnExit() override;                        // slot 6: 0x5b6670
    std::uint32_t Step() override;                 // slot 9: 0x5b66a0
    std::uint32_t OnActivate(std::uint32_t active) override;  // slot 10: 0x5b6710
    virtual std::uint32_t StartWithWindow(void* window);      // slot 11: 0x5b65c0
    virtual CGameDrawer* CreateDrawer() = 0;                  // slot 12: makes `drawer`
    virtual std::uint32_t Draw(std::uint32_t fullRedraw) = 0;  // slot 13: one frame

    CGameDrawer* drawer;        // +0x44 (made by slot 12, CreateDrawer)
    void* window;               // +0x48
    std::uint32_t frames;       // +0x4c Step count
    std::uint32_t full_redraw;  // +0x50 the next frame is drawn completely

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CGameDrawThread* Construct();
    std::uint32_t RequestFullRedraw();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CGameDrawThread, drawer) == 0x44);
static_assert(sizeof(void*) != 4 || offsetof(CGameDrawThread, full_redraw) == 0x50);
static_assert(sizeof(void*) != 4 || sizeof(CGameDrawThread) == 0x54);

// The application classes (Win32\Classes.cpp, DirectX\Gamebase.cpp; RTTI
// names). Each has Win32::CThread as a virtual base (the application object
// is the main thread), the windowed ones also Win32::CMessageQueue: in a
// complete object of exactly that class they follow its own part, the CThread
// first; in a derived class's object they lie after that class's part.
// Constructors: win32_app_constructors.cpp, destructors:
// win32_app_destructors.cpp.

// Win32::CApplication: the program (own part 0xc bytes).
struct CApplication : virtual CThread {
    explicit CApplication(void* programInstance);  // 0x60ec50
    virtual ~CApplication() noexcept(false);       // 0x60ed50; slot 0: 0x6101a0
    virtual void Start();                          // own slot 0: 0x60ed90 (asserts: an application isn't started but run)
    void OnStart() override { CThread::OnStart(); }                      // slot 4: 0x60e5d0
    void OnExit() override { CThread::OnExit(); }                        // slot 6: 0x428720
    std::uint32_t Execute() override { return CThread::Execute(); }      // slot 7: 0x60f000
    void HandleUnhandledException(std::uint32_t kind, void* exception) override;  // slot 8: 0x60f010

    void* instance;                // +0x08 the program's HINSTANCE (CConsoleThread's EnterState passes it to CCDAudio::Init)
};
static_assert(sizeof(void*) != 4 || offsetof(CApplication, instance) == 0x08);
static_assert(sizeof(void*) != 4 || sizeof(CApplication) == 0x38);

// Win32::CWindowedApp: a CApplication that is also a CMessagedThread (both
// share the one CThread). It overrides what both parts override; the rest
// comes from the part that has it.
#pragma warning(push)
#pragma warning(disable : 4250)  // (a part's functions inherited "by dominance", as meant)
struct CWindowedApp : CApplication, CMessagedThread {
    CWindowedApp(void* instance, const char* programCommandLine, std::uint32_t show);  // 0x60f6b0
    virtual ~CWindowedApp() noexcept(false);  // 0x60f7c0; slot 0: 0x6102b0
    void Start() override;                    // own slot 0: 0x60f860
    virtual std::uint32_t OnException(std::uint32_t kind, std::uintptr_t exception);  // own slot 1: 0x60f8b0
    void OnStart() override;                                                    // slot 4: 0x60f880
    std::uint32_t Main() override { return CMessagedThread::Main(); }           // slot 5: 0x5b8710
    std::uint32_t Execute() override { return CApplication::Execute(); }        // slot 7: 0x40a7d0
    void HandleUnhandledException(std::uint32_t kind, void* exception) override;  // slot 8: 0x40a7f0
    std::uint32_t OnThreadMessage(std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) override;  // slot 2: 0x60f940

    const char* commandLine;       // +0x14 the program's command line (CConsoleThread's ParseCommandLine reads it)
    std::uint32_t showCommand;     // +0x18 WinMain's nCmdShow
};
static_assert(sizeof(void*) != 4 || offsetof(CWindowedApp, commandLine) == 0x14);
static_assert(sizeof(void*) != 4 || offsetof(CWindowedApp, showCommand) == 0x18);
static_assert(sizeof(void*) != 4 || sizeof(CWindowedApp) == 0x54);

// DirectX::CApplication: a CWindowedApp with an active flag. (Its
// destructor, 0x5b53c0, is CWindowedApp's.)
struct CDirectXApplication : CWindowedApp {
    CDirectXApplication(void* instance, const char* programCommandLine, std::uint32_t show);  // 0x5b8c50
    virtual std::uint32_t SetActive(std::uint32_t nowActive);  // own slot 2: 0x5b8c30
    void OnStart() override;                                   // slot 4: 0x5b8d40
    void OnExit() override;                                    // slot 6: 0x5b8fb0

    std::uint8_t active;           // +0x1c the application is active (0 after construction)
    std::uint8_t unk1d[3];
};
static_assert(sizeof(void*) != 4 || offsetof(CDirectXApplication, active) == 0x1c);
static_assert(sizeof(void*) != 4 || sizeof(CDirectXApplication) == 0x58);

// DirectX::CGameApp: the application with its game threads.
struct CGameApp : CDirectXApplication {
    CGameApp(void* instance, const char* programCommandLine, std::uint32_t show);  // 0x5b52a0
    virtual ~CGameApp() noexcept(false);                       // 0x5b53d0; slot 0: 0x5b8760
    std::uint32_t SetActive(std::uint32_t nowActive) override;  // own slot 2: 0x5b5620
    virtual std::uint32_t StopThreads();                       // own slot 3: 0x5b5730
    virtual std::uint32_t Initialize();                        // own slot 4: 0x5b5550
    virtual std::uint32_t Shutdown();                          // own slot 5: 0x5b5610
    void OnStart() override;                                   // slot 4: 0x5b5510
    void OnExit() override;                                    // slot 6: 0x5b5530

    CGameThreadBag threads;        // +0x20
};
static_assert(sizeof(void*) != 4 || offsetof(CGameApp, threads) == 0x20);
static_assert(sizeof(void*) != 4 || sizeof(CGameApp) == 0x74);

// DirectX::CGameAppDraw: a game application with a main window.
struct CGameAppDraw : CGameApp {
    CGameAppDraw(void* instance, const char* programCommandLine, std::uint32_t show);  // 0x5b58d0
    virtual ~CGameAppDraw() noexcept(false);                   // 0x5b59d0; slot 0: 0x5b8830
    std::uint32_t Initialize() override;                       // own slot 4: 0x5b5a40
    std::uint32_t Shutdown() override;                         // own slot 5: 0x5b5cb0
    virtual CWindow* CreateMainWindow(std::uint8_t* owns) = 0;  // own slot 6; `owns`: Shutdown destroys the window
    virtual CGameDrawThread* GetDrawThread() = 0;              // own slot 7
    void OnStart() override;                                   // slot 4: 0x5b5a30

    CWindow* mainWindow;           // +0x3c
    std::uint8_t ownsWindow;       // +0x40 the application made the window (1 after construction;
                                   //       Shutdown destroys it)
    std::uint8_t unk41[3];
};
#pragma warning(pop)
static_assert(sizeof(void*) != 4 || offsetof(CGameAppDraw, mainWindow) == 0x3c);
static_assert(sizeof(void*) != 4 || offsetof(CGameAppDraw, ownsWindow) == 0x40);
static_assert(sizeof(void*) != 4 || sizeof(CGameAppDraw) == 0x7c);

// Where a complete object of exactly Object, one of the classes above or
// below, has its CThread and its CMessageQueue: at its end, the CThread first.
// Between them lies a vtordisp dword if the class overrides one of the
// CMessageQueue's virtual functions.
template <typename Object>
constexpr std::size_t BytesAfterThread() {
    if constexpr (std::is_base_of_v<CMessageQueue, Object>) {
        constexpr bool kOverrides =
            !std::is_same_v<decltype(&Object::OnIdle), decltype(&CMessageQueue::OnIdle)> ||
            !std::is_same_v<decltype(&Object::OnThreadMessage), decltype(&CMessageQueue::OnThreadMessage)>;
        return sizeof(CMessageQueue) + (kOverrides ? sizeof(std::int32_t) : 0);
    } else {
        return 0;
    }
}
template <typename Object>
constexpr std::size_t kThreadPlace = sizeof(Object) - BytesAfterThread<Object>() - sizeof(CThread);
template <typename Object>
constexpr std::size_t kQueuePlace = sizeof(Object) - sizeof(CMessageQueue);
static_assert(sizeof(void*) != 4 || (kThreadPlace<CMessagedThread> == 0x0c && kQueuePlace<CMessagedThread> == 0x34));
static_assert(sizeof(void*) != 4 || kThreadPlace<CApplication> == 0x10);
static_assert(sizeof(void*) != 4 || (kThreadPlace<CWindowedApp> == 0x20 && kQueuePlace<CWindowedApp> == 0x4c));
static_assert(sizeof(void*) != 4 || (kThreadPlace<CDirectXApplication> == 0x24 && kQueuePlace<CDirectXApplication> == 0x50));
static_assert(sizeof(void*) != 4 || (kThreadPlace<CGameApp> == 0x40 && kQueuePlace<CGameApp> == 0x6c));
static_assert(sizeof(void*) != 4 || (kThreadPlace<CGameAppDraw> == 0x48 && kQueuePlace<CGameAppDraw> == 0x74));

// MSVC passes these classes' destructors and overrides not the object but a
// place in it, which lies in a complete object of exactly that class at one
// of its virtual bases. In an object of a derived class something else may be
// there (~CApplication gets CWindowedApp's +0x14), so each place has its
// own pointer type; the functions below are the only conversions.
//
// The "this" of the destructors and deleting destructors: the CThread
// part's CWin32Handle.
template <typename Object>
struct ThreadThis : CWin32Handle {};
// The "this" of the overrides of CThread's virtual functions (OnStart,
// Main, OnExit, HandleUnhandledException): the CThread part.
template <typename Object>
struct ThreadOverrideThis : CThread {};
// The "this" of the overrides of CMessageQueue's virtual functions (OnIdle,
// OnThreadMessage): the CMessageQueue part.
template <typename Object>
struct QueueOverrideThis : CMessageQueue {};

template <typename Object>
ThreadOverrideThis<Object>* ThreadOverridePlace(Object* object) {
    return reinterpret_cast<ThreadOverrideThis<Object>*>(reinterpret_cast<std::uint8_t*>(object) +
                                                         kThreadPlace<Object>);
}
template <typename Object>
QueueOverrideThis<Object>* QueueOverridePlace(Object* object) {
    return reinterpret_cast<QueueOverrideThis<Object>*>(reinterpret_cast<std::uint8_t*>(object) +
                                                        kQueuePlace<Object>);
}
template <typename Object>
ThreadThis<Object>* ThreadPlace(Object* object) {
    return &static_cast<ThreadThis<Object>&>(static_cast<CWin32Handle&>(*ThreadOverridePlace(object)));
}
template <typename Object>
Object* ObjectFromThread(ThreadOverrideThis<Object>* self) {
    return reinterpret_cast<Object*>(reinterpret_cast<std::uint8_t*>(self) - kThreadPlace<Object>);
}
template <typename Object>
Object* ObjectFromThread(ThreadThis<Object>* self) {
    return ObjectFromThread(&static_cast<ThreadOverrideThis<Object>&>(*ObjectOfHandle<CThread>(self)));
}
template <typename Object>
Object* ObjectFromQueue(QueueOverrideThis<Object>* self) {
    return reinterpret_cast<Object*>(reinterpret_cast<std::uint8_t*>(self) - kQueuePlace<Object>);
}

}  // namespace s3re::game::framework

#include "game/framework/critical_section_methods.h"
#include "game/framework/lock_methods.h"
#include "game/framework/win32_handle_methods.h"
#include "game/framework/waitable_methods.h"
#include "game/framework/event_methods.h"
#include "game/framework/thread_methods.h"
#include "game/framework/game_thread_methods.h"
#include "game/framework/game_draw_thread_methods.h"
#include "game/framework/messaged_thread_methods.h"
#include "game/framework/message_queue_methods.h"

namespace s3re::watcom {
// The bags' vtables (the bag's own, and its list part's).
template <>
inline void StoreOriginalVtable(game::framework::CWaitableBag* self) {
    WCPtrSList<game::framework::CWin32Waitable>* const list = self;
    S3RE_ORIGINAL_VTABLE(self, kCWin32WaitableBag);
    S3RE_ORIGINAL_VTABLE(list, kWaitablePtrSList);
}
template <>
inline void StoreOriginalVtable(game::framework::CGameThreadBag* self) {
    WCPtrSList<game::framework::CGameThread>* const list = self;
    S3RE_ORIGINAL_VTABLE(self, kGameThreadBag);
    S3RE_ORIGINAL_VTABLE(list, kGameThreadPtrSList);
}
template <>
inline bool ListedObject<game::framework::CGameThread>::Same(game::framework::CGameThread* a,
                                                             game::framework::CGameThread* b) {
    return a->Equal(b) != 0;  // Win32::CThread::operator== 0x60ec00
}
}  // namespace s3re::watcom

static_assert(sizeof(void*) != 4 || sizeof(s3re::game::framework::CWaitableBag) == 0x1c);
static_assert(sizeof(void*) != 4 || sizeof(s3re::game::framework::CGameThreadBag) == 0x1c);
static_assert(sizeof(void*) != 4 || offsetof(s3re::game::framework::CWaitableBag, last) == 0x0c);  // (the list part is at +0x04)
