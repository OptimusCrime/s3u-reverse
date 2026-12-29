// Menus::CNetThread (Dirk\MenuNetThread.cpp; RTTI; vtables 0x6572fc and,
// for its handle part at +4, 0x6572f0), the network thread of the
// multiplayer menus, and the FTP download thread's destructor; wip/net-r15.
// thiscall (ECX = the object) unless noted.
//
// Fields (menus::CNetThread below): +0x44 the CMenuSharedData, +0x48 the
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

#include "game/framework/win32_internet_layout.h"
#include "msvc6/allocator_byte.h"
#include "system/clock.h"
#include "watcom/isv_slist.h"
#include "game/framework/waitable_bag.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/framework/game_new.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/framework/win32_timer.h"
#include "game/globals.h"
#include "game/net/ftp_thread_layout.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "game/framework/running_session.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
namespace s3re::game {
void __fastcall DirectX_CGameThread_OnStart(framework::CGameThread* self, void* edx);  // framework/directx_com_start.cpp
}  // namespace s3re::game
namespace s3re::watcom {
struct VectorBase;
}  // namespace s3re::watcom

namespace s3re::game {

void NoOp();  // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall WCIsvList_Insert(s3re::watcom::IsvSList* self, void*,
                                          s3re::watcom::SLink* node);       // game/framework/framework_small.cpp
s3re::game::framework::CObject* __fastcall Win32_CObject_Construct(s3re::game::framework::CObject* self, void*);         // game/framework/win32_classes.cpp
::s3re::game::framework::CTimer* __fastcall Win32_CTimer_Construct(
    ::s3re::game::framework::CTimer* self, void*, std::uint32_t resolution);  // game/framework/win32_timer.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
s3re::game::framework::CWin32Waitable* __fastcall Menu_RemoveWaitable(s3re::watcom::IsvSList* self, void*,
                                             std::uint32_t key);  // game/net/net_small.cpp
void __fastcall Win32_CObject_Destroy(s3re::game::framework::CObject* self, void*);         // game/framework/win32_classes.cpp
void __fastcall DirectX_CGameThread_Destroy(s3re::game::framework::CWin32Handle* self,
                                                     void*);  // game/framework/win32_thread_destructors.cpp
}  // namespace s3re::game
namespace s3re::watcom {
struct IsvSList;
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uintptr_t kRunningSessionInit = 0x005bb040;   // NetSession::Init_5bb040 (ours)
constexpr std::uintptr_t kTimerConstruct = 0x0060cc70;       // Win32::CTimer::CTimer (ours)
constexpr std::uintptr_t kTimerCreate = 0x0060d040;          // Win32::CTimer::Create (ours)
constexpr std::uintptr_t kTimerStartPeriodic = 0x0060d3a0;   // Win32::CTimer::StartPeriodic (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;     // Win32::ThrowOutOfMemory (ours)
constexpr std::uintptr_t kListClearAndDestroy = 0x0060b560;  // WCIsvSListBase::clearAndDestroy (ours)
constexpr std::uintptr_t kRemoveWaitable = 0x00462ff0;       // Menu_RemoveWaitable (ours)

constexpr std::uint32_t kTimerBytes = sizeof(framework::CTimer);  // 0x30
constexpr std::uint32_t kLineTimer = 83;            // MenuNetThread.cpp line of the timer's VERIFY
constexpr std::uint32_t kTimerPeriodMs = 500;
constexpr std::uint32_t kStateJoin = 4;             // CMenuSharedData +8 (requested state)
constexpr std::uint32_t kStateCreate = 5;
constexpr std::int32_t kPollIntervalMs = 2500;
constexpr std::uint32_t kRunningSessionPlainBytes = 0x50;  // CRunningSession: the bytes before its string
static_assert(sizeof(void*) != 4 || framework::kThreadPlace<menus::CFTPThread> + sizeof(framework::CWaitable) == 0xac,
              "~CFTPThread's ECX: the object + 0xac");

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
std::uint32_t Now() {
    return Milliseconds();
}

}  // namespace

