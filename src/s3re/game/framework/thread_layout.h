#pragma once

// The Win32 synchronization objects and the game's thread classes
// (Win32\Classes.cpp, DirectX\Gamebase.cpp, DirectX\Drawthread.cpp):
// CThread -> CGameThread -> CGameDrawThread; the logic, net and menu
// threads derive from these. Free of <windows.h>, so the simulation's
// headers can include it. Every struct is packed and checked.

#include "msvc6/virtual_class.h"
#include "watcom/value_slist.h"
#include "game/framework/object.h"
#include "game/class_types.h"
#include "game/framework/virtuals.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

#pragma pack(push, 1)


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
    std::uint32_t Set(void* handle, std::uint32_t owned);
    s3re::game::framework::Win32Handle GetHandle() const;
    // </generated methods>
};
static_assert(sizeof(CWin32Handle) == 0xc);

// Win32::CFile: a file's handle (CreateFileA, win32_mapping.cpp).
struct CFile : CWin32Handle {
    CFile();  // 0x6195c0; slot 0: 0x6195e0
};
static_assert(sizeof(CFile) == 0xc);

// Win32::CCriticalSection: a Windows CRITICAL_SECTION.
struct CCriticalSection {
    std::uint8_t section[0x18];  // +0x00

    // <generated methods: python tools/class_methods.py gen>
    void* Construct();
    void Destroy();
    std::uint32_t Enter();
    std::uint32_t Leave();
    // </generated methods>
};
static_assert(sizeof(CCriticalSection) == 0x18);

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
static_assert(sizeof(CLock) == 4);

// Win32::CWaitable (RTTI name): the root of everything a thread can wait for.
// (Our CWaitable is RTTI's Win32::CWin32Waitable, below.)
struct CWaitableRoot {
    CWaitableRoot();
    virtual std::uint32_t Wait(std::uint32_t timeout, std::uint32_t throwOnTimeout) = 0;  // slot 0
};
static_assert(sizeof(CWaitableRoot) == 4);

// Win32::CWin32Waitable (an object a thread can wait for): a CWaitableRoot
// and, at +4 with a vtable of its own, the CWin32Handle waited for.
struct CWaitable : CWaitableRoot, CWin32Handle {
    S3RE_GAME_HEAP_OPERATORS
    CWaitable(Win32Handle handle, std::uint32_t owned);  // 0x60bf50
    ~CWaitable() noexcept(false) override;               // 0x60bfe0; the handle part's slot 0: 0x60bf90
    std::uint32_t Wait(std::uint32_t timeout, std::uint32_t throwOnTimeout) override;  // slot 0: 0x60c060
    virtual std::uint32_t WaitForDispatchingMessages(std::uint32_t queue, std::uint32_t timeout,
                                                     std::uint32_t wakeMask);          // slot 1: 0x60c2c0
    virtual std::uint32_t MsgWaitFor(std::uint32_t timeout, std::uint32_t wakeMask);   // slot 2: 0x60c3e0

    CWin32WaitableBag<CWaitable>* bag;     // +0x10 the objects waited for together with it, or null (owned;
                           //       ~CWin32Waitable 0x60bfe0 clears and deletes it)

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t IsSame(void* other);
    // </generated methods>
};
static_assert(offsetof(CWaitable, handle) == 0x08);  // (the CWin32Handle part is at +0x04)
static_assert(offsetof(CWaitable, bag) == 0x10);
static_assert(sizeof(CWaitable) == 0x14);

// The waitable object (a CWaitable or a class derived from it) whose
// CWin32Handle part is `handle`: the destructors of these classes get that
// part (+4) as their `this`.
template <typename Object>
Object* ObjectOfHandle(CWin32Handle* handle) {
    return &static_cast<Object&>(*handle);
}

// A Watcom list as plain memory, for a class that isn't converted yet (the
// lobby session's status list; watcom/value_slist.h has the real classes).
struct PtrSList {
    std::uint32_t vtable;                       // +0x00
    std::uint32_t unk04;
    watcom::SLink* last;                        // +0x08
    std::int32_t count;                         // +0x0c
    watcom::IsvSList::Allocator allocator;      // +0x10
    watcom::IsvSList::Deallocator deallocator;  // +0x14

    watcom::IsvSList& Virtual() { return *reinterpret_cast<watcom::IsvSList*>(this); }
    std::uint32_t Insert(watcom::SLink* link) { return Virtual().Insert(link); }
    watcom::SLink* Get(std::int32_t index) { return Virtual().Get(index); }
};
static_assert(sizeof(PtrSList) == sizeof(watcom::IsvSList));

// Win32::CWin32WaitableBag<T>: a list of objects derived from CWin32Waitable
// that a thread waits for (T = CWaitable) or that belong to the application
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
using CWaitableBag = CWin32WaitableBag<CWaitable>;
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

