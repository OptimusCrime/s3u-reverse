// LobbyClient::priv::CHelperThread, the lobby client's worker thread (a
// Win32::CMessagedThread with virtual bases; the code sits in the
// DirectX\Dsound.cpp range): its OnStart and Main overrides. Both are
// reached through the vtordisp thunks 0x5e1650 / 0x5e1660 (slots 4 and 5
// of the thread's vtable), so ECX points 0x18 bytes into the object; the
// object's vbtable pointer is at ECX - 0x18.
//
// OnStart (0x005c44f0, was Sound_sub_5c44f0): Win32::CMessagedThread::
//   OnStart (0x60f430) on ECX - 0xc, then Win32::CThread::SetPriority(2)
//   (0x60e9d0) on the virtual base CThread (vbtable entry 1). EAX:
//   SetPriority's.
// Main (0x005c4510, was Sound_sub_5c4510): Win32::CMessageQueue::
//   RunWithIdle (0x60d6d0) on the virtual base CMessageQueue (vbtable
//   entry 2), as a tail jump. EAX: RunWithIdle's.

#include "game/framework/thread_layout.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/framework/framework_layout.h"
#include "hooks.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void __fastcall Win32_CMessagedThread_OnStart(framework::ThreadOverrideThis<framework::CMessagedThread>* self, void*);  // game/framework/win32_app_start.cpp
std::uint32_t __fastcall Win32_CThread_SetPriority(
    framework::CThread* self, void*, std::uint32_t priority);  // game/framework/win32_synchronize.cpp
}  // namespace s3re::game

namespace s3re::game {

using lobby::CHelperThread;

void __fastcall LobbyClient_CHelperThread_OnStart(framework::ThreadOverrideThis<CHelperThread>* self, void* edx);
std::uint32_t __fastcall LobbyClient_CHelperThread_Main(framework::ThreadOverrideThis<CHelperThread>* self, void* edx);

namespace {

constexpr std::uintptr_t kMessagedThreadOnStart = 0x0060f430;  // Win32::CMessagedThread::OnStart
constexpr std::uintptr_t kThreadSetPriority = 0x0060e9d0;      // Win32::CThread::SetPriority(level)
constexpr std::uintptr_t kRunWithIdle = 0x0060d6d0;            // Win32::CMessageQueue::RunWithIdle
constexpr std::uint32_t kHelperPriority = 2;         // THREAD_PRIORITY_HIGHEST

}  // namespace

S3RE_HOOK(0x005c44f0, LobbyClient_CHelperThread_OnStart, decltype(&LobbyClient_CHelperThread_OnStart), Original_LobbyClient_CHelperThread_OnStart,
          LobbyClient_CHelperThread_OnStart);

// Purpose: start-up of the lobby client's worker thread: the messaged
// thread's start-up, then a high thread priority.
void __fastcall LobbyClient_CHelperThread_OnStart(framework::ThreadOverrideThis<CHelperThread>* self, void* /*edx*/) {
    CHelperThread* const thread = framework::ObjectFromThread(self);
    S3RE_CALL(0x0060f430, Win32_CMessagedThread_OnStart)(
        framework::ThreadOverridePlace<framework::CMessagedThread>(thread), nullptr);
    thread->SetPriority(kHelperPriority);
}

void CHelperThread::OnStart() { LobbyClient_CHelperThread_OnStart(framework::ThreadOverridePlace(this), nullptr); }

using HelperThreadFn = decltype(&LobbyClient_CHelperThread_Main);
S3RE_HOOK(0x005c4510, LobbyClient_CHelperThread_Main, HelperThreadFn, Original_LobbyClient_CHelperThread_Main,
          LobbyClient_CHelperThread_Main);

// Purpose: the worker thread's body: the message loop of its queue.
std::uint32_t __fastcall LobbyClient_CHelperThread_Main(framework::ThreadOverrideThis<CHelperThread>* self,
                                                        void* /*edx*/) {
    return framework::ObjectFromThread(self)->RunWithIdle();
}

std::uint32_t CHelperThread::Main() {
    return LobbyClient_CHelperThread_Main(framework::ThreadOverridePlace(this), nullptr);
}

}  // namespace s3re::game