// Purpose: Constructs the menu's network thread (session, shared menu data,
// and whether it starts by refreshing the connection list, probably).
s3re::game::menus::CNetThread* __fastcall MenuCNetThread_Construct(s3re::game::menus::CNetThread* self, void*, s3re::game::net::NetSession* session,
                                                  s3re::game::MenuSharedData* shared, std::uint32_t flag) {
    return ::new (self) menus::CNetThread(session, shared, flag);
}

menus::CNetThread::CNetThread(net::NetSession* session_, MenuSharedData* shared_, std::uint32_t fromSession) {
    const auto flagByte = static_cast<std::uint8_t>(fromSession);
    session = session_;
    shared = shared_;
    local_player = nullptr;
    ::new (waits.get()) framework::CWaitableBag;
    this->timer = nullptr;
    static_cast<framework::CRunningSession*>(&chosen)->ConstructEmpty();
    game_name.ptr = nullptr;
    game_name.allocator = flagByte;
    game_name.len = 0;
    game_name.res = 0;
    framework::MakeEmpty(&password, flagByte);
    in_session = flagByte;
    poll_countdown = -1;
    Now();  // (the original calls timeGetTime twice and keeps the second)
    poll_time = Now();
    framework::CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kMenuCNetThread);
    S3RE_ORIGINAL_VTABLE(handlePart, kMenuCNetThread_sub4);
    framework::CTimer* const block = framework::AllocateObject<framework::CTimer>(kTimerBytes);
    framework::CTimer* const timer =
        block != nullptr ? S3RE_CALL(kTimerConstruct, Win32_CTimer_Construct)(block, nullptr, 0) : nullptr;
    this->timer = timer;
    if (timer == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpTimer, texts::kMenuNetThreadFile,
                                                             kLineTimer);
    }
}

// Purpose: Destroys the menu's network thread (timer, texts, the objects it
// waits for, then the game thread).
void __fastcall MenuCNetThread_Destroy(s3re::game::framework::CWin32Handle* self, void*) {
    framework::ObjectOfHandle<menus::CNetThread>(self)->CNetThread::~CNetThread();
}

menus::CNetThread::~CNetThread() noexcept(false) {
    framework::CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kMenuCNetThread);
    S3RE_ORIGINAL_VTABLE(handlePart, kMenuCNetThread_sub4);
    if (timer != nullptr) {
        delete timer;
    }
    framework::EraseAndFree(&password);
    framework::EraseAndFree(&game_name);
    framework::EraseAndFree(&chosen.name);
    // (this copy of the bag's destructor takes the waitables out through the
    // out-of-line 0x462ff0; the rest of it finds the list empty)
    framework::CWaitableBag* const bag = waits.get();
    watcom::StoreOriginalVtable(bag);
    while (bag->last != nullptr) {
        delete S3RE_CALL(kRemoveWaitable, Menu_RemoveWaitable)(bag, nullptr, 0);
    }
    watcom::DestroyInPlace(bag);
}

// Purpose: Starts the menu's network thread: a 500 ms timer and the objects
// it waits for (the shared data's event and the timer).
void __fastcall MenuCNetThread_OnStart(menus::CNetThread* self, void*) {
    self->CNetThread::OnStart();
}

