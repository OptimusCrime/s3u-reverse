// Menus::CNetThread (Dirk\MenuNetThread.cpp; RTTI; vtables 0x6572fc and,
// for its handle part at +4, 0x6572f0), the network thread of the
// multiplayer menus, and the FTP download thread's destructor; wip/net-r15.
// thiscall (ECX = the object) unless noted.
//
// Fields (MenuNetThread below): +0x44 the CMenuSharedData, +0x48 the
// CNetSession, +0x50 a CWin32WaitableBag<CWin32Waitable> (its list at +0x54),
// +0x6c a Win32::CTimer, +0x70 a DirectX::CRunningSession (0x60 bytes, its
// std::string at +0xc0), std::strings at +0xd0 and +0xe0, +0xf0 a flag,
// +0xf4 a countdown and +0xf8 a time for PollSession.
//
// Menus::CNetThread::CNetThread (0x0045eee0): (session, shared, flag) ret
//   0xc: CGameThread::CGameThread 0x5b5f60; +0x48 = session, +0x44 =
//   shared, +0x4c = 0; the bag: CObject::CObject 0x610320 on +0x50, the
//   list constructor 0x4639e0(0, 0) on +0x54, the vtables 0x657344, then
//   0x65733c / 0x65732c, +0x58 = 0x7f; +0x6c = 0; NetSession::Init_5bb040
//   on +0x70; the string at +0xd0 empty with the allocator byte flag; the
//   one at +0xe0: allocator byte flag, _Tidy(false); +0xf0 = flag, +0xf4 =
//   -1; timeGetTime twice, +0xf8 = the second; the vtables; +0x6c = new
//   CTimer(0) (0x30 bytes, 0x60cc70), when that is null ThrowOutOfMemory(
//   "lpTimer", MenuNetThread.cpp, 83). EAX = this.
// Menus::CNetThread::~CNetThread (0x0045f170; ECX = the handle part, the
//   object + 4): the vtables; the timer (+0x6c), if any, deleted (its +4
//   part's slot 0 with 1); the strings at +0xe0, +0xd0, +0xc0 destroyed as
//   inlined (erase(), _Tidy(true)); the bag: while its list (+0x54) has a
//   last link, Menu_RemoveWaitable 0x462ff0(0) and the waitable it returns,
//   if any, deleted (its +4 part's slot 0 with 1); clearAndDestroy
//   0x60b560; the list's vtable 0x657354 and its base destructor 0x462f80;
//   ~CObject 0x610330 on the bag; ~CGameThread 0x5b60a0 on the handle part.
//   EAX: ~CGameThread's.
// Menus::CNetThread::OnStart (0x0045f380, slot 4; was vf04):
//   CGameThread::OnStart 0x5b6160; the timer (+0x6c): Create(0, 0, 0)
//   0x60d040, StartPeriodic(500) 0x60d3a0; holding the shared data's lock
//   (GetLock 0x4672d0, CLock 0x60da00 / 0x60da20): two links appended to
//   the bag's list (+0x54): the shared data's first dword, then the timer
//   (each link 8 bytes from the list's allocator +0x10, a __fastcall with
//   ECX = 8, or operator new: {0, element}, WCIsvList::insert 0x60b430,
//   list +8 = the link; none: the error hook 0x59f200); then with +0xf0 set
//   Menus::CNetThread::EnterSession 0x460e80; DebugLog "Menus::CNetThread: Initialisierung
//   abgeschlossen". EAX: Execute ignores it.
// Menus::CNetThread::PollSession (0x004625e0; was Menu_sub_4625e0): reads
//   the shared data's requested state (+8) under its lock (Lock 0x467290 /
//   Unlock 0x4672b0); in states 4 and 5 (join, create): when the countdown
//   +0xf4 is above 0, or 2,500 ms have passed since +0xf8 (timeGetTime),
//   +0xf8 = timeGetTime(), the countdown drops by one (not below 0) and
//   CNetSession::SendAliveToPlayers 0x4715b0 runs on the session (+0x48). EAX: the caller ignores it.
// DirectX::CRunningSession's copy constructor (0x0045ffd0; was
//   Menu_sub_45ffd0): (other) ret 4: the first 0x50 bytes copied; the
//   string at +0x50 built empty with the low byte of `other`'s address as
//   its allocator byte (the allocator argument shares that stack slot),
//   then assign(other +0x50, 0, npos) inlined. EAX = this.
// Menus::priv::CFTPThread::~CFTPThread (0x00466280; ECX = the thread part,
//   the object + 0xac): the strings at part - 0x18, - 0x6c (its _Tidy
//   inlined) and - 0x7c destroyed (erase 0x407b10, _Tidy 0x402170); the
//   vectors at part - 0x40 (vtable 0x657170, ~WCBareVectorBase<uint>
//   0x458590) and - 0x5c (vtable 0x655a24, ~WCBareVectorBase<String>
//   0x414770) in between; ~CInternetHandle 0x618560 on part - 0x94 and
//   - 0xa4; ~CMessagedThread 0x60f340 on part - 0x9c. EAX: its.
//
// Known difference (as everywhere): the original's EH frames free what a
// throwing constructor leaves (operator new blocks, the parts built so far);
// ours don't. Only on the way to a fatal error.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void NoOp();  // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall WCIsvList_Insert(void* self, void*,
                                          std::uint32_t node);       // game/framework/framework_small.cpp