// Win32::CEvent: a CWaitable whose handle is a Windows event.
struct CEvent : CWaitable {
    CEvent();  // 0x60c510; the handle part's slot 0: 0x60ca00 (CMutex's and CSemaphore's too)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CEvent* Construct();
    void Create(_SECURITY_ATTRIBUTES* security, std::uint32_t manualReset, std::uint32_t initialState, const char* name);
    void Pulse();
    std::uint32_t Reset();
    std::uint32_t Set();
    // </generated methods>
};
static_assert(sizeof(CEvent) == 0x14);

// Win32::CSemaphore: a CWaitable whose handle is a Windows semaphore.
struct CSemaphore : CWaitable {
    CSemaphore();  // 0x60c770
};
static_assert(sizeof(CSemaphore) == 0x14);

// Win32::CMutex: a CWaitable whose handle is a Windows mutex.
struct CMutex : CWaitable {
    CMutex();  // 0x60c9e0
};
static_assert(sizeof(CMutex) == 0x14);

// Win32::CThread: a CWaitable plus the thread's start parameters.
struct CThread : CWaitable {
    CThread(std::uint32_t a, std::uint32_t b);  // 0x60df70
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
static_assert(offsetof(CThread, threadId) == 0x14);
static_assert(offsetof(CThread, unk1c) == 0x1c);
static_assert(offsetof(CThread, unk24) == 0x24);
static_assert(sizeof(CThread) == 0x28);

// Win32::CMessagedThread: the part of a thread object that has its own
// message queue. Its CThread is a virtual base, found through the vbtable.
struct CMessagedThread {
    const std::int32_t* vbtable;  // +0x00
    CEvent* startedEvent;         // +0x04

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CMessagedThread* Construct(std::uint32_t a, std::uint32_t b, std::uint32_t mostDerived);
    std::uint32_t Post(std::uint32_t message, std::uint32_t wParam, std::uint32_t lParam);
    std::uint32_t Start(void* parent);
    // </generated methods>
};
static_assert(sizeof(CMessagedThread) == 8);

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
static_assert(offsetof(CGameThread, active) == 0x28);
static_assert(offsetof(CGameThread, requests) == 0x2c);
static_assert(offsetof(CGameThread, section) == 0x34);
static_assert(offsetof(CGameThread, stop_result) == 0x3c);
static_assert(sizeof(CGameThread) == 0x44);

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
static_assert(offsetof(CGameDrawThread, drawer) == 0x44);
static_assert(offsetof(CGameDrawThread, full_redraw) == 0x50);
static_assert(sizeof(CGameDrawThread) == 0x54);

// The application classes (Win32\Classes.cpp, DirectX\Gamebase.cpp; RTTI
// names). Each has Win32::CThread as a virtual base (the application object
// is the main thread), the windowed ones also Win32::CMessageQueue. These
// structs are a class's own part only: in a complete object of exactly that
// class the virtual bases follow it, each after its vtordisp dword (CThread
// first, then CMessageQueue); in a derived class's object they lie wherever
// its virtual-base table says (entry 1: the CThread part, entry 2: the
// CMessageQueue part, relative to the vbptr). Constructors:
// win32_app_constructors.cpp, destructors: win32_app_destructors.cpp.

// Win32::CApplication (own part 0xc bytes; virtual base CThread).
struct CApplication {
    std::uint32_t vtable;          // +0x00
    const std::int32_t* vbtable;   // +0x04
    void* instance;                // +0x08 the constructor's first argument (the program's HINSTANCE;

                                   //       CConsoleThread's EnterState passes it to CCDAudio::Init)
};
static_assert(sizeof(CApplication) == 0xc);

// Win32::CWindowedApp: a CApplication that is also a CMessagedThread (both
// share the one CThread; adds the CMessageQueue).
struct CWindowedApp : CApplication, CMessagedThread {
    const char* commandLine;       // +0x14 the constructor's second argument: the program's command line
                                   //       (CConsoleThread's ParseCommandLine reads it)
    std::uint32_t showCommand;     // +0x18 the constructor's third argument (WinMain's nCmdShow)

    AppVirtuals& Virtual() { return *reinterpret_cast<AppVirtuals*>(this); }
};
static_assert(sizeof(CWindowedApp) == 0x1c);

// DirectX::CApplication: a CWindowedApp with an active flag.
struct CDirectXApplication : CWindowedApp {
    std::uint8_t active;           // +0x1c the application is active (0 after construction)
    std::uint8_t unk1d[3];
};
static_assert(sizeof(CDirectXApplication) == 0x20);

// DirectX::CGameApp: the application with its game threads.
struct CGameApp : CDirectXApplication {
    msvc6::ObjectBytes<CGameThreadBag> threads;  // +0x20 (built and destroyed by hand: CGameApp isn't a real class yet)
};
static_assert(sizeof(CGameApp) == 0x3c);

// DirectX::CGameAppDraw: a game application with a main window.
struct CGameAppDraw : CGameApp {
    CWindow* mainWindow;           // +0x3c
    std::uint8_t ownsWindow;       // +0x40 the application made the window (1 after construction;
                                   //       Shutdown destroys it)
    std::uint8_t unk41[3];

