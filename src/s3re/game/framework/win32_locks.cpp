// The framework's critical section and its scoped lock.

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

// Enters a critical section (the message queues and the other thread-shared objects lock with it).
std::uint32_t framework::CCriticalSection::Enter() { return EnterLock(this); }

// Leaves a critical section.
std::uint32_t framework::CCriticalSection::Leave() { return LeaveLock(this); }

// A scoped lock: remembers the section and enters it.
s3re::game::framework::CLock* framework::CLock::Lock(framework::CCriticalSection* section) {
    this->section = section;
    section->Enter();
    return this;
}

// The scoped lock's end: leaves its section.
void framework::CLock::Unlock() { section->Leave(); }

}  // namespace s3re::game