void* __fastcall DirectX_CGameThread_Construct(void* self, void*);   // game/framework/win32_thread_members.cpp
void* __fastcall Win32_CObject_Construct(void* self, void*);         // game/framework/win32_classes.cpp
std::uint32_t __fastcall NetSession_Init_5bb040(void* self, void*);  // game/framework/framework_helpers.cpp
::s3re::game::framework::CTimer* __fastcall Win32_CTimer_Construct(
    ::s3re::game::framework::CTimer* self, void*, std::uint32_t resolution);  // game/framework/win32_timer.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
std::uint32_t __fastcall Menu_RemoveWaitable(std::uintptr_t self, void*,
                                             std::uint32_t key);  // game/net/net_small.cpp
void __fastcall Win32_CObject_Destroy(void* self, void*);         // game/framework/win32_classes.cpp
std::uint32_t __fastcall DirectX_CGameThread_Destroy(void* self,
                                                     void*);  // game/framework/win32_thread_destructors.cpp
std::uint32_t __fastcall DirectX_CGameThread_OnStart(void* self, void*);   // game/framework/directx_com_start.cpp
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);  // game/framework/win32_locks.cpp
void* __fastcall CMenuSharedData_GetLock(::s3re::game::MenuSharedData*, void*);  // game/net/menu_shared_data.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);                 // game/framework/win32_locks.cpp
std::uint32_t __fastcall MenuCNetThread_EnterSession(std::uint32_t self,
                                                     void*);  // game/net/menu_net_thread_enter.cpp
std::uint32_t __fastcall CMenuSharedData_Lock(::s3re::game::MenuSharedData*,
                                              void*);  // game/net/menu_shared_data.cpp
std::uint32_t __fastcall CMenuSharedData_Unlock(::s3re::game::MenuSharedData*,
                                                void*);  // game/net/menu_shared_data.cpp
std::uint32_t __fastcall CNetSession_SendAliveToPlayers(std::uintptr_t self,
                                                        void*);  // game/net/net_session_send_alive.cpp
