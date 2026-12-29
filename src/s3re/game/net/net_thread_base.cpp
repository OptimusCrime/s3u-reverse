// CNetThreadBase (vtable 0x65752c, its handle part at +4 0x657520; RTTI;
// Dirk\MenuShared.cpp's unit, wip/console-r13): the DirectX::CGameThread
// that CNetThread (0x46a0d0) and CNetBounceThread (0x46f4e0) derive from.
// Fields: +0x44 the net session, +0x48 the logic -> net queue, +0x4c the
// net -> logic queue, +0x50 the game counter (CConsoleThread +0xb8).
//
// CNetThreadBase::CNetThreadBase (0x0046a000): CGameThread's constructor
//   0x5b5f60, then the two vtables. EAX = this.
// CNetThreadBase::~CNetThreadBase (0x0046a050; ECX = the handle part at
//   +4): the two vtables, then (tail jump) CGameThread's destructor 0x5b60a0
//   on the same part. EAX: its.
// CNetThreadBase's scalar deleting destructor (0x0046a020; ECX = the handle
//   part): (flags) ret 4: the destructor, operator delete of the object
//   (part - 4) with bit 0 of flags. EAX = the object.
// CNetThreadBase::SetConnections (0x0046a070): (session, toNet, fromNet,
//   counter) ret 0x10: stores them at +0x44..+0x50. Called by
//   CConsoleThread::EnterGame.
// CNetThreadBase::OnStart (0x0046a090, Win32::CThread slot 4; was vf04):
//   CGameThread::OnStart 0x5b6160, SetPriority(2) 0x60e9d0, message 0x800
//   with +0x50 to the application's message thread (g_app + 0xc,
//   CMessagedThread::PostThreadMessage 0x60f480(0x800, +0x50, 0)), DebugLog
//   "CNetThread: Initialisierung abgeschlossen". EAX: PostThreadMessage's
//   (DebugLog keeps EAX in the original).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "game/framework/app_thread.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void __fastcall DirectX_CGameThread_OnStart(framework::CGameThread* self, void* edx);  // framework/directx_com_start.cpp
void __fastcall DirectX_CGameThread_Destroy(s3re::game::framework::CWin32Handle* self,
                                                     void*);  // game/framework/win32_thread_destructors.cpp
std::uint32_t __fastcall Win32_CMessagedThread_PostThreadMessage(
    s3re::game::framework::CMessagedThread* self, void*, std::uint32_t message, std::uintptr_t wParam,
    std::uintptr_t lParam);  // game/framework/win32_synchronize.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kGameThreadOnStart = 0x005b6160;    // DirectX::CGameThread::OnStart (ours)
constexpr std::uintptr_t kSetPriority = 0x0060e9d0;          // Win32::CThread::SetPriority (ours)
constexpr std::uintptr_t kPostThreadMessage = 0x0060f480;    // Win32::CMessagedThread::PostThreadMessage (ours)
constexpr std::uintptr_t kDestroyThunk = 0x0046a050;         // CNetThreadBase::~CNetThreadBase (ours, below)

constexpr std::uint32_t kNetThreadPriority = 2;            // THREAD_PRIORITY_HIGHEST
constexpr std::uint32_t kMessageThreadStarted = 0x800;     // to the application's message thread
constexpr std::uint32_t kHandlePart = 4;                   // the CWin32Handle part (the virtual base)

using net::NetThreadBase;

// CNetThreadBase as its hooked constructor builds it: with the class's own
// vtable (Step is pure), so this class's isn't stored.
struct S3RE_NO_VTABLE NetThreadBasePart : NetThreadBase {
    void Step() override {}
};

}  // namespace

// Purpose: Builds the common part of the in-game network threads.
NetThreadBase* __fastcall CNetThreadBase_Construct(NetThreadBase* self, void*) {
    return ::new (self) NetThreadBasePart;
}

net::NetThreadBase::NetThreadBase() {
    framework::CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCNetThreadBase);
    S3RE_ORIGINAL_VTABLE(handlePart, kCNetThreadBase_sub4);
}

// Purpose: Tears down the common part of the in-game network threads.
void __fastcall CNetThreadBase_Destroy(s3re::game::framework::CWin32Handle* part, void*) {
    framework::ObjectOfHandle<NetThreadBase>(part)->NetThreadBase::~NetThreadBase();
}

net::NetThreadBase::~NetThreadBase() noexcept(false) {
    framework::CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCNetThreadBase);
    S3RE_ORIGINAL_VTABLE(handlePart, kCNetThreadBase_sub4);
}

// Purpose: Destroys a network thread and frees it if asked to.
NetThreadBase* __fastcall CNetThreadBase_ScalarDeletingDestructor(s3re::game::framework::CWin32Handle* part, void*, std::uint32_t flags) {
    S3RE_CALL(kDestroyThunk, CNetThreadBase_Destroy)(part, nullptr);
    NetThreadBase* self = framework::ObjectOfHandle<NetThreadBase>(part);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: Hands a network thread the session and the message queues it
// connects (set when a game starts).
void __fastcall CNetThreadBase_SetConnections(NetThreadBase* self, void*, net::NetSession* session,
                                              s3re::game::MessageQueue* toNetQueue, s3re::game::MessageQueue* fromNetQueue,
                                              std::uint32_t gameCounter) {
    self->session = session;
    self->to_net_queue = toNetQueue;
    self->from_net_queue = fromNetQueue;
    self->game_counter = gameCounter;
}

// Purpose: The network thread's start-up: raises its priority and tells the
// application's message thread that it runs.
void __fastcall CNetThreadBase_OnStart(NetThreadBase* self, void*) {
    self->NetThreadBase::OnStart();
}

void net::NetThreadBase::OnStart() {
    S3RE_CALL(0x005b6160, DirectX_CGameThread_OnStart)(this, nullptr);
    SetPriority(kNetThreadPriority);
    framework::AppMessagedThread()->Post(kMessageThreadStarted, game_counter, 0);
    GameDebugLog(texts::kNetThreadInitDone);
}

using DestroyFn = std::uint32_t(__fastcall*)(std::uintptr_t part, void* edx);
using OnStartFn = std::uint32_t(__fastcall*)(NetThreadBase* self, void* edx);
using ConstructFn = decltype(&CNetThreadBase_Construct);
S3RE_HOOK(0x0046a000, CNetThreadBase_Construct, ConstructFn, Original_CNetThreadBase_Construct,
          CNetThreadBase_Construct);
S3RE_HOOK(0x0046a050, CNetThreadBase_Destroy, decltype(&CNetThreadBase_Destroy), Original_CNetThreadBase_Destroy, CNetThreadBase_Destroy);
using DeletingFn = decltype(&CNetThreadBase_ScalarDeletingDestructor);
S3RE_HOOK(0x0046a020, CNetThreadBase_ScalarDeletingDestructor, DeletingFn,
          Original_CNetThreadBase_ScalarDeletingDestructor, CNetThreadBase_ScalarDeletingDestructor);
using SetConnectionsFn = decltype(&CNetThreadBase_SetConnections);
S3RE_HOOK(0x0046a070, CNetThreadBase_SetConnections, SetConnectionsFn, Original_CNetThreadBase_SetConnections,
          CNetThreadBase_SetConnections);
S3RE_HOOK(0x0046a090, CNetThreadBase_OnStart, decltype(&CNetThreadBase_OnStart), Original_CNetThreadBase_OnStart, CNetThreadBase_OnStart);

}  // namespace s3re::game
