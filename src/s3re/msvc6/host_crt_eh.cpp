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

#if !S3RE_64BIT()
// vcruntime's frame handler for x86 (EAX = funcinfo).
extern "C" void __cdecl __CxxFrameHandler();

// host_crt_eh_safeseh.asm
extern "C" {
void HostGlobalUnwind2();
void HostLocalUnwind2();
void HostNlgNotify();
}
#endif

namespace s3re::msvc6 {

#if S3RE_64BIT()
// Only frames with the original's tables and MSVC 6.0's longjmp need these.
extern "C" {
void HostCxxFrameHandler() { NotIn64Bit("HostCxxFrameHandler"); }
void HostGlobalUnwind2() { NotIn64Bit("HostGlobalUnwind2"); }
void HostLocalUnwind2() { NotIn64Bit("HostLocalUnwind2"); }
void HostNlgNotify() { NotIn64Bit("HostNlgNotify"); }
}
#else
// Purpose: Hands the game's SE translator (set through the game's
// _set_se_translator) to today's C++ runtime before it handles an
// exception for a frame with the original's tables.
extern "C" void __cdecl HostEh_SyncSeTranslator() {
    // (C4535 asks for /EHa: the translator runs for the original's frames,
    // whose tables are handled by __CxxFrameHandler whatever /EH says.)
#pragma warning(suppress : 4535)
    _set_se_translator(SystemTranslator<_se_translator_function>(CrtGetPtd()->translator));
}

// Purpose: The C++ exception handler of frames laid out by MSVC 6.0 (catch
// clauses, unwinding of constructed objects): today's runtime with the
// game's SE translator.
extern "C" __declspec(naked) void HostCxxFrameHandler() {
    __asm {
        push eax                         // the funcinfo
        call HostEh_SyncSeTranslator
        pop eax
        jmp __CxxFrameHandler
    }
}
#endif

// Purpose: Tells whether a pointer can be read (the C runtime's check of a
// jump buffer before longjmp trusts it).
std::int32_t __stdcall HostIsReadable(const std::uint32_t* pointer) {
#ifdef S3RE_PORTABLE  // (nothing there jumps through such a buffer)
    return pointer != nullptr ? 1 : 0;
#else
    __try {
        static_cast<void>(*static_cast<const volatile std::uint32_t*>(pointer));
        return 1;
    } __except (GetExceptionCode() == fault::kAccessViolation ? kCaught : kNotCaught) {
        return 0;
    }
#endif
}

// ---------------------------------------------------------------------------
// The exception classes.

// Our replacements called here (S3RE_CALL, game/call.h).
void __cdecl HostCrt_Free(void* block);                          // msvc6/host_crt_heap.cpp (naked)
void __fastcall Exception_Destroy(Exception* self, void* edx);  // msvc6/exception_classes.cpp

namespace {

constexpr std::uintptr_t kFree = 0x00621b7e;  // free (heap; the host's own in host mode)
#if !S3RE_64BIT()
const std::uint32_t kUnknownExceptionText = static_cast<std::uint32_t>(game::texts::kCrtUnknownException.address());
#endif
constexpr std::uint32_t kDeleteSelf = 1;       // the deleting destructors' flag: free the memory too

std::mutex& TypeInfoLock() {
    static std::mutex lock;
    return lock;
}

}  // namespace

TypeInfo::~TypeInfo() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kTypeInfo);
    std::lock_guard<std::mutex> lock(TypeInfoLock());
    if (undecoratedName != nullptr) {
        S3RE_CALL(kFree, HostCrt_Free)(undecoratedName);
    }
}

NonRttiObject::NonRttiObject(const NonRttiObject& source) : BadTypeid(source) {
    S3RE_ORIGINAL_VTABLE(this, kNonRttiObject);
}

BadTypeid::BadTypeid(const BadTypeid& source) : Exception(source) {
    S3RE_ORIGINAL_VTABLE(this, kBadTypeid);
}

BadCast::BadCast(const BadCast& source) : Exception(source) {
    S3RE_ORIGINAL_VTABLE(this, kBadCast);
}

const char* Exception::What() const {
    return what != nullptr ? what : game::texts::kCrtUnknownException.c_str();
}

// Purpose: Destroys a type_info object (frees the readable type name the
// runtime may have cached for it).
void __fastcall HostTypeInfoDestroy(TypeInfo* self, void* /*edx*/) {
    self->TypeInfo::~TypeInfo();
}