std::uint32_t __fastcall Win32_CTimer_Create(framework::TimerFields* self, void*, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c);  // game/framework/win32_timer_queue.cpp
std::uint32_t __fastcall Win32_CTimer_StartPeriodic(framework::TimerFields* self, void*,
                                                    std::uint32_t ms);  // game/framework/win32_timer_queue.cpp
}  // namespace s3re::game
namespace s3re::watcom {
struct AllocatingSList;
struct IsvSList;
struct SListObject;
AllocatingSList* __fastcall SListConstructor_4639e0(AllocatingSList* self, void*, std::uint32_t allocate,
                                                    std::uint32_t deallocate);   // watcom/list_iterators.cpp
std::uint32_t __fastcall WCIsvSListBase_ClearAndDestroy(IsvSList* self, void*);  // watcom/isv_slist.cpp
std::uint32_t __fastcall SListDestructor_462f80(SListObject* self, void*);       // watcom/slist_destructors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uintptr_t kGameThreadConstruct = 0x005b5f60;  // DirectX::CGameThread::CGameThread (ours)
constexpr std::uintptr_t kGameThreadDestroy = 0x005b60a0;    // DirectX::CGameThread::~CGameThread (ours)
constexpr std::uintptr_t kGameThreadOnStart = 0x005b6160;    // DirectX::CGameThread::OnStart (ours)
constexpr std::uintptr_t kObjectConstruct = 0x00610320;      // Win32::CObject::CObject (ours)
constexpr std::uintptr_t kObjectDestroy = 0x00610330;        // Win32::CObject::~CObject (ours)
constexpr std::uintptr_t kWaitableListConstruct = 0x004639e0;  // WCPtrListBase<CWin32Waitable, ...> (ours)
constexpr std::uintptr_t kWaitableListBaseDestroy = 0x00462f80;  // its base's destructor (ours)
constexpr std::uintptr_t kRunningSessionInit = 0x005bb040;   // NetSession::Init_5bb040 (ours)
constexpr std::uintptr_t kTimerConstruct = 0x0060cc70;       // Win32::CTimer::CTimer (ours)
constexpr std::uintptr_t kTimerCreate = 0x0060d040;          // Win32::CTimer::Create (ours)
constexpr std::uintptr_t kTimerStartPeriodic = 0x0060d3a0;   // Win32::CTimer::StartPeriodic (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;     // Win32::ThrowOutOfMemory (ours)
constexpr std::uintptr_t kGetLock = 0x004672d0;              // CMenuSharedData::GetLock (ours)
constexpr std::uintptr_t kLockConstruct = 0x0060da00;        // Win32::CLock::CLock (ours)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;          // Win32::CLock::~CLock (ours)
constexpr std::uintptr_t kSharedLock = 0x00467290;           // CMenuSharedData::Lock (ours)
constexpr std::uintptr_t kSharedUnlock = 0x004672b0;         // CMenuSharedData::Unlock (ours)
constexpr std::uintptr_t kListInsert = 0x0060b430;           // WCIsvList::insert (ours)
constexpr std::uintptr_t kListClearAndDestroy = 0x0060b560;  // WCIsvSListBase::clearAndDestroy (ours)
constexpr std::uintptr_t kErrorHook = 0x0059f200;            // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kRemoveWaitable = 0x00462ff0;       // Menu_RemoveWaitable (ours)
constexpr std::uintptr_t kMenu460e80 = 0x00460e80;           // Menus::CNetThread::EnterSession (ours)
constexpr std::uintptr_t kSessionPoll = 0x004715b0;          // CNetSession::SendAliveToPlayers (ours)
constexpr std::uintptr_t kStringErase = 0x00407b10;          // std::string::erase (ours)
constexpr std::uintptr_t kStringTidy = 0x00402170;           // std::string::_Tidy (ours)
constexpr std::uintptr_t kUIntVectorDestroy = 0x00458590;    // ~WCBareVectorBase<unsigned int> (ours)
constexpr std::uintptr_t kStringVectorDestroy = 0x00414770;  // ~WCBareVectorBase<String> (ours)
constexpr std::uintptr_t kInternetHandleDestroy = 0x00618560;  // Win32::CInternetHandle::~CInternetHandle (ours)
constexpr std::uintptr_t kMessagedThreadDestroy = 0x0060f340;  // Win32::CMessagedThread::~CMessagedThread (ours)


constexpr std::uint32_t kTimerBytes = 0x30;
constexpr std::uint32_t kLineTimer = 83;            // MenuNetThread.cpp line of the timer's VERIFY
constexpr std::uint32_t kTimerPeriodMs = 500;
constexpr std::uint32_t kListInitial = 0x7f;        // the list's +4 after the constructor
constexpr std::uint32_t kLinkBytes = 8;
constexpr std::uint32_t kStateJoin = 4;             // CMenuSharedData +8 (requested state)
constexpr std::uint32_t kStateCreate = 5;
constexpr std::int32_t kPollIntervalMs = 2500;
constexpr std::uint32_t kRunningSessionPlainBytes = 0x50;  // CRunningSession: the bytes before its string
constexpr std::uint32_t kHandlePart = 4;

#pragma pack(push, 1)
struct MenuNetThread {
    std::uint32_t vtable;           // +0x00
    std::uint32_t handle_vtable;    // +0x04 the CWin32Handle part
    std::uint8_t unk008[0x44 - 0x08];
    std::uint32_t shared;           // +0x44 the CMenuSharedData
    std::uint32_t session;          // +0x48 the CNetSession
    std::uint32_t unk04c;           // +0x4c
    std::uint32_t bag_vtable;       // +0x50 a CWin32WaitableBag<CWin32Waitable>
    std::uint32_t list_vtable;      // +0x54 its WCPtrSList
    std::uint32_t list_04;          // +0x58
    std::uint32_t list_last;        // +0x5c the list's last link
    std::uint32_t list_count;       // +0x60
    std::uint32_t list_allocator;   // +0x64 (__fastcall size)
    std::uint32_t list_deallocator;  // +0x68
    std::uint32_t timer;            // +0x6c a Win32::CTimer
    std::uint8_t running_session[0x50];  // +0x70 a DirectX::CRunningSession (0x60 bytes)
    String session_name;            // +0xc0 its string
    String text_d0;                 // +0xd0
    String text_e0;                 // +0xe0
    std::uint8_t start_flag;        // +0xf0 OnStart calls Menus::CNetThread::EnterSession 0x460e80
    std::uint8_t unk0f1[3];
    std::int32_t poll_countdown;    // +0xf4 PollSession: polls left without waiting
    std::uint32_t poll_time;        // +0xf8 PollSession: the last poll
};
#pragma pack(pop)
static_assert(offsetof(MenuNetThread, shared) == 0x44);
static_assert(offsetof(MenuNetThread, bag_vtable) == 0x50);
static_assert(offsetof(MenuNetThread, list_allocator) == 0x64);
static_assert(offsetof(MenuNetThread, timer) == 0x6c);
static_assert(offsetof(MenuNetThread, session_name) == 0xc0);
static_assert(offsetof(MenuNetThread, text_e0) == 0xe0);
static_assert(offsetof(MenuNetThread, poll_countdown) == 0xf4);
static_assert(offsetof(MenuNetThread, poll_time) == 0xf8);

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using AllocatorFn = std::uint32_t(__fastcall*)(std::uint32_t size);

MenuNetThread* AsThread(std::uintptr_t self) {
    return reinterpret_cast<MenuNetThread*>(self);
}
std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Call0(std::uintptr_t function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}
std::uint32_t Call1(std::uintptr_t function, std::uintptr_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(function)(self, nullptr, a);
}
// A deleting destructor through a part's vtable (slot 0 with 1).
void DeleteThroughPart(std::uint32_t part) {
    const std::uint32_t destructor = **reinterpret_cast<const std::uint32_t* const*>(part);
    Call1(destructor, part, 1);
}
std::uint32_t Now() {
    return g_importTimeGetTime.get()();
}

// 0x45f3de..0x45f41b (twice): a link holding `element` appended to the
// bag's list.
void AppendToList(MenuNetThread* thread, std::uint32_t element) {
    const std::uint32_t list = Address(&thread->list_vtable);
    std::uint32_t link = 0;
    if (thread->list_allocator != 0) {
        link = reinterpret_cast<AllocatorFn>(thread->list_allocator)(kLinkBytes);
    } else {
        link = Address(msvc6::GameOperatorNew(kLinkBytes));
    }
    if (link == 0) {
        S3RE_CALL_AS(kErrorHook, NoOp, Member0)(list, nullptr);
        return;
    }
    auto* const fields = reinterpret_cast<std::uint32_t*>(link);
    fields[0] = 0;
    fields[1] = element;
    S3RE_CALL(kListInsert, WCIsvList_Insert)(reinterpret_cast<void*>(static_cast<std::uintptr_t>(list)), nullptr,
                                             link);
    thread->list_last = link;
}

// erase() and the inlined _Tidy(true) (CFTPThread's string at - 0x6c).
void EraseAndTidyInline(String* s) {
    S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(s), nullptr, 0,
                                                 msvc6::detail::Npos());
    if (s->ptr != nullptr) {
        msvc6::detail::Release(s->ptr);
    }
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

// erase() and _Tidy(true) through their out-of-line members.
void EraseAndTidy(String* s) {
    S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(s), nullptr, 0,
                                                 msvc6::detail::Npos());
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(s), nullptr, 1);
}

}  // namespace

