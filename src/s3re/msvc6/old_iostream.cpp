// The old (pre-standard) MSVC 6.0 iostream's ios locking, as compiled into
// the game (MSVCIRT's <ios.h> inline functions; out-of-line copies in
// Dirk\ConsoleInit.cpp's code, called by the console setup 0x410da0 and
// Win32::CStructuredException::Describe 0x614870 around their flag changes).
//
// The ios fields used (MSVCIRT's class ios): +0x24 flags, +0x34 LockFlg
// (negative: the stream locks), +0x38 lock (a CRITICAL_SECTION).
//
// ios::lock (0x00411490): cdecl (ios*): LockFlg < 0: _mtlock(&lock)
//   (0x61d1b5, the CRT's EnterCriticalSection wrapper). EAX: the ios
//   pointer, or what _mtlock left (EnterCriticalSection's EAX); the callers
//   don't read it.
// ios::unlock (0x004114b0): the same with _mtunlock (0x61d1c0,
//   LeaveCriticalSection).
// ios::setf(long f, long mask) (0x004114d0): thiscall ret 8: lock, flags
//   = (flags & ~mask) | (f & mask), unlock (LockFlg read again for it);
//   EAX = the old flags.

#include "game/call.h"
#include "hooks.h"
#include "msvc6/host_crt_iostream.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {

namespace old_ios {
// Our replacements called here (S3RE_CALL, game/call.h; msvc6/host_crt_streambuf.cpp,
// the host's _mtlock / _mtunlock).
void __cdecl Host_MtLock(void* lock);
void __cdecl Host_MtUnlock(void* lock);
}  // namespace old_ios

namespace {

using old_ios::Ios;

constexpr std::uintptr_t kMtLock = 0x0061d1b5;    // _mtlock (CRT)
constexpr std::uintptr_t kMtUnlock = 0x0061d1c0;  // _mtunlock (CRT)

}  // namespace

using IosLockFn = void(__cdecl*)(Ios* stream);

// Purpose: Old iostream: locks a stream's critical section (if the stream
// locks at all) before its flags are changed.
void __cdecl Ios_Lock(Ios* stream) {
    if (stream->lockFlag < 0) {
        S3RE_CALL(kMtLock, old_ios::Host_MtLock)(stream->lock);
    }
}

// Purpose: Old iostream: unlocks a stream again.
void __cdecl Ios_Unlock(Ios* stream) {
    if (stream->lockFlag < 0) {
        S3RE_CALL(kMtUnlock, old_ios::Host_MtUnlock)(stream->lock);
    }
}

// Purpose: Old iostream: sets the format flags selected by a mask (e.g. hex
// output for the crash report), returning the previous ones.
std::uint32_t __fastcall Ios_Setf(Ios* self, void*, std::uint32_t flags, std::uint32_t mask) {
    if (self->lockFlag < 0) {
        S3RE_CALL(kMtLock, old_ios::Host_MtLock)(self->lock);
    }
    const std::uint32_t old = self->flags;
    self->flags = (old & ~mask) | (flags & mask);
    if (self->lockFlag < 0) {
        S3RE_CALL(kMtUnlock, old_ios::Host_MtUnlock)(self->lock);
    }
    return old;
}

S3RE_HOOK(0x00411490, Ios_Lock, decltype(&Ios_Lock), Original_Ios_Lock, Ios_Lock);
S3RE_HOOK(0x004114b0, Ios_Unlock, decltype(&Ios_Unlock), Original_Ios_Unlock, Ios_Unlock);
using IosSetfFn = decltype(&Ios_Setf);
S3RE_HOOK(0x004114d0, Ios_Setf, IosSetfFn, Original_Ios_Setf, Ios_Setf);

}  // namespace s3re::msvc6
