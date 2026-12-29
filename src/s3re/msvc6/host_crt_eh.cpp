// Host versions (S3RE_HOST_CRT, host/host_mode.h) of the MSVC 6.0 C
// runtime's exception support that our code reaches by address: the C++
// frame handler, the SEH unwinding helpers _longjmp calls, and the
// exception classes reached through S3.EXE's vtables and throw infos. All
// rows keep status `platform` (the injected build runs the originals).
//
//   0x0061ec26 __CxxFrameHandler (EAX = funcinfo; the stubs of our naked
//              functions with the original's EH frames jump to it, e.g.
//              Win32::CThread::Execute): today's vcruntime __CxxFrameHandler,
//              which takes MSVC 6.0's tables (magic 0x19930520; the x86
//              layouts of funcinfo, unwind map, try block map, handler
//              types, throw infos and catchable types are unchanged since)
//              and does what the original does: type matching by
//              descriptor or name, reference / const / volatile rules,
//              catch-object construction (copy constructors), unwinding of
//              the inner frames, then the frame's own states, then the
//              catch block, then the thrown object's destructor; `throw;`
//              rethrows the exception in flight; a Windows exception goes
//              to the thread's SE translator and otherwise to catch (...).
//              One difference is bridged here: the translator. The game
//              sets it with its own _set_se_translator 0x622a47 (verified),
//              which stores it in the game C runtime's per-thread data
//              (_getptd 0x62293a, +0x68); vcruntime reads its own. So the
//              host version copies the game's translator into vcruntime's
//              (_set_se_translator) before every call.
//   0x0061ee7c __global_unwind2(registration): RtlUnwind up to it.
//   0x0061eebe __local_unwind2(registration, stopLevel): the __finally
//              blocks of an _except_handler3 frame down to stopLevel, under
//              its own SEH frame (_unwind_handler 0x61ee9c).
//   0x0061ef52 _NLG_Notify: the debugger's non-local-goto record
//              (_NLG_Destination; the host keeps its own, HostNlgDestination).
//   0x0062a9c1 (stdcall, 1 argument) whether the dword at the pointer can
//              be read: 1, or 0 after an access violation (other exceptions
//              pass on); _longjmp's check of a jump buffer's cookie.
//   The four above are copies of the original instructions in
//   host_crt_eh_safeseh.asm (except 0x62a9c1, a __try in C++); _longjmp
//   (msvc6/crt_support.cpp) calls them by address.
//
// type_info and the exception classes (thiscall; the classes are
// msvc6/rtti.h and msvc6/exception.h):
//   0x0061efc7 type_info::~type_info: vtable 0x65db8c, then under the
//              runtime's type_info lock (_mlock(0x1b); the host has its own
//              lock) free 0x621b7e of the cached undecorated name (+4),
//              which stays in place. (Reached from 0x61eff0.)
//   0x0061eff0 type_info's scalar deleting destructor(flags) ret 4.
//   0x0061f8dc __non_rtti_object(const __non_rtti_object&) ret 4,
//   0x0061f8f4 bad_typeid(const bad_typeid&) ret 4,
//   0x0061fb3b bad_cast(const bad_cast&) ret 4: exception's copy
//              constructor 0x621600, then the class's vtable; EAX = this.
//   0x0061f90c jmp exception::~exception 0x62164a (the destructor of the
//              three classes above).
//   0x0061fb1f their scalar deleting destructor(flags) ret 4: 0x61f90c,
//              then operator delete 0x61e4ef when flags & 1; EAX = this.
//   0x006215a7 exception's scalar deleting destructor(flags) ret 4 (the
//              same with 0x62164a).
//   0x00621660 exception::what (vtable slot 1): the text, or "Unknown
//              exception" when it is null.
//
// Not covered here: _except_handler3 (inside the calloc row's range,
// 0x622230) and __abnormal_termination 0x61ef26 are reached by original
// code only (our replacements use today's compiler's SEH); terminate
// 0x6244ac (called by our eh vector iterators) belongs to the system
// group (the runtime's terminate handler and abort).

#include "common/word_size.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "host/host_mode.h"
#include "msvc6/crt_api_idioms.h"
#include "msvc6/catch_match.h"
#include "msvc6/crt_thread_data.h"
#include "msvc6/exception.h"
#include "msvc6/game_heap.h"
#include "msvc6/not_in_64bit.h"
#include "msvc6/rtti.h"
#include "system/exceptions.h"

#ifndef S3RE_PORTABLE  // (only for frames with the original's tables)
#include <windows.h>

#include <eh.h>
#endif

#include <cstdint>
#include <mutex>

namespace s3re::msvc6 {

// Only frames with the original's tables and MSVC 6.0's longjmp need these.
extern "C" {
}

// ---------------------------------------------------------------------------
// The exception classes.

// Our replacements called here.
void HostCrt_Free(void* block);                          // msvc6/host_crt_heap.cpp (naked)
void Exception_Destroy(Exception* self, void* edx);  // msvc6/exception_classes.cpp

namespace {

constexpr std::uint32_t kDeleteSelf = 1;       // the deleting destructors' flag: free the memory too

std::mutex& TypeInfoLock() {
    static std::mutex lock;
    return lock;
}

}  // namespace

TypeInfo::~TypeInfo() noexcept(false) {
    std::lock_guard<std::mutex> lock(TypeInfoLock());
    if (undecoratedName != nullptr) {
        HostCrt_Free(undecoratedName);
    }
}

NonRttiObject::NonRttiObject(const NonRttiObject& source) : BadTypeid(source) {
}

BadTypeid::BadTypeid(const BadTypeid& source) : Exception(source) {
}

BadCast::BadCast(const BadCast& source) : Exception(source) {
}

const char* Exception::What() const {
    return what != nullptr ? what : game::texts::kCrtUnknownException.c_str();
}

}  // namespace s3re::msvc6