// Purpose: Constructs the menu's network thread (session, shared menu data,
// and whether it starts by refreshing the connection list, probably).
std::uint32_t __fastcall MenuCNetThread_Construct(std::uintptr_t self, void*, std::uint32_t session,
                                                  std::uint32_t shared, std::uint32_t flag) {
    MenuNetThread* const thread = AsThread(self);
    const auto flagByte = static_cast<std::uint8_t>(flag);
    S3RE_CALL(kGameThreadConstruct, DirectX_CGameThread_Construct)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr);
    thread->session = session;
    thread->shared = shared;
    thread->unk04c = 0;
    S3RE_CALL(kObjectConstruct, Win32_CObject_Construct)(&thread->bag_vtable, nullptr);
    S3RE_CALL(kWaitableListConstruct, watcom::SListConstructor_4639e0)(
        reinterpret_cast<watcom::AllocatingSList*>(&thread->list_vtable), nullptr, 0, 0);
    thread->list_vtable = vtables::kWaitablePtrSListBase;
    thread->bag_vtable = vtables::kCWin32WaitableBag;
    thread->list_vtable = vtables::kWaitablePtrSList;
    thread->list_04 = kListInitial;
    thread->timer = 0;
    S3RE_CALL(kRunningSessionInit, NetSession_Init_5bb040)(thread->running_session, nullptr);
    thread->text_d0.ptr = nullptr;
    thread->text_d0.allocator = flagByte;
    thread->text_d0.len = 0;
    thread->text_d0.res = 0;
    framework::MakeEmpty(&thread->text_e0, flagByte);
    thread->start_flag = flagByte;
    thread->poll_countdown = -1;
    Now();  // (the original calls timeGetTime twice and keeps the second)
    thread->poll_time = Now();
    thread->vtable = vtables::kMenuCNetThread;
    thread->handle_vtable = vtables::kMenuCNetThread_sub4;
    void* const block = msvc6::GameOperatorNew(kTimerBytes);
    const std::uint32_t timer = block != nullptr ? Address(S3RE_CALL(kTimerConstruct, Win32_CTimer_Construct)(
                                                       reinterpret_cast<framework::CTimer*>(block), nullptr, 0))
                                                 : 0;
    thread->timer = timer;
    if (timer == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpTimer, texts::kMenuNetThreadFile,
                                                             kLineTimer);
    }
    return static_cast<std::uint32_t>(self);
}