// Purpose: Destroys a type_info object and frees its memory when asked
// (the compiler's scalar deleting destructor).
TypeInfo* __fastcall HostTypeInfoDeletingDestructor(TypeInfo* self, void* /*edx*/, std::uint32_t flags) {
    S3RE_CALL(0x0061efc7, HostTypeInfoDestroy)(self, nullptr);
    if ((flags & kDeleteSelf) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

// Purpose: Copies a __non_rtti_object exception (typeid / dynamic_cast on
// an object without type information), e.g. when it is caught by value.
NonRttiObject* __fastcall HostNonRttiObjectCopy(NonRttiObject* self, void* /*edx*/, const NonRttiObject* source) {
    return ::new (self) NonRttiObject(*source);
}

// Purpose: Copies a bad_typeid exception (typeid of a null pointer).
BadTypeid* __fastcall HostBadTypeidCopy(BadTypeid* self, void* /*edx*/, const BadTypeid* source) {
    return ::new (self) BadTypeid(*source);
}

// Purpose: Copies a bad_cast exception (a failed dynamic_cast to a reference).
BadCast* __fastcall HostBadCastCopy(BadCast* self, void* /*edx*/, const BadCast* source) {
    return ::new (self) BadCast(*source);
}

// Purpose: The destructor of the exception classes above (forwards to
// exception's destructor).
void __fastcall HostExceptionDestroyThunk(Exception* self, void* /*edx*/) {
    S3RE_CALL(0x0062164a, Exception_Destroy)(self, nullptr);
}

// Purpose: Destroys an exception of the classes above and frees its memory
// when asked (scalar deleting destructor).
Exception* __fastcall HostRttiErrorDeletingDestructor(Exception* self, void* /*edx*/, std::uint32_t flags) {
    S3RE_CALL(0x0061f90c, HostExceptionDestroyThunk)(self, nullptr);
    if ((flags & kDeleteSelf) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

// Purpose: Destroys an `exception` and frees its memory when asked (scalar
// deleting destructor).
Exception* __fastcall HostExceptionDeletingDestructor(Exception* self, void* /*edx*/, std::uint32_t flags) {
    S3RE_CALL(0x0062164a, Exception_Destroy)(self, nullptr);
    if ((flags & kDeleteSelf) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

// Purpose: The message of an exception (what()): its text, or "Unknown
// exception" when it has none. Exception::What with the original's
// registers: ECX and EDX are kept and the flags are those of `test`, which
// the test compares.
#if S3RE_64BIT()
const char* __fastcall HostExceptionWhat(const Exception* self, void* /*edx*/) {
    return self->Exception::What();
}
#else
__declspec(naked) const char* __fastcall HostExceptionWhat(const Exception* /*self*/, void* /*edx*/) {
    __asm {
        mov eax, dword ptr [ecx]Exception.what
        test eax, eax
        jne done
        mov eax, dword ptr [kUnknownExceptionText]
    done:
        ret
    }
}
#endif

S3RE_HOST_CRT(0x0061ec26, __CxxFrameHandler, HostCxxFrameHandler);
S3RE_HOST_CRT(0x0061ee7c, __global_unwind2, HostGlobalUnwind2);
S3RE_HOST_CRT(0x0061eebe, __local_unwind2, HostLocalUnwind2);
S3RE_HOST_CRT(0x0061ef52, _NLG_Notify, HostNlgNotify);
S3RE_HOST_CRT(0x0062a9c1, IsReadable_62a9c1, HostIsReadable);
S3RE_HOST_CRT(0x0061efc7, type_info_destroy, HostTypeInfoDestroy);
S3RE_HOST_CRT(0x0061eff0, type_info_deleting_destructor, HostTypeInfoDeletingDestructor);
S3RE_HOST_CRT(0x0061f8dc, non_rtti_object_copy, HostNonRttiObjectCopy);
S3RE_HOST_CRT(0x0061f8f4, bad_typeid_copy, HostBadTypeidCopy);
S3RE_HOST_CRT(0x0061f90c, exception_destroy_thunk, HostExceptionDestroyThunk);
S3RE_HOST_CRT(0x0061fb1f, rtti_error_deleting_destructor, HostRttiErrorDeletingDestructor);
S3RE_HOST_CRT(0x0061fb3b, bad_cast_copy, HostBadCastCopy);
S3RE_HOST_CRT(0x006215a7, exception_deleting_destructor, HostExceptionDeletingDestructor);
S3RE_HOST_CRT(0x00621660, exception_what, HostExceptionWhat);

}  // namespace s3re::msvc6