void menus::CNetThread::OnStart() {
    S3RE_CALL(0x005b6160, DirectX_CGameThread_OnStart)(this, nullptr);
    S3RE_CALL(kTimerCreate, Win32_CTimer_Create)(timer, nullptr, 0, 0, 0);
    S3RE_CALL(kTimerStartPeriodic, Win32_CTimer_StartPeriodic)(timer, nullptr, kTimerPeriodMs);
    framework::CLock lock{};  // a Win32::CLock on the stack
    lock.Lock(shared->GetLock());
    S3RE_TRY {
        framework::AppendWaitable(waits.get(), shared->net_to_event);
        framework::AppendWaitable(waits.get(), timer);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 0
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
    if (in_session != 0) {
        EnterSession();
    }
    GameDebugLog(texts::kMenuNetThreadInitDone);
}

// Purpose: While a game is being joined or created, keeps the session
// polled (at once while the countdown lasts, then every 2.5 seconds).
void __fastcall MenuCNetThread_PollSession(menus::CNetThread* self, void*) {
    self->shared->Lock();
    const std::int32_t state = self->shared->net_state;
    self->shared->Unlock();
    if (state != kStateJoin && state != kStateCreate) {
        return;
    }
    if (self->poll_countdown <= 0 && static_cast<std::int32_t>(Now() - self->poll_time) < kPollIntervalMs) {
        return;
    }
    self->poll_time = Now();
    const std::int32_t left = self->poll_countdown - 1;
    self->poll_countdown = left < 0 ? 0 : left;
    self->session->SendAliveToPlayers();
}

// Purpose: Copies a running-session record (a session found in the
// network: plain data and its name string).
s3re::game::framework::CRunningSession* __fastcall DirectX_CRunningSession_CopyConstruct(s3re::game::framework::CRunningSession* self, void*, const s3re::game::framework::CRunningSession* other) {
    self->desc = other->desc;
    String* const name = &self->name;
    name->allocator = msvc6::AllocatorByteFrom(other);  // the allocator argument's stack slot
    name->ptr = nullptr;
    name->len = 0;
    name->res = 0;
    // (the original inlines assign(other, 0, npos) with the literal -1)
    msvc6::String_AssignSubstr(name, nullptr, &other->name, 0, 0xFFFFFFFFu);
    return self;
}

// The FTP thread's destructor (its members' and the messaged thread's).
menus::CFTPThread::~CFTPThread() noexcept(false) {
    S3RE_PART_FUNCTION(FTPThread_DestroyPart, 4);
}

// The destructor under its second name (S3RE_PART_FUNCTION): it gets the
// CThread, the hooked function its CWin32Handle part.
S3RE_DESTROY_PART(framework::CThread, FTPThread_DestroyPart);

// Purpose: Destroys the FTP download thread's own parts (its texts, lists
// and internet handles), then the messaged thread.
void __fastcall CFTPThread_Destroy(framework::ThreadThis<menus::CFTPThread>* part, void*) {
    FTPThread_DestroyPart(framework::ObjectOfHandle<framework::CThread>(part));
}

S3RE_HOOK(0x0045eee0, MenuCNetThread_Construct, decltype(&MenuCNetThread_Construct), Original_MenuCNetThread_Construct, MenuCNetThread_Construct);
S3RE_HOOK(0x0045f170, MenuCNetThread_Destroy, decltype(&MenuCNetThread_Destroy), Original_MenuCNetThread_Destroy, MenuCNetThread_Destroy);
S3RE_HOOK(0x0045f380, MenuCNetThread_OnStart,decltype(&MenuCNetThread_OnStart), Original_MenuCNetThread_OnStart, MenuCNetThread_OnStart);
S3RE_HOOK(0x004625e0, MenuCNetThread_PollSession,decltype(&MenuCNetThread_PollSession), Original_MenuCNetThread_PollSession,
          MenuCNetThread_PollSession);
S3RE_HOOK(0x0045ffd0, DirectX_CRunningSession_CopyConstruct, decltype(&DirectX_CRunningSession_CopyConstruct), Original_DirectX_CRunningSession_CopyConstruct, DirectX_CRunningSession_CopyConstruct);
S3RE_HOOK(0x00466280, CFTPThread_Destroy, decltype(&CFTPThread_Destroy), Original_CFTPThread_Destroy, CFTPThread_Destroy);

}  // namespace s3re::game