// Purpose: Destroys the menu's network thread (timer, texts, the objects it
// waits for, then the game thread).
std::uint32_t __fastcall MenuCNetThread_Destroy(std::uintptr_t part, void*) {
    MenuNetThread* const thread = AsThread(part - kHandlePart);
    thread->vtable = vtables::kMenuCNetThread;
    thread->handle_vtable = vtables::kMenuCNetThread_sub4;
    if (thread->timer != 0) {
        DeleteThroughPart(thread->timer + 4);
    }
    framework::EraseAndFree(&thread->text_e0);
    framework::EraseAndFree(&thread->text_d0);
    framework::EraseAndFree(&thread->session_name);
    const std::uint32_t bag = Address(&thread->bag_vtable);
    const std::uint32_t list = Address(&thread->list_vtable);
    thread->bag_vtable = vtables::kCWin32WaitableBag;
    thread->list_vtable = vtables::kWaitablePtrSList;
    while (thread->list_last != 0) {
        const std::uint32_t waitable = S3RE_CALL(kRemoveWaitable, Menu_RemoveWaitable)(list, nullptr, 0);
        if (waitable != 0) {
            DeleteThroughPart(waitable + 4);
        }
    }
    S3RE_CALL(kListClearAndDestroy, watcom::WCIsvSListBase_ClearAndDestroy)(
        reinterpret_cast<watcom::IsvSList*>(static_cast<std::uintptr_t>(list)), nullptr);
    const std::uint32_t base = bag != 0 ? list : 0;  // (the compiler's null-checked adjustment)
    *reinterpret_cast<std::uint32_t*>(base) = vtables::kWaitableValListBase_Menu;
    S3RE_CALL(kWaitableListBaseDestroy, watcom::SListDestructor_462f80)(
        reinterpret_cast<watcom::SListObject*>(static_cast<std::uintptr_t>(base)), nullptr);
    S3RE_CALL(kObjectDestroy, Win32_CObject_Destroy)(reinterpret_cast<void*>(static_cast<std::uintptr_t>(bag)),
                                                     nullptr);
    return S3RE_CALL(kGameThreadDestroy, DirectX_CGameThread_Destroy)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(part)), nullptr);
}

// Purpose: Starts the menu's network thread: a 500 ms timer and the objects
// it waits for (the shared data's event and the timer).
std::uint32_t __fastcall MenuCNetThread_OnStart(std::uintptr_t self, void*) {
    MenuNetThread* const thread = AsThread(self);
    S3RE_CALL(kGameThreadOnStart, DirectX_CGameThread_OnStart)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr);
    S3RE_CALL_AS(kTimerCreate, Win32_CTimer_Create, Member3)(thread->timer, nullptr, 0, 0, 0);
    S3RE_CALL_AS(kTimerStartPeriodic, Win32_CTimer_StartPeriodic, Member1)(thread->timer, nullptr, kTimerPeriodMs);
    std::uint32_t lock = 0;  // a Win32::CLock on the stack
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(
        &lock, nullptr,
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Address(S3RE_CALL(kGetLock, CMenuSharedData_GetLock)(
            reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr)))));
    __try {
        AppendToList(thread, *reinterpret_cast<const std::uint32_t*>(thread->shared));  // raw-ok: CMenuSharedData +0
        AppendToList(thread, thread->timer);
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 0
            S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
        }
    }
    S3RE_CALL(kLockDestroy, Win32_CLock_Destroy)(&lock, nullptr);
    if (thread->start_flag != 0) {
        S3RE_CALL(kMenu460e80, MenuCNetThread_EnterSession)(self, nullptr);
    }
    GameDebugLog(texts::kMenuNetThreadInitDone);
    return 0;
}

// Purpose: While a game is being joined or created, keeps the session
// polled (at once while the countdown lasts, then every 2.5 seconds).
std::uint32_t __fastcall MenuCNetThread_PollSession(std::uintptr_t self, void*) {
    MenuNetThread* const thread = AsThread(self);
    S3RE_CALL(kSharedLock, CMenuSharedData_Lock)(
        reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr);
    const std::uint32_t state = *reinterpret_cast<const std::uint32_t*>(thread->shared + 8);  // raw-ok: CMenuSharedData +8
    S3RE_CALL(kSharedUnlock, CMenuSharedData_Unlock)(
        reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(thread->shared)), nullptr);
    if (state != kStateJoin && state != kStateCreate) {
        return 0;
    }
    if (thread->poll_countdown <= 0 && static_cast<std::int32_t>(Now() - thread->poll_time) < kPollIntervalMs) {
        return 0;
    }
    thread->poll_time = Now();
    const std::int32_t left = thread->poll_countdown - 1;
    thread->poll_countdown = left < 0 ? 0 : left;
    return S3RE_CALL(kSessionPoll, CNetSession_SendAliveToPlayers)(thread->session, nullptr);
}

// Purpose: Copies a running-session record (a session found in the
// network: plain data and its name string).
std::uint32_t __fastcall RunningSession_Copy(std::uintptr_t self, void*, std::uint32_t other) {
    std::memcpy(reinterpret_cast<void*>(self), reinterpret_cast<const void*>(other), kRunningSessionPlainBytes);
    auto* const name = reinterpret_cast<String*>(self + kRunningSessionPlainBytes);
    name->allocator = static_cast<std::uint8_t>(other);  // the allocator argument's stack slot
    name->ptr = nullptr;
    name->len = 0;
    name->res = 0;
    // (the original inlines assign(other, 0, npos) with the literal -1)
    msvc6::String_AssignSubstr(name, nullptr, reinterpret_cast<const String*>(other + kRunningSessionPlainBytes), 0,
                               0xFFFFFFFFu);
    return static_cast<std::uint32_t>(self);
}

