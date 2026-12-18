#pragma once

// The Win32 synchronization objects and the game's thread classes
// (Win32\Classes.cpp, DirectX\Gamebase.cpp, DirectX\Drawthread.cpp):
// CThread -> CGameThread -> CGameDrawThread; the logic, net and menu
// threads derive from these. Free of <windows.h>, so the simulation's
// headers can include it. Every struct is packed and checked.

#include "watcom/isv_slist.h"
#include "game/class_types.h"
#include "game/framework/virtuals.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

#pragma pack(push, 1)

// Win32::CObject: the root class (vtable only).
struct CObject {
    std::uint32_t vtable;  // +0x00

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CObject* Construct();
    void* CopyConstruct(const void* other);
    s3re::game::framework::CObject* DeletingDestroy(std::uint32_t flags);
    void Destroy();
    // </generated methods>
};
static_assert(sizeof(CObject) == 4);

// Win32::CWin32Handle: a Windows handle and whether the object owns it.
struct CWin32Handle {
    std::uint32_t vtable;  // +0x00
    std::uint32_t handle;  // +0x04
    std::uint32_t owned;   // +0x08 1: closed by Close (probably "close on destruction")

    HandleVirtuals& Virtual() { return *reinterpret_cast<HandleVirtuals*>(this); }

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Close();
    s3re::game::framework::CWin32Handle* Construct(std::uint32_t handle, std::uint32_t b);
    void Destroy();
    std::uint32_t Set(std::uint32_t handle, std::uint32_t owned);
    std::uint32_t GetHandle() const;
    // </generated methods>
};
static_assert(sizeof(CWin32Handle) == 0xc);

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

// Win32::CWin32Waitable (an object a thread can wait for): a CWin32Handle
// sub-object at +4.
struct CWaitable {
    std::uint32_t vtable;  // +0x00
    CWin32Handle handle;   // +0x04 (its vtable is the second vtable of the object)
    CWaitableBag* bag;     // +0x10 the objects waited for together with it, or null (owned;
                           //       ~CWin32Waitable 0x60bfe0 clears and deletes it)

    WaitableVirtuals& Virtual() { return *reinterpret_cast<WaitableVirtuals*>(this); }

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t IsSame(void* other);
    std::uint32_t Wait(std::uint32_t timeout, std::uint32_t throwOnTimeout);
    // </generated methods>
};
static_assert(offsetof(CWaitable, handle) == 0x04);
static_assert(offsetof(CWaitable, bag) == 0x10);

// Watcom's intrusive singly linked list as the framework uses it
// (WCPtrSList<T>: links of next + pointer; +8 the last link, its next the
// first; vtable slot 1 destroys a link, slot 2 compares two elements;
// watcom/isv_slist.cpp).
struct PtrSList : watcom::IsvSList {
    void* deallocator;  // +0x14 (probably)
};
static_assert(sizeof(PtrSList) == 0x18);

// Win32::CWin32WaitableBag: the objects a thread's loop waits for.
// A Win32::CObject (its constructor and destructor run on it).
struct CWaitableBag : CObject {
    PtrSList waitables;    // +0x04 of CWaitable*

    DestructorVirtuals& Virtual() { return *reinterpret_cast<DestructorVirtuals*>(this); }

    // <generated methods: python tools/class_methods.py gen>
    void CGameThread_Destructor();
    std::uint32_t MsgWaitFor(std::uint32_t timeout, std::uint32_t wakeMask);
    std::uint32_t WaitForDispatchingMessages(std::uint32_t queue, std::uint32_t timeout, std::uint32_t wakeMask);
    void Waitable_Destructor();
    // </generated methods>
};
static_assert(sizeof(CWaitableBag) == 0x1c);

// Win32::CEvent: a CWaitable whose handle is a Windows event.
struct CEvent : CWaitable {

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CEvent* Construct();
    void Create(std::uint32_t security, std::uint32_t manualReset, std::uint32_t initialState, const char* name);
    void Pulse();
    std::uint32_t Reset();
    std::uint32_t Set();
    // </generated methods>
};
static_assert(sizeof(CEvent) == 0x14);

// Win32::CThread: a CWaitable plus the thread's start parameters.
struct CThread : CWaitable {
    std::uint32_t threadId;  // +0x14 (PostThreadMessage 0x60f480 posts to it)
    std::uint32_t state;     // +0x18 1 after construction; Execute 0x60e2d0: 5 while OnStart runs, then
                             //       (state & ~1) | 2 for Main and OnExit, 0x12 when the body has ended
    std::uint32_t unk1c;   // +0x1c first constructor argument
    std::uint32_t unk20;   // +0x20 second constructor argument
    CThread* unk24;   // +0x24 the parent thread (CThread::Start's argument; HandleUnhandledException tells it)

    ThreadVirtuals& Virtual() { return *reinterpret_cast<ThreadVirtuals*>(this); }

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CThread* Construct(std::uint32_t a, std::uint32_t b);
    std::uint32_t Equal(const void* other);
    void HandleUnhandledException(std::uint32_t kind, void* exception);
    void OnStart();
    std::uint32_t SetPriority(std::uint32_t priority);
    std::uint32_t Start(s3re::game::framework::CThread* parameter);
    // </generated methods>
};
static_assert(offsetof(CThread, threadId) == 0x14);
static_assert(offsetof(CThread, unk1c) == 0x1c);
static_assert(offsetof(CThread, unk24) == 0x24);

// Win32::CMessagedThread: the part of a thread object that has its own
// message queue. Its CThread is a virtual base, found through the vbtable.
struct CMessagedThread {
    const std::int32_t* vbtable;  // +0x00
    CEvent* startedEvent;         // +0x04

    // <generated methods: python tools/class_methods.py gen>
    void* Construct(std::uint32_t a, std::uint32_t b, std::uint32_t mostDerived);
    std::uint32_t Post(std::uint32_t message, std::uint32_t wParam, std::uint32_t lParam);
    std::uint32_t Start(void* parent);
    // </generated methods>
};
static_assert(sizeof(CMessagedThread) == 8);

// DirectX::CGameThread (0x44 bytes): a thread whose Main calls Step until it
// is told to quit; stepping stops while the game's window is inactive.
struct CGameThread : CThread {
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

    GameThreadVirtuals& Virtual() { return *reinterpret_cast<GameThreadVirtuals*>(this); }

    // <generated methods: python tools/class_methods.py gen>
    void* Construct();
    std::uint32_t Main();
    std::uint32_t OnActivate(std::uint32_t active);
    void OnExit();
    void OnStart();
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
    CGameDrawer* drawer;        // +0x44 (made by slot 12, CreateDrawer)
    void* window;               // +0x48
    std::uint32_t frames;       // +0x4c Step count
    std::uint32_t full_redraw;  // +0x50 the next frame is drawn completely

    GameDrawThreadVirtuals& Virtual() { return *reinterpret_cast<GameDrawThreadVirtuals*>(this); }

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CGameDrawThread* Construct();
    std::uint32_t OnActivate(std::uint32_t active);
    void OnExit();
    void OnStart();
    std::uint32_t RequestFullRedraw();
    std::uint32_t StartWithWindow(void* window);
    std::uint32_t Step();
    // </generated methods>
};
static_assert(offsetof(CGameDrawThread, drawer) == 0x44);
static_assert(offsetof(CGameDrawThread, full_redraw) == 0x50);
static_assert(sizeof(CGameDrawThread) == 0x54);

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
#include "game/framework/object_methods.h"
#include "game/framework/messaged_thread_methods.h"
#include "game/framework/waitable_bag_methods.h"
