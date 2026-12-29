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
#include "registration.h"
#include "system/threads.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

S3RE_METHOD(0x0060d670, framework::CCriticalSection::Enter);
S3RE_METHOD(0x0060d680, framework::CCriticalSection::Leave);
S3RE_METHOD(0x0060da00, framework::CLock::Lock);
S3RE_METHOD(0x0060da20, framework::CLock::Unlock);

// Purpose: enters a critical section (the message queues and the other
// thread-shared objects lock with it).
std::uint32_t framework::CCriticalSection::Enter() {
    return EnterLock(this);
}

// Purpose: leaves a critical section.
std::uint32_t framework::CCriticalSection::Leave() {
    return LeaveLock(this);
}

// Purpose: a scoped lock: remembers the section and enters it.
s3re::game::framework::CLock* framework::CLock::Lock(framework::CCriticalSection* section) {
    this->section = section;
    section->Enter();
    return this;
}

// Purpose: the scoped lock's end: leaves its section.
void framework::CLock::Unlock() {
    section->Leave();
}

}  // namespace s3re::game