// Purpose: Destroys the FTP download thread's own parts (its texts, lists
// and internet handles), then the messaged thread.
std::uint32_t __fastcall CFTPThread_Destroy(std::uintptr_t part, void*) {
    EraseAndTidy(reinterpret_cast<String*>(part - 0x18));
    *reinterpret_cast<std::uint32_t*>(part - 0x40) = vtables::kWCVectorBase_uint;
    Call0(kUIntVectorDestroy, part - 0x40);
    *reinterpret_cast<std::uint32_t*>(part - 0x5c) = vtables::kWCVectorBase_String;
    Call0(kStringVectorDestroy, part - 0x5c);
    EraseAndTidyInline(reinterpret_cast<String*>(part - 0x6c));
    EraseAndTidy(reinterpret_cast<String*>(part - 0x7c));
    Call0(kInternetHandleDestroy, part - 0x94);
    Call0(kInternetHandleDestroy, part - 0xa4);
    return Call0(kMessagedThreadDestroy, part - 0x9c);
}

S3RE_HOOK(0x0045eee0, MenuCNetThread_Construct, Member3, Original_MenuCNetThread_Construct, MenuCNetThread_Construct);
S3RE_HOOK(0x0045f170, MenuCNetThread_Destroy, Member0, Original_MenuCNetThread_Destroy, MenuCNetThread_Destroy);
S3RE_HOOK(0x0045f380, MenuCNetThread_OnStart, Member0, Original_MenuCNetThread_OnStart, MenuCNetThread_OnStart);
S3RE_HOOK(0x004625e0, MenuCNetThread_PollSession, Member0, Original_MenuCNetThread_PollSession,
          MenuCNetThread_PollSession);
S3RE_HOOK(0x0045ffd0, RunningSession_Copy, Member1, Original_RunningSession_Copy, RunningSession_Copy);
S3RE_HOOK(0x00466280, CFTPThread_Destroy, Member0, Original_CFTPThread_Destroy, CFTPThread_Destroy);

// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the object at kThis in a random buffer,
// callees recording stubs; the strings empty or sharing buffers in the test
// buffer (count 4..0xfd, so nothing frees a test buffer; erase gives a shared
// string its own heap copy, which _Tidy frees again). Compared: EAX, the
// calls, the whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uint32_t kDebugLog = 0x00428720;
constexpr std::size_t kShared = 0x2c00;   // the CMenuSharedData
constexpr std::size_t kTexts = 0x2d00;    // string buffers (0x100 bytes)
constexpr std::size_t kObjects = 0x2e00;  // the timer / waitables (their +4 parts with the fake vtable)
constexpr std::size_t kFlags = 0x2f00;    // per-case choices read by the effects
constexpr std::size_t kOther = 0x3000;    // another record / an operator new block

std::uint8_t* Buffer() {
    return reinterpret_cast<std::uint8_t*>(kit::Current().base);
}

std::uint32_t g_fakeNow = 0;
std::uint32_t __stdcall FakeTimeGetTime() {
    return g_fakeNow++;
}

// A string at `at`: empty, or sharing one of four buffers in kTexts.
void PutString(test::Rng& r, std::uint8_t* b, std::size_t at) {
    kit::Put(b, at + 4, 0);
    kit::Put(b, at + 8, 0);
    kit::Put(b, at + 12, 0);
    if (r.Chance(1, 3)) {
        return;
    }
    const std::size_t text = kTexts + 0x40 * r.Below(4);
    // The count byte: at least 4, as up to three strings share a buffer and
    // each erase drops one reference (at 0 the next would free the buffer).
    b[text] = static_cast<std::uint8_t>(r.Range(4, 0xfd));
    const std::uint32_t length = r.Below(30);
    for (std::uint32_t i = 0; i < length; ++i) {
        b[text + 1 + i] = static_cast<std::uint8_t>('a' + r.Below(26));
    }
    b[text + 1 + length] = 0;
    kit::Link(b, at + 4, text + 1);
    kit::Put(b, at + 8, length);
    kit::Put(b, at + 12, length + r.Below(8));
}

std::uint32_t Effects(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t& flags = *reinterpret_cast<std::uint32_t*>(Buffer() + kFlags);
    switch (call.callee) {
    case msvc6::kOperatorNew:
        return (flags & 3) == 0 ? 0 : static_cast<std::uint32_t>(kit::Current().base + kOther);
    case kTimerConstruct:
        return (flags & 0xc) == 0 ? 0 : call.self ^ 0x40;
    case kRemoveWaitable: {
        std::uint32_t& left = *reinterpret_cast<std::uint32_t*>(Buffer() + kFlags + 4);
        if (left == 0) {
            *reinterpret_cast<std::uint32_t*>(Buffer() + kThis + 0x5c) = 0;  // the list is empty now
            return 0;
        }
        --left;
        return (flags >> (left & 15)) & 1 ? 0 : static_cast<std::uint32_t>(kit::Current().base + kObjects + 0x10);
    }
    default:
        return call.callee ^ call.self;
    }
}