    GameAppDrawVirtuals& Virtual() { return *reinterpret_cast<GameAppDrawVirtuals*>(this); }
};
static_assert(sizeof(CGameAppDraw) == 0x44);

// A complete object of exactly Object, one of the classes above: its part,
// then the virtual base CThread after a vtordisp dword (MSVC's layout; the
// CMessageQueue after it: CompleteApp, framework_layout.h). The
// constructors, destructors and virtual functions of Object find its
// virtual bases by this layout, not through the virtual-base table.
struct ThreadVtordisp {
    std::int32_t threadVtordisp;  // what the vtordisp thunks subtract from `this`
};
// (The CThread as bytes: a base class with a vtable of its own is moved in
// front of the bases without one.)
template <typename Object>
struct CompleteThreadObject : Object, ThreadVtordisp, msvc6::ObjectBytes<CThread> {};
static_assert(sizeof(CompleteThreadObject<CMessagedThread>) == 0x34);
static_assert(sizeof(CompleteThreadObject<CGameAppDraw>) == 0x70);
static_assert(offsetof(CompleteThreadObject<CMessagedThread>, bytes) == 0x0c);
static_assert(offsetof(CompleteThreadObject<CGameAppDraw>, bytes) == 0x48);

// MSVC passes these classes' own functions not the object but a place in
// it, which lies in a complete object of exactly that class at one of its
// virtual bases. In an object of a derived class something else may be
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

// The CThread part of a complete object of exactly Object.
template <typename Object>
CThread* ThreadPartOf(Object* object) {
    return static_cast<msvc6::ObjectBytes<CThread>&>(static_cast<CompleteThreadObject<Object>&>(*object)).get();
}
template <typename Object>
ThreadThis<Object>* ThreadPlace(Object* object) {
    return &static_cast<ThreadThis<Object>&>(static_cast<CWin32Handle&>(*ThreadPartOf(object)));
}
template <typename Object>
ThreadOverrideThis<Object>* ThreadOverridePlace(Object* object) {
    return &static_cast<ThreadOverrideThis<Object>&>(*ThreadPartOf(object));
}
template <typename Object>
Object* ObjectFromThread(ThreadOverrideThis<Object>* self) {
    return &static_cast<Object&>(static_cast<CompleteThreadObject<Object>&>(msvc6::ObjectBytes<CThread>::Of(*self)));
}
template <typename Object>
Object* ObjectFromThread(ThreadThis<Object>* self) {
    return &static_cast<Object&>(static_cast<CompleteThreadObject<Object>&>(
        msvc6::ObjectBytes<CThread>::Of(*ObjectOfHandle<CThread>(self))));
}

// The virtual-base table at `address` in S3.EXE (vbtables:: holds the
// addresses as numbers).
inline const std::int32_t* VbtableAt(std::uint32_t address) {
    return reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(address));
}

// The virtual base `entry` of the vbtable that the vbptr at `vbptr` points
// to (1: the CThread part, 2: the CMessageQueue part; the table is read at
// every call, as the original does), and the vtordisp dword just before it.
template <typename Part>
Part* VirtualBase(const std::int32_t* const* vbptr, int entry) {
    return reinterpret_cast<Part*>(reinterpret_cast<std::uintptr_t>(vbptr) + (*vbptr)[entry]);
}
inline std::int32_t& Vtordisp(const std::int32_t* const* vbptr, int entry) {
    return *reinterpret_cast<std::int32_t*>(reinterpret_cast<std::uintptr_t>(vbptr) + (*vbptr)[entry] -
                                            sizeof(std::int32_t));
}

#pragma pack(pop)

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

namespace s3re::watcom {
// The bags' vtables (the bag's own, and its list part's).
template <>
inline void StoreOriginalVtable(game::framework::CWaitableBag* self) {
    WCPtrSList<game::framework::CWaitable>* const list = self;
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
inline bool ListedObject<game::framework::CGameThread>::Same(game::framework::CGameThread& a,
                                                             game::framework::CGameThread& b) {
    return a.Equal(&b) != 0;  // Win32::CThread::operator== 0x60ec00
}
}  // namespace s3re::watcom

static_assert(sizeof(s3re::game::framework::CWaitableBag) == 0x1c);
static_assert(sizeof(s3re::game::framework::CGameThreadBag) == 0x1c);
static_assert(offsetof(s3re::game::framework::CWaitableBag, last) == 0x0c);  // (the list part is at +0x04)
