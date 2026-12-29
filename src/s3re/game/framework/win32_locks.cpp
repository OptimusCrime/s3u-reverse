// Win32::CCriticalSection and Win32::CLock (Win32\Synchronize.cpp /
// synchronize.ipp; class names invented, re/win32_framework.md): the
// framework's critical section (the object is the CRITICAL_SECTION
// itself) and its scoped lock.
//
// CCriticalSection::Enter (0x0060d670) / Leave (0x0060d680): thiscall ():
//   EnterCriticalSection / LeaveCriticalSection(this) through S3.EXE's
//   imports; EAX is what the call leaves (they return void).
// CLock::CLock (0x0060da00): thiscall (CCriticalSection* section) ret 4:
//   +0 = section, section->Enter (0x60d670); EAX = this.
// CLock::~CLock (0x0060da20): thiscall (): (+0)->Leave (0x60d680; mov ecx,
//   [ecx]; jmp); EAX = Leave's.

#include "game/globals.h"
#include "hooks.h"
#include "system/threads.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uintptr_t kLeave = 0x0060d680;

}  // namespace

std::uint32_t __fastcall Win32_CCriticalSection_Enter(framework::CCriticalSection* self, void* edx);
std::uint32_t __fastcall Win32_CCriticalSection_Leave(framework::CCriticalSection* self, void* edx);
s3re::game::framework::CLock* __fastcall Win32_CLock_Construct(framework::CLock* self, void* edx, framework::CCriticalSection* section);
void __fastcall Win32_CLock_Destroy(framework::CLock* self, void* edx);
using SectionFn = decltype(&Win32_CCriticalSection_Enter);
using LockConstructFn = decltype(&Win32_CLock_Construct);

S3RE_HOOK(0x0060d670, Win32_CCriticalSection_Enter, SectionFn, Original_Win32_CCriticalSection_Enter,
          Win32_CCriticalSection_Enter);
S3RE_HOOK(0x0060d680, Win32_CCriticalSection_Leave, decltype(&Win32_CCriticalSection_Leave), Original_Win32_CCriticalSection_Leave,
          Win32_CCriticalSection_Leave);
S3RE_HOOK(0x0060da00, Win32_CLock_Construct, decltype(&Win32_CLock_Construct), Original_Win32_CLock_Construct, Win32_CLock_Construct);
S3RE_HOOK(0x0060da20, Win32_CLock_Destroy,decltype(&Win32_CLock_Destroy), Original_Win32_CLock_Destroy, Win32_CLock_Destroy);

// Purpose: enters a critical section (the message queues and the other
// thread-shared objects lock with it).
std::uint32_t __fastcall Win32_CCriticalSection_Enter(framework::CCriticalSection* self, void* /*edx*/) {
    return EnterLock(self);
}

// Purpose: leaves a critical section.
std::uint32_t __fastcall Win32_CCriticalSection_Leave(framework::CCriticalSection* self, void* /*edx*/) {
    return LeaveLock(self);
}

// Purpose: a scoped lock: remembers the section and enters it.
s3re::game::framework::CLock* __fastcall Win32_CLock_Construct(framework::CLock* self, void* /*edx*/, framework::CCriticalSection* section) {
    self->section = section;
    section->Enter();
    return self;
}

// Purpose: the scoped lock's end: leaves its section.
void __fastcall Win32_CLock_Destroy(framework::CLock* self, void* /*edx*/) {
    self->section->Leave();
}

}  // namespace s3re::game