std::uint32_t AllocatorEffect(const kit::Call& call, const std::uint32_t* raw) {
    if (call.callee == kit::kVirtualId + 4 * 4) {  // (the list's allocator: a this-call stub, ECX = the size)
        return (call.self & 1) == 0 && (*reinterpret_cast<std::uint32_t*>(Buffer() + kFlags) & 0x10) != 0
                   ? 0
                   : static_cast<std::uint32_t>(kit::Current().base + kOther + 0x20);
    }
    return Effects(call, raw);
}

void ConstructSetup(test::Rng& r, std::uint8_t* b) {
    kit::Put(b, kFlags, r.Next32());
    g_fakeNow = r.Next32();
}

void DestroySetup(test::Rng& r, std::uint8_t* b) {
    kit::Put(b, kFlags, r.Next32());
    kit::Put(b, kFlags + 4, r.Below(5));
    if (r.Chance(1, 4)) {
        kit::Put(b, kThis + 0x6c, 0);
    } else {
        kit::Link(b, kThis + 0x6c, kObjects);
    }
    kit::FakeObject(b, kObjects + 4);
    kit::FakeObject(b, kObjects + 0x14);
    kit::Put(b, kThis + 0x5c, r.Chance(1, 4) ? 0 : 1);
    for (const std::size_t at : {0xc0u, 0xd0u, 0xe0u}) {
        PutString(r, b, kThis + at);
    }
}

void OnStartSetup(test::Rng& r, std::uint8_t* b) {
    kit::Put(b, kFlags, r.Next32());
    kit::Link(b, kThis + 0x44, kShared);
    b[kThis + 0xf0] = r.Chance(1, 2) ? 0 : 1;  // raw-ok: test setup
    // The list's allocator: none, or the fake vtable's slot 4 (a this-call
    // stub without stack arguments: ECX = the size).
    kit::Put(b, kThis + 0x64, r.Chance(1, 2) ? 0 : (*reinterpret_cast<const std::uint32_t*>(b + kit::kVtable + 4 * 4)));
}

void PollSetup(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kThis + 0x44, kShared);
    kit::Put(b, kShared + 8, r.Chance(2, 3) ? 4 + r.Below(2) : r.Below(8));
    kit::Put(b, kThis + 0xf4, static_cast<std::uint32_t>(r.Range(-3, 3)));
    const std::uint32_t now = r.Next32();
    g_fakeNow = now;
    kit::Put(b, kThis + 0xf8, now - static_cast<std::uint32_t>(2500 + r.Range(-5, 5) * (r.Chance(1, 4) ? 0x10000000 : 1)));
}

void CopySetup(test::Rng& r, std::uint8_t* b) {
    PutString(r, b, kOther + 0x50);
    PutString(r, b, kThis + 0x50);
}

void FtpSetup(test::Rng& r, std::uint8_t* b) {
    for (const std::size_t at : {0x18u, 0x6cu, 0x7cu}) {
        PutString(r, b, kThis - at);
    }
}

struct Functions {
    Member3 construct = &MenuCNetThread_Construct;
    Member0 destroy = &MenuCNetThread_Destroy;
    Member0 onStart = &MenuCNetThread_OnStart;
    Member0 poll = &MenuCNetThread_PollSession;
    Member1 copy = &RunningSession_Copy;
    Member0 ftp = &CFTPThread_Destroy;
};

template <typename Fn, typename Call>
void Pair(test::Context& ctx, const char* name, int cases, void (*setup)(test::Rng&, std::uint8_t*), Fn original,
          Fn ours, Call call, kit::Effect effect = Effects, std::uint32_t eaxMask = 0xffffffffu) {
    kit::Compare(
        ctx, name, cases, setup, [&](std::uintptr_t base, test::Rng& r) { return call(original, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, eaxMask, effect);
}

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    const auto m0 = [](Member0 fn, std::uintptr_t base, test::Rng&) { return fn(base + kThis, nullptr); };
    const std::uint32_t fake = Address(reinterpret_cast<const void*>(&FakeTimeGetTime));
    test::PatchBytes(g_importTimeGetTime.address(), &fake, 4);
    {
        kit::Stubs stubs;
        stubs.This<kGameThreadConstruct, 0>()
            .This<kObjectConstruct, 0>()
            .This<kWaitableListConstruct, 2>()
            .This<kRunningSessionInit, 0>()
            .This<kTimerConstruct, 1>()
            .Fast<kThrowOutOfMemory, 1>()
            .Cdecl<msvc6::kOperatorNew, 1>();
        Pair(ctx, "Menus::CNetThread::CNetThread", cases, ConstructSetup, Original_MenuCNetThread_Construct,
             f.construct, [](Member3 fn, std::uintptr_t base, test::Rng& r) {
                 return fn(base + kThis, nullptr, r.Next32(), r.Next32(), r.Next32()) - static_cast<std::uint32_t>(base);
             });
    }
    {
        kit::Stubs stubs;
        stubs.This<kRemoveWaitable, 1>()
            .This<kListClearAndDestroy, 0>()
            .This<kWaitableListBaseDestroy, 0>()
            .This<kObjectDestroy, 0>()
            .This<kGameThreadDestroy, 0>();
        Pair(ctx, "Menus::CNetThread::~CNetThread", cases, DestroySetup, Original_MenuCNetThread_Destroy, f.destroy,
             [](Member0 fn, std::uintptr_t base, test::Rng&) { return fn(base + kThis + 4, nullptr); });
    }
    {
        kit::Stubs stubs;
        stubs.This<kGameThreadOnStart, 0>()
            .This<kTimerCreate, 3>()
            .This<kTimerStartPeriodic, 1>()
            .This<kGetLock, 0>()
            .This<kLockConstruct, 1>()
            .This<kLockDestroy, 0>()
            .This<kListInsert, 1>()
            .This<kMenu460e80, 0>()
            .Cdecl<kDebugLog, 1>()
            .Cdecl<msvc6::kOperatorNew, 1>();
        // EAX: what DebugLog (a bare ret) leaves; Execute ignores it.
        Pair(ctx, "Menus::CNetThread::OnStart", cases, OnStartSetup, Original_MenuCNetThread_OnStart, f.onStart, m0,
             AllocatorEffect, 0);
    }
    {
        kit::Stubs stubs;
        stubs.This<kSharedLock, 0>().This<kSharedUnlock, 0>().This<kSessionPoll, 0>();
        Pair(ctx, "Menus::CNetThread::PollSession", cases * 2, PollSetup, Original_MenuCNetThread_PollSession, f.poll,
             [](Member0 fn, std::uintptr_t base, test::Rng&) {
                 fn(base + kThis, nullptr);
                 return 0u;  // EAX: the caller ignores it
             });
    }
    Pair(ctx, "RunningSession copy", cases, CopySetup, Original_RunningSession_Copy, f.copy,
         [](Member1 fn, std::uintptr_t base, test::Rng&) {
             return fn(base + kThis, nullptr, static_cast<std::uint32_t>(base + kOther));
         });
    {
        kit::Stubs stubs;
        stubs.This<kUIntVectorDestroy, 0>()
            .This<kStringVectorDestroy, 0>()
            .This<kInternetHandleDestroy, 0>()
            .This<kMessagedThreadDestroy, 0>();
        Pair(ctx, "CFTPThread::~CFTPThread", cases, FtpSetup, Original_CFTPThread_Destroy, f.ftp, m0);
    }
    test::UnpatchBytes(g_importTimeGetTime.address());
}

// Wrong: the countdown may go below 0.
std::uint32_t __fastcall WrongPoll(std::uintptr_t self, void* edx) {
    const std::int32_t before = AsThread(self)->poll_countdown;
    const std::uint32_t result = MenuCNetThread_PollSession(self, edx);
    if (before <= 0 && AsThread(self)->poll_countdown == 0 && AsThread(self)->poll_time != 0) {
        AsThread(self)->poll_countdown = before - 1;
    }
    return result;
}
// Wrong: the timer appended before the shared data's waitable.
std::uint32_t __fastcall WrongOnStart(std::uintptr_t self, void* edx) {
    MenuNetThread* const thread = AsThread(self);
    const std::uint32_t shared = thread->shared;
    const std::uint32_t first = *reinterpret_cast<const std::uint32_t*>(shared);
    *reinterpret_cast<std::uint32_t*>(shared) = thread->timer;
    const std::uint32_t timer = thread->timer;
    thread->timer = first;
    MenuCNetThread_OnStart(self, edx);
    thread->timer = timer;
    *reinterpret_cast<std::uint32_t*>(shared) = first;
    return 0;
}
// Wrong: the copy's allocator byte taken from the other string.
std::uint32_t __fastcall WrongCopy(std::uintptr_t self, void* edx, std::uint32_t other) {
    RunningSession_Copy(self, edx, other);
    reinterpret_cast<String*>(self + kRunningSessionPlainBytes)->allocator =
        reinterpret_cast<const String*>(other + kRunningSessionPlainBytes)->allocator;
    return static_cast<std::uint32_t>(self);
}

}  // namespace

S3RE_TEST(MenuNetThread_MatchOriginal) {
    CompareAll(ctx, Functions{}, 300);
}

S3RE_TEST(MenuNetThread_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 3; ++k) {
        Functions wrong;
        switch (k) {
        case 0: wrong.poll = &WrongPoll; break;
        case 1: wrong.onStart = &WrongOnStart; break;
        default: wrong.copy = &WrongCopy; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 200);
        S3RE_EXPECT(probe.failures() > 0);
    }
}

}  // namespace s3re::game
