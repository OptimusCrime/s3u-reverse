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
// The exception classes (thiscall; naked copies of the original
// instructions, calling the verified exception members by address):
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

#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "host/host_mode.h"
#include "log.h"
#include "msvc6/crt_thread_data.h"
#include "test/difftest.h"
#include "test/raw_call.h"

#include <windows.h>

#include <eh.h>
#include <intrin.h>

#include <cstdint>
#include <cstring>
#include <mutex>
#include <vector>

// vcruntime's frame handler for x86 (EAX = funcinfo).
extern "C" void __cdecl __CxxFrameHandler();

// host_crt_eh_safeseh.asm
extern "C" {
extern std::uint32_t HostNlgDestination[4];
void HostGlobalUnwind2();
void HostLocalUnwind2();
void HostNlgNotify();
}

namespace s3re::msvc6 {

// Purpose: Hands the game's SE translator (set through the game's
// _set_se_translator) to today's C++ runtime before it handles an
// exception for a frame with the original's tables.
extern "C" void __cdecl HostEh_SyncSeTranslator() {
    // (C4535 asks for /EHa: the translator runs for the original's frames,
    // whose tables are handled by __CxxFrameHandler whatever /EH says.)
#pragma warning(suppress : 4535)
    _set_se_translator(reinterpret_cast<_se_translator_function>(CrtGetPtd()->translator));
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

// Purpose: Tells whether a pointer can be read (the C runtime's check of a
// jump buffer before longjmp trusts it).
std::int32_t __stdcall HostIsReadable(const std::uint32_t* pointer) {
    __try {
        static_cast<void>(*static_cast<const volatile std::uint32_t*>(pointer));
        return 1;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER
                                                                     : EXCEPTION_CONTINUE_SEARCH) {
        return 0;
    }
}

// ---------------------------------------------------------------------------
// The exception classes.

// Our replacement called here (S3RE_CALL, game/call.h; msvc6/host_crt_heap.cpp,
// the host's free, a naked function).
void HostCrt_Free();
// msvc6/crt_support.cpp and msvc6/crt_heap.cpp
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);
void* __cdecl Crt_Malloc(std::uint32_t size);

namespace {

#pragma pack(push, 1)
struct TypeInfo {
    std::uint32_t vtable;    // +0
    char* undecoratedName;   // +4: type_info::name()'s cached text (heap), or null
    char decoratedName[1];   // +8
};
#pragma pack(pop)

constexpr std::uintptr_t kFree = 0x00621b7e;  // free (heap; the host's own in host mode)

// Called by address from the naked copies (so that a hook, or the host's
// jump, at the address applies, as for the original's call).
const std::uint32_t kTypeInfoDestroy = S3RE_CODE(0x0061efc7, HostTypeInfoDestroy);      // type_info::~type_info
const std::uint32_t kOperatorDeleteCall = S3RE_CODE(0x0061e4ef, Crt_OperatorDelete);   // operator delete
const std::uint32_t kExceptionCopy = S3RE_CODE(0x00621600, Exception_Copy);        // exception::exception(const exception&)
const std::uint32_t kExceptionDestroy = S3RE_CODE(0x0062164a, Exception_Destroy);     // exception::~exception
const std::uint32_t kExceptionDestroyThunk = S3RE_CODE(0x0061f90c, HostExceptionDestroyThunk);
const std::uint32_t kNonRttiObjectVtable = game::vtables::kNonRttiObject;
const std::uint32_t kBadTypeidVtable = game::vtables::kBadTypeid;
const std::uint32_t kBadCastVtable = game::vtables::kBadCast;
const std::uint32_t kUnknownExceptionText = static_cast<std::uint32_t>(game::texts::kCrtUnknownException.address());

std::mutex& TypeInfoLock() {
    static std::mutex lock;
    return lock;
}

}  // namespace

// Purpose: Destroys a type_info object (frees the readable type name the
// runtime may have cached for it).
void __fastcall HostTypeInfoDestroy(TypeInfo* self, void* /*edx*/) {
    auto* info = self;
    info->vtable = game::vtables::kTypeInfo;
    std::lock_guard<std::mutex> lock(TypeInfoLock());
    if (info->undecoratedName != nullptr) {
        S3RE_CALL_AS(kFree, HostCrt_Free, void(__cdecl*)(void*))(info->undecoratedName);
    }
}

// Purpose: Destroys a type_info object and frees its memory when asked
// (the compiler's scalar deleting destructor).
__declspec(naked) void HostTypeInfoDeletingDestructor() {
    __asm {
        push esi
        mov esi, ecx
        call dword ptr [kTypeInfoDestroy]
        test byte ptr [esp+8], 1
        je kept
        push esi
        call dword ptr [kOperatorDeleteCall]
        pop ecx
    kept:
        mov eax, esi
        pop esi
        ret 4
    }
}

// The copy constructors of the RTTI runtime's exception classes: the
// exception part, then the class's vtable (the original stores an
// immediate; ours goes through EAX, which ends as `this` either way).
#define S3RE_HOST_EXCEPTION_COPY(name, vtable) \
    __declspec(naked) void name() {            \
        __asm push esi                         \
        __asm mov esi, ecx                     \
        __asm push dword ptr [esp+8]           \
        __asm call dword ptr [kExceptionCopy]  \
        __asm mov eax, dword ptr [vtable]      \
        __asm mov dword ptr [esi], eax         \
        __asm mov eax, esi                     \
        __asm pop esi                          \
        __asm ret 4                            \
    }

// Purpose: Copies a __non_rtti_object exception (typeid / dynamic_cast on
// an object without type information), e.g. when it is caught by value.
S3RE_HOST_EXCEPTION_COPY(HostNonRttiObjectCopy, kNonRttiObjectVtable)
// Purpose: Copies a bad_typeid exception (typeid of a null pointer).
S3RE_HOST_EXCEPTION_COPY(HostBadTypeidCopy, kBadTypeidVtable)
// Purpose: Copies a bad_cast exception (a failed dynamic_cast to a reference).
S3RE_HOST_EXCEPTION_COPY(HostBadCastCopy, kBadCastVtable)

// Purpose: The destructor of the exception classes above (forwards to
// exception's destructor).
__declspec(naked) void HostExceptionDestroyThunk() {
    __asm jmp dword ptr [kExceptionDestroy]
}

// Purpose: Destroys an exception of the classes above and frees its memory
// when asked (scalar deleting destructor).
__declspec(naked) void HostRttiErrorDeletingDestructor() {
    __asm {
        push esi
        mov esi, ecx
        call dword ptr [kExceptionDestroyThunk]
        test byte ptr [esp+8], 1
        je kept
        push esi
        call dword ptr [kOperatorDeleteCall]
        pop ecx
    kept:
        mov eax, esi
        pop esi
        ret 4
    }
}

// Purpose: Destroys an `exception` and frees its memory when asked (scalar
// deleting destructor).
__declspec(naked) void HostExceptionDeletingDestructor() {
    __asm {
        push esi
        mov esi, ecx
        call dword ptr [kExceptionDestroy]
        test byte ptr [esp+8], 1
        je kept
        push esi
        call dword ptr [kOperatorDeleteCall]
        pop ecx
    kept:
        mov eax, esi
        pop esi
        ret 4
    }
}

// Purpose: The message of an exception (what()): its text, or "Unknown
// exception" when it has none.
__declspec(naked) void HostExceptionWhat() {
    __asm {
        mov eax, dword ptr [ecx+4]
        test eax, eax
        jne done
        mov eax, dword ptr [kUnknownExceptionText]
    done:
        ret
    }
}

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

// ---------------------------------------------------------------------------
// Tests. The originals are intact at their addresses in the injected build
// (platform rows are not hooked); each is run against the host version.

namespace s3re::msvc6 {
namespace {

#if S3RE_WITH_TESTS
using test::Context;

S3RE_CODE_CONSTANT std::uintptr_t kOriginalCxxFrameHandler = S3RE_CODE(0x0061ec26, HostCxxFrameHandler);
S3RE_CODE_CONSTANT std::uintptr_t kOriginalGlobalUnwind2 = S3RE_CODE(0x0061ee7c, HostGlobalUnwind2);
S3RE_CODE_CONSTANT std::uintptr_t kOriginalLocalUnwind2 = S3RE_CODE(0x0061eebe, HostLocalUnwind2);
S3RE_CODE_CONSTANT std::uintptr_t kOriginalNlgNotify = S3RE_CODE(0x0061ef52, HostNlgNotify);
S3RE_CODE_CONSTANT std::uintptr_t kOriginalIsReadable = S3RE_CODE(0x0062a9c1, HostIsReadable);
#endif  // S3RE_WITH_TESTS
constexpr std::uintptr_t kCxxThrowException = 0x0061f027;  // verified (ours in the injected build)
constexpr std::uintptr_t kSetSeTranslator = 0x00622a47;    // the game's _set_se_translator (verified)
constexpr std::uintptr_t kMalloc = 0x00621784;
constexpr std::uintptr_t kExceptionFromText = 0x006215c3;

// --- events ----------------------------------------------------------------

enum Event : std::uint32_t {
    kEventCatch = 0x1000,
    kEventUnwind = 0x2000,
    kEventCopy = 0x3000,
    kEventDestroy = 0x4000,
    kEventTranslate = 0x5000,
    kEventFrameResult = 0x6000,
    kEventTermination = 0x7000,
    kEventHandler = 0x8000,
};

std::vector<std::uint32_t> g_events;

void Record(std::uint32_t event, std::uint32_t value) {
    g_events.push_back(event);
    g_events.push_back(value);
}

}  // namespace
}  // namespace s3re::msvc6

// Shared with host_crt_eh_safeseh.asm.
extern "C" {
std::uint32_t g_hostEhTestRuntime = 0;   // the frame handler under test
std::uint32_t g_hostEhCatchResult = 0;   // the value the continuation returns
void HostEhTestFrame();
void HostEhTestCatch0();
void HostEhTestCatch1();
void HostEhTestCatch2();
void HostEhTestCatch3();
void HostEhTestUnwind0();
void HostEhTestUnwind1();
void HostEhTestUnwind2();
void HostEhTestUnwind3();
void HostEhTestTermination0();
void HostEhTestTermination1();
void HostEhTestTermination2();
void HostEhTestTermination3();
void HostEhTestGlobalUnwind();
void HostEhTestNlgNotify();
}

namespace s3re::msvc6 {
namespace {

// --- MSVC 6.0's exception tables (x86) ---------------------------------------

#pragma pack(push, 4)
struct TypeDescriptor {
    std::uint32_t vtable;
    void* spare;
    char name[24];
};
struct CatchableType {
    std::uint32_t properties;  // 1: a simple type (copied bitwise)
    const TypeDescriptor* type;
    std::int32_t mdisp, pdisp, vdisp;
    std::int32_t size;
    const void* copyFunction;
};
struct CatchableTypeArray2 {
    std::int32_t count;
    const CatchableType* types[2];
};
struct ThrowInfo {
    std::uint32_t attributes;  // 1: const
    const void* destructor;
    const void* forwardCompat;
    const CatchableTypeArray2* catchableTypes;
};
#if S3RE_WITH_TESTS
struct UnwindMapEntry {
    std::int32_t toState;
    const void* action;
};
struct HandlerType {
    std::uint32_t adjectives;  // 1 const, 2 volatile, 8 reference
    const TypeDescriptor* type;  // null: catch (...)
    std::int32_t catchObject;    // EBP-relative, 0: none
    const void* handler;
};
struct TryBlock {
    std::int32_t tryLow, tryHigh, catchHigh, count;
    const HandlerType* handlers;
};
struct FuncInfo {
    std::uint32_t magic;
    std::int32_t maxState;
    const UnwindMapEntry* unwindMap;
    std::uint32_t tryBlockCount;
    const TryBlock* tryBlocks;
    std::uint32_t ipMapCount;
    const void* ipMap;
};
#endif  // S3RE_WITH_TESTS
#pragma pack(pop)

#if S3RE_WITH_TESTS
constexpr std::uint32_t kMagic = 0x19930520;

const void* Code(void (*function)()) { return reinterpret_cast<const void*>(function); }
constexpr std::uint32_t kByReference = 8;
constexpr std::uint32_t kConst = 1;
constexpr std::int32_t kSlotA = -0x24;  // HostEhTestFrame's catch-object slots
constexpr std::int32_t kSlotB = -0x34;

struct TestObject {
    std::uint32_t value;
    std::uint32_t check;
};

// The thrown objects' members (thiscall).
TestObject* __fastcall TestObjectCopy(TestObject* self, void* /*edx*/, const TestObject* from) {
    const auto* source = from;
    Record(kEventCopy, source->value);
    auto* target = self;
    target->value = source->value + 1;
    target->check = source->check;
    return self;
}

void __fastcall TestObjectDestroy(TestObject* self, void* /*edx*/) {
    Record(kEventDestroy, self->value);
}

const TypeDescriptor kTypeDerived{game::vtables::kTypeInfo, nullptr, ".?AUHostEhDerived@@"};
const TypeDescriptor kTypeBase{game::vtables::kTypeInfo, nullptr, ".?AUHostEhBase@@"};
const TypeDescriptor kTypeBaseTwin{game::vtables::kTypeInfo, nullptr, ".?AUHostEhBase@@"};  // same name
const TypeDescriptor kTypeOther{game::vtables::kTypeInfo, nullptr, ".?AUHostEhOther@@"};
#endif  // S3RE_WITH_TESTS
const TypeDescriptor kTypeInt{game::vtables::kTypeInfo, nullptr, ".H"};

const CatchableType kCatchDerived{0, &kTypeDerived, 0, -1, 0, sizeof(TestObject), reinterpret_cast<const void*>(&TestObjectCopy)};
const CatchableType kCatchBase{0, &kTypeBase, 0, -1, 0, sizeof(TestObject), reinterpret_cast<const void*>(&TestObjectCopy)};
const CatchableType kCatchOther{0, &kTypeOther, 0, -1, 0, sizeof(TestObject), reinterpret_cast<const void*>(&TestObjectCopy)};
const CatchableType kCatchInt{1, &kTypeInt, 0, -1, 0, 4, nullptr};
const CatchableTypeArray2 kDerivedTypes{2, {&kCatchDerived, &kCatchBase}};
const CatchableTypeArray2 kOtherTypes{1, {&kCatchOther, nullptr}};
const CatchableTypeArray2 kIntTypes{1, {&kCatchInt, nullptr}};
const ThrowInfo kThrowDerived{0, reinterpret_cast<const void*>(&TestObjectDestroy), nullptr, &kDerivedTypes};
const ThrowInfo kThrowConstDerived{kConst, reinterpret_cast<const void*>(&TestObjectDestroy), nullptr, &kDerivedTypes};
const ThrowInfo kThrowOther{0, reinterpret_cast<const void*>(&TestObjectDestroy), nullptr, &kOtherTypes};
const ThrowInfo kThrowInt{0, nullptr, nullptr, &kIntTypes};

#if S3RE_WITH_TESTS
// Unwind maps: a frame with a try block over states 0..1 (state 1: an
// object constructed inside the try), and an inner frame without try
// blocks (states 0 and 1, two objects).
const UnwindMapEntry kTryUnwind[] = {
    {-1, Code(&HostEhTestUnwind0)}, {0, Code(&HostEhTestUnwind1)}, {-1, nullptr}};
const UnwindMapEntry kInnerUnwind[] = {{-1, Code(&HostEhTestUnwind2)}, {0, Code(&HostEhTestUnwind3)}};
const UnwindMapEntry kSafetyUnwind[] = {{-1, nullptr}, {-1, nullptr}};
const UnwindMapEntry kNestedUnwind[] = {
    {-1, nullptr}, {0, Code(&HostEhTestUnwind1)}, {0, nullptr}, {-1, nullptr}};

const HandlerType kSafetyHandlers[] = {{0, nullptr, 0, Code(&HostEhTestCatch3)}};
const HandlerType kRefBaseHandlers[] = {
    {kByReference, &kTypeOther, kSlotA, Code(&HostEhTestCatch0)},
    {kByReference, &kTypeBase, kSlotB, Code(&HostEhTestCatch1)},
    {0, nullptr, 0, Code(&HostEhTestCatch2)}};
const HandlerType kValueHandlers[] = {
    {0, &kTypeBase, kSlotA, Code(&HostEhTestCatch0)},
    {0, &kTypeInt, kSlotB, Code(&HostEhTestCatch1)},
    {0, nullptr, 0, Code(&HostEhTestCatch2)}};
const HandlerType kConstHandlers[] = {
    {kByReference, &kTypeBase, kSlotA, Code(&HostEhTestCatch0)},
    {kByReference | kConst, &kTypeBase, kSlotB, Code(&HostEhTestCatch1)},
    {0, nullptr, 0, Code(&HostEhTestCatch2)}};
const HandlerType kTwinHandlers[] = {
    {kByReference, &kTypeBaseTwin, kSlotA, Code(&HostEhTestCatch1)},
    {0, nullptr, 0, Code(&HostEhTestCatch2)}};
const HandlerType kNoMatchHandlers[] = {{kByReference, &kTypeOther, kSlotA, Code(&HostEhTestCatch0)}};
const HandlerType kInnerTryHandlers[] = {{kByReference, &kTypeOther, kSlotA, Code(&HostEhTestCatch0)}};
const HandlerType kOuterTryHandlers[] = {
    {kByReference, &kTypeBase, kSlotB, Code(&HostEhTestCatch1)}, {0, nullptr, 0, Code(&HostEhTestCatch2)}};

const TryBlock kSafetyTry[] = {{0, 0, 1, 1, kSafetyHandlers}};
const TryBlock kRefBaseTry[] = {{0, 1, 2, 3, kRefBaseHandlers}};
const TryBlock kValueTry[] = {{0, 1, 2, 3, kValueHandlers}};
const TryBlock kConstTry[] = {{0, 1, 2, 3, kConstHandlers}};
const TryBlock kTwinTry[] = {{0, 1, 2, 2, kTwinHandlers}};
const TryBlock kNoMatchTry[] = {{0, 1, 2, 1, kNoMatchHandlers}};
const TryBlock kNestedTry[] = {{1, 1, 2, 1, kInnerTryHandlers}, {0, 2, 3, 2, kOuterTryHandlers}};

const FuncInfo kSafetyInfo{kMagic, 2, kSafetyUnwind, 1, kSafetyTry, 0, nullptr};
const FuncInfo kRefBaseInfo{kMagic, 3, kTryUnwind, 1, kRefBaseTry, 0, nullptr};
const FuncInfo kValueInfo{kMagic, 3, kTryUnwind, 1, kValueTry, 0, nullptr};
const FuncInfo kConstInfo{kMagic, 3, kTryUnwind, 1, kConstTry, 0, nullptr};
const FuncInfo kTwinInfo{kMagic, 3, kTryUnwind, 1, kTwinTry, 0, nullptr};
const FuncInfo kNoMatchInfo{kMagic, 3, kTryUnwind, 1, kNoMatchTry, 0, nullptr};
const FuncInfo kNestedInfo{kMagic, 4, kNestedUnwind, 2, kNestedTry, 0, nullptr};
const FuncInfo kInnerInfo{kMagic, 2, kInnerUnwind, 0, nullptr, 0, nullptr};

// --- scenarios -----------------------------------------------------------------

enum class Throw { kNone, kDerived, kConstDerived, kOther, kInt, kAccessViolation };
#endif  // S3RE_WITH_TESTS
enum class CatchAction { kNone, kRethrow, kThrowInt };

#if S3RE_WITH_TESTS
struct Desc;
using BodyFn = void(__cdecl*)(Desc* desc, std::uint32_t frame);
struct Desc {
    const FuncInfo* info;  // +0
    std::int32_t state;    // +4
    BodyFn body;           // +8
    Desc* inner;
    Throw what;
};
using FrameFn = std::uint32_t(__cdecl*)(Desc* desc);

struct Scenario {
    const char* name;
    const FuncInfo* info;
    std::int32_t state;
    bool throughInner;  // an inner frame with two objects between
    Throw what;
    CatchAction onCatch;
    bool translator;
};

const Scenario kScenarios[] = {
    {"reference to a base", &kRefBaseInfo, 1, true, Throw::kDerived, CatchAction::kNone, false},
    {"base by value", &kValueInfo, 0, false, Throw::kDerived, CatchAction::kNone, false},
    {"int by value", &kValueInfo, 1, true, Throw::kInt, CatchAction::kNone, false},
    {"const object", &kConstInfo, 1, false, Throw::kConstDerived, CatchAction::kNone, false},
    {"type matched by name", &kTwinInfo, 1, true, Throw::kDerived, CatchAction::kNone, false},
    {"no matching clause", &kNoMatchInfo, 1, true, Throw::kDerived, CatchAction::kNone, false},
    {"rethrow", &kRefBaseInfo, 1, true, Throw::kDerived, CatchAction::kRethrow, false},
    {"throw in a catch block", &kRefBaseInfo, 0, false, Throw::kDerived, CatchAction::kThrowInt, false},
    {"other type", &kRefBaseInfo, 1, true, Throw::kOther, CatchAction::kNone, false},
    {"access violation", &kRefBaseInfo, 1, true, Throw::kAccessViolation, CatchAction::kNone, false},
    {"translated access violation", &kRefBaseInfo, 1, true, Throw::kAccessViolation, CatchAction::kNone,
     true},
    {"nested try blocks", &kNestedInfo, 1, true, Throw::kDerived, CatchAction::kNone, false},
    {"inner try block catches", &kNestedInfo, 1, false, Throw::kOther, CatchAction::kNone, false},
    {"no exception", &kRefBaseInfo, 1, true, Throw::kNone, CatchAction::kNone, false},
};
#endif  // S3RE_WITH_TESTS

CatchAction g_catchAction = CatchAction::kNone;
int g_catchDepth = 0;

void CxxThrow(void* object, const ThrowInfo* info) {
    S3RE_CALL(kCxxThrowException, Crt_CxxThrowException)(object, info);
}

#if S3RE_WITH_TESTS
void __cdecl BodyThrow(Desc* desc, std::uint32_t /*frame*/) {
    TestObject object{0x100 + static_cast<std::uint32_t>(desc->what), 0x5A5A5A5A};
    std::int32_t number = 0x1234;
    switch (desc->what) {
    case Throw::kNone:
        return;
    case Throw::kDerived:
        CxxThrow(&object, &kThrowDerived);
        break;
    case Throw::kConstDerived:
        CxxThrow(&object, &kThrowConstDerived);
        break;
    case Throw::kOther:
        CxxThrow(&object, &kThrowOther);
        break;
    case Throw::kInt:
        CxxThrow(&number, &kThrowInt);
        break;
    case Throw::kAccessViolation:
        *static_cast<volatile std::uint32_t*>(nullptr) = 1;
        break;
    }
}

void __cdecl BodyCallInner(Desc* desc, std::uint32_t /*frame*/) {
    const std::uint32_t result = reinterpret_cast<FrameFn>(&HostEhTestFrame)(desc->inner);
    Record(kEventFrameResult, result);
}

// The translator's object is static: the translator runs on the runtime's
// stack, whose depth differs between the two runtimes.
TestObject g_translatedObject;

void __cdecl Translate(unsigned int code, EXCEPTION_POINTERS* /*pointers*/) {
    Record(kEventTranslate, code);
    g_translatedObject = TestObject{0x200, 0x77};
    CxxThrow(&g_translatedObject, &kThrowDerived);
}
#endif  // S3RE_WITH_TESTS

}  // namespace
}  // namespace s3re::msvc6

extern "C" void __cdecl HostEhTest_OnCatch(std::uint32_t id, std::uint32_t frame) {
    using namespace s3re::msvc6;
    Record(kEventCatch, id);
    // The catch-object slots (references: the thrown object's address, a
    // static or a stack address in the same place in both runs).
    const auto* slots = reinterpret_cast<const std::uint32_t*>(frame - 0x34);
    for (int k = 0; k < 8; ++k) {
        Record(kEventCatch, slots[k]);
    }
    g_hostEhCatchResult = 0x100 + id;
    if (id == 3 || g_catchDepth > 0) {
        return;  // the safety frame's catch (...), or a nested catch
    }
    ++g_catchDepth;
    if (g_catchAction == CatchAction::kRethrow) {
        S3RE_CALL(kCxxThrowException, Crt_CxxThrowException)(nullptr, nullptr);
    } else if (g_catchAction == CatchAction::kThrowInt) {
        std::int32_t number = 0x4321;
        CxxThrow(&number, &kThrowInt);
    }
}

extern "C" void __cdecl HostEhTest_OnUnwind(std::uint32_t id, std::uint32_t /*frame*/) {
    s3re::msvc6::Record(s3re::msvc6::kEventUnwind, id);
}

extern "C" void __cdecl HostEhTest_OnTermination(std::uint32_t id) {
    s3re::msvc6::Record(s3re::msvc6::kEventTermination, id);
}

#define S3RE_HOST_EH_UNWIND_HANDLER(name, id)                                                         \
    extern "C" EXCEPTION_DISPOSITION __cdecl name(EXCEPTION_RECORD* record, void*, CONTEXT*, void*) { \
        s3re::msvc6::Record(s3re::msvc6::kEventHandler, (id) | (record->ExceptionFlags << 8));        \
        return ExceptionContinueSearch;                                                               \
    }
S3RE_HOST_EH_UNWIND_HANDLER(HostEhTest_UnwindHandlerA, 1)
S3RE_HOST_EH_UNWIND_HANDLER(HostEhTest_UnwindHandlerB, 2)
S3RE_HOST_EH_UNWIND_HANDLER(HostEhTest_UnwindHandlerC, 3)

namespace s3re::msvc6 {
#if S3RE_WITH_TESTS
namespace {

// The frame handler without the translator bridge: the "wrong version".
__declspec(naked) void WrongFrameHandler() {
    __asm jmp __CxxFrameHandler
}

std::uint32_t CurrentRegistration() {
    return static_cast<std::uint32_t>(__readfsdword(0));
}

// Runs a scenario with the given frame handler; returns the events.
std::vector<std::uint32_t> RunScenario(const Scenario& scenario, std::uint32_t runtime) {
    g_events.clear();
    g_hostEhTestRuntime = runtime;
    g_hostEhCatchResult = 0;
    g_catchAction = scenario.onCatch;
    g_catchDepth = 0;
    using SetTranslatorFn = void*(__cdecl*)(void*);
    const auto setTranslator = reinterpret_cast<SetTranslatorFn>(kSetSeTranslator);
    void* const previous = setTranslator(scenario.translator ? reinterpret_cast<void*>(&Translate) : nullptr);

    Desc inner{&kInnerInfo, 1, &BodyThrow, nullptr, scenario.what};
    Desc tested{scenario.info, scenario.state, scenario.throughInner ? &BodyCallInner : &BodyThrow, &inner,
                scenario.what};
    Desc safety{&kSafetyInfo, 0, &BodyCallInner, &tested, Throw::kNone};
    const std::uint32_t before = CurrentRegistration();
    const std::uint32_t result = reinterpret_cast<FrameFn>(&HostEhTestFrame)(&safety);
    Record(kEventFrameResult, result);
    Record(kEventFrameResult, CurrentRegistration() - before);

    setTranslator(previous);
    _set_se_translator(nullptr);
    return g_events;
}

bool CompareFrameHandler(Context& ctx, std::uint32_t runtime, bool quietOnDifference) {
    bool same = true;
    const _se_translator_function savedModern = _set_se_translator(nullptr);
    for (const Scenario& scenario : kScenarios) {
        const std::vector<std::uint32_t> original = RunScenario(scenario, kOriginalCxxFrameHandler);
        const std::vector<std::uint32_t> ours = RunScenario(scenario, runtime);
        if (original != ours) {
            same = false;
            if (!quietOnDifference) {
                ctx.Fail(__FILE__, __LINE__, "__CxxFrameHandler, scenario '%s': %u events (original) vs %u",
                         scenario.name, static_cast<unsigned>(original.size()),
                         static_cast<unsigned>(ours.size()));
                for (std::size_t k = 0; k < original.size() || k < ours.size(); ++k) {
                    S3RE_LOG("  %u: %08x %08x", static_cast<unsigned>(k),
                             k < original.size() ? original[k] : 0xFFFFFFFFu,
                             k < ours.size() ? ours[k] : 0xFFFFFFFFu);
                }
            }
        }
        if (!quietOnDifference) {
            // Each scenario ends in a catch or a normal return of the frames.
            S3RE_EXPECT(original.size() >= 4);
        }
    }
    _set_se_translator(savedModern);
    return same;
}

// --- __global_unwind2 / __local_unwind2 / _NLG_Notify -----------------------

std::vector<std::uint32_t> RunGlobalUnwind(std::uintptr_t function, test::Rng& rng) {
    g_events.clear();
    std::uint32_t registers[8] = {rng.Next32(), rng.Next32(), rng.Next32(), 0, 0, 0, 0, 0};
    reinterpret_cast<void(__cdecl*)(std::uintptr_t, std::uint32_t*)>(&HostEhTestGlobalUnwind)(function,
                                                                                               registers);
    std::vector<std::uint32_t> result = g_events;
    result.insert(result.end(), registers, registers + 8);
    return result;
}

#pragma pack(push, 4)
struct ScopeEntry {
    std::int32_t enclosing;
    std::uint32_t filter;  // 0: a __finally block
    const void* handler;
};
struct Eh3Registration {
    void* next;
    void* handler;
    const ScopeEntry* scopeTable;
    std::int32_t tryLevel;
};
#pragma pack(pop)

const ScopeEntry kScopes[] = {
    {-1, 0, Code(&HostEhTestTermination0)},
    {0, 1, Code(&HostEhTestTermination1)},  // an __except level: stepped over
    {0, 0, Code(&HostEhTestTermination2)},
    {2, 0, Code(&HostEhTestTermination3)},
};

struct LocalUnwindResult {
    std::vector<std::uint32_t> events;
    std::int32_t tryLevel;
    std::uint32_t registration;
    std::uint32_t nlg[4];
};

// Called through one function for both versions, with the same result
// object, so that EBP and [EBP+8] (which _NLG_Notify records) are the same.
__declspec(noinline) void RunLocalUnwindInto(LocalUnwindResult* result, std::uintptr_t function,
                                             std::uint32_t* nlg, std::int32_t start, std::int32_t stop) {
    g_events.clear();
    Eh3Registration registration{nullptr, nullptr, kScopes, start};
    const std::uint32_t before = CurrentRegistration();
    reinterpret_cast<void(__cdecl*)(Eh3Registration*, std::int32_t)>(function)(&registration, stop);
    result->events = g_events;
    result->tryLevel = registration.tryLevel;
    result->registration = CurrentRegistration() - before;
    std::memcpy(result->nlg, nlg, sizeof(result->nlg));
}

LocalUnwindResult RunLocalUnwind(std::uintptr_t function, std::uint32_t* nlg, std::int32_t start,
                                 std::int32_t stop) {
    static LocalUnwindResult shared;
    RunLocalUnwindInto(&shared, function, nlg, start, stop);
    return shared;
}

bool SameLocalUnwind(const LocalUnwindResult& a, const LocalUnwindResult& b) {
    return a.events == b.events && a.tryLevel == b.tryLevel && a.registration == b.registration &&
           std::memcmp(a.nlg, b.nlg, sizeof(a.nlg)) == 0;
}

std::uint32_t* OriginalNlg() { return &game::g_crtNlgDestination.get()[0]; }

void CompareUnwinding(Context& ctx) {
    test::Rng& rng = ctx.rng();
    // __global_unwind2: handlers A and B are unwound (flag 2), C stays.
    for (int round = 0; round < 50; ++round) {
        const std::uint64_t seed = rng.Next64();
        test::Rng a(seed), b(seed);
        const auto original = RunGlobalUnwind(kOriginalGlobalUnwind2, a);
        const auto ours = RunGlobalUnwind(reinterpret_cast<std::uintptr_t>(&HostGlobalUnwind2), b);
        if (!S3RE_EXPECT(original == ours)) {
            break;
        }
        S3RE_EXPECT(original.size() == 4 + 8);  // two handlers called
    }
    // __local_unwind2 over every start and stop level.
    std::uint32_t savedNlg[4];
    std::memcpy(savedNlg, OriginalNlg(), sizeof(savedNlg));
    for (std::int32_t start = -1; start <= 3; ++start) {
        for (std::int32_t stop = -2; stop <= 3; ++stop) {
            std::uint32_t initial[4] = {0x19930520, rng.Next32(), rng.Next32(), rng.Next32()};
            std::memcpy(OriginalNlg(), initial, sizeof(initial));
            std::memcpy(HostNlgDestination, initial, sizeof(initial));
            const auto original = RunLocalUnwind(kOriginalLocalUnwind2, OriginalNlg(), start, stop);
            const auto ours =
                RunLocalUnwind(reinterpret_cast<std::uintptr_t>(&HostLocalUnwind2), HostNlgDestination, start, stop);
            if (!S3RE_EXPECT(SameLocalUnwind(original, ours))) {
                S3RE_LOG("  __local_unwind2 start %d stop %d: level %d / %d, registration %x / %x, nlg %08x %08x %08x %08x / "
                         "%08x %08x %08x %08x, events %u / %u",
                         start, stop, original.tryLevel, ours.tryLevel, original.registration, ours.registration,
                         original.nlg[0], original.nlg[1], original.nlg[2], original.nlg[3], ours.nlg[0], ours.nlg[1],
                         ours.nlg[2], ours.nlg[3], static_cast<unsigned>(original.events.size()),
                         static_cast<unsigned>(ours.events.size()));
                for (std::size_t k = 0; k < original.events.size() || k < ours.events.size(); ++k) {
                    S3RE_LOG("    %08x %08x", k < original.events.size() ? original.events[k] : 0xFFFFFFFFu,
                             k < ours.events.size() ? ours.events[k] : 0xFFFFFFFFu);
                }
            }
        }
    }
    // _NLG_Notify on its own.
    for (int round = 0; round < 200; ++round) {
        std::uint32_t frame[4] = {rng.Next32(), rng.Next32(), rng.Next32(), rng.Next32()};
        const std::uint32_t target = rng.Next32();
        using NotifyCaller = void(__cdecl*)(std::uintptr_t, std::uint32_t, std::uint32_t*);
        const auto call = reinterpret_cast<NotifyCaller>(&HostEhTestNlgNotify);
        call(kOriginalNlgNotify, target, frame);
        call(reinterpret_cast<std::uintptr_t>(&HostNlgNotify), target, frame);
        if (!S3RE_EXPECT(std::memcmp(OriginalNlg(), HostNlgDestination, 16) == 0)) {
            break;
        }
    }
    std::memcpy(OriginalNlg(), savedNlg, sizeof(savedNlg));

    // 0x62a9c1: readable, null and no-access pointers.
    using IsReadableFn = std::int32_t(__stdcall*)(const std::uint32_t*);
    void* const noAccess = VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_NOACCESS);
    const std::uint32_t value = 0x56433230;
    const std::uint32_t* pointers[] = {&value, nullptr, static_cast<const std::uint32_t*>(noAccess),
                                       reinterpret_cast<const std::uint32_t*>(0x00400000)};
    for (const std::uint32_t* pointer : pointers) {
        const std::int32_t original = reinterpret_cast<IsReadableFn>(kOriginalIsReadable)(pointer);
        const std::int32_t ours = HostIsReadable(pointer);
        S3RE_EXPECT_EQ(original, ours);
    }
    VirtualFree(noAccess, 0, MEM_RELEASE);
}

// --- the exception classes ----------------------------------------------------

S3RE_CODE_CONSTANT std::uintptr_t kOriginalTypeInfoDestroy = S3RE_CODE(0x0061efc7, HostTypeInfoDestroy);
S3RE_CODE_CONSTANT std::uintptr_t kOriginalTypeInfoDeleting = S3RE_CODE(0x0061eff0, HostTypeInfoDeletingDestructor);
S3RE_CODE_CONSTANT std::uintptr_t kOriginalNonRttiCopy = S3RE_CODE(0x0061f8dc, HostNonRttiObjectCopy);
S3RE_CODE_CONSTANT std::uintptr_t kOriginalBadTypeidCopy = S3RE_CODE(0x0061f8f4, HostBadTypeidCopy);
S3RE_CODE_CONSTANT std::uintptr_t kOriginalDestroyThunk = S3RE_CODE(0x0061f90c, HostExceptionDestroyThunk);
S3RE_CODE_CONSTANT std::uintptr_t kOriginalRttiErrorDeleting = S3RE_CODE(0x0061fb1f, HostRttiErrorDeletingDestructor);
S3RE_CODE_CONSTANT std::uintptr_t kOriginalBadCastCopy = S3RE_CODE(0x0061fb3b, HostBadCastCopy);
S3RE_CODE_CONSTANT std::uintptr_t kOriginalExceptionDeleting = S3RE_CODE(0x006215a7, HostExceptionDeletingDestructor);
S3RE_CODE_CONSTANT std::uintptr_t kOriginalWhat = S3RE_CODE(0x00621660, HostExceptionWhat);

#pragma pack(push, 1)
struct ExceptionObject {
    std::uint32_t vtable;
    char* what;
    std::int32_t owned;
};
#pragma pack(pop)

char* GameMalloc(std::uint32_t size) {
    return static_cast<char*>(S3RE_CALL(kMalloc, Crt_Malloc)(size));
}

void MakeException(ExceptionObject* object, const char* text) {
    const char* const* argument = &text;
    test::RawCall call{};
    call.function = reinterpret_cast<const void*>(kExceptionFromText);
    call.ecx = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(object));
    const std::uint32_t args[1] = {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(argument))};
    call.args = args;
    call.count = 1;
    test::RawInvoke(&call);
}

test::RawCall Invoke(const void* function, void* self, std::uint32_t argument, std::uint32_t count, test::Rng& rng) {
    test::RawCall call{};
    call.function = function;
    call.ecx = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self));
    call.edx = rng.Next32();
    call.eax = rng.Next32();
    call.flags = test::RandomFlags(rng);
    static std::uint32_t args[1];
    args[0] = argument;
    call.args = args;
    call.count = count;
    test::RawInvoke(&call);
    return call;
}

struct ClassFunctions {
    const void* typeInfoDestroy;
    const void* typeInfoDeleting;
    const void* copies[3];
    const void* destroyThunk;
    const void* rttiErrorDeleting;
    const void* exceptionDeleting;
    const void* what;
};

const ClassFunctions kOriginalClasses{
    reinterpret_cast<const void*>(kOriginalTypeInfoDestroy),
    reinterpret_cast<const void*>(kOriginalTypeInfoDeleting),
    {reinterpret_cast<const void*>(kOriginalNonRttiCopy), reinterpret_cast<const void*>(kOriginalBadTypeidCopy),
     reinterpret_cast<const void*>(kOriginalBadCastCopy)},
    reinterpret_cast<const void*>(kOriginalDestroyThunk),
    reinterpret_cast<const void*>(kOriginalRttiErrorDeleting),
    reinterpret_cast<const void*>(kOriginalExceptionDeleting),
    reinterpret_cast<const void*>(kOriginalWhat)};

const ClassFunctions kHostClasses{reinterpret_cast<const void*>(&HostTypeInfoDestroy),
                                  reinterpret_cast<const void*>(&HostTypeInfoDeletingDestructor),
                                  {reinterpret_cast<const void*>(&HostNonRttiObjectCopy),
                                   reinterpret_cast<const void*>(&HostBadTypeidCopy),
                                   reinterpret_cast<const void*>(&HostBadCastCopy)},
                                  reinterpret_cast<const void*>(&HostExceptionDestroyThunk),
                                  reinterpret_cast<const void*>(&HostRttiErrorDeletingDestructor),
                                  reinterpret_cast<const void*>(&HostExceptionDeletingDestructor),
                                  reinterpret_cast<const void*>(&HostExceptionWhat)};

// A wrong what(): returns the text pointer without the fallback.
__declspec(naked) void WrongExceptionWhat() {
    __asm {
        mov eax, dword ptr [ecx+4]
        ret
    }
}

// What one class function did, comparable across the two versions (heap
// pointers replaced by whether they are null; texts compared by content).
struct ClassOutcome {
    std::uint32_t eax;  // relative to the object for functions that return this
    std::uint32_t popped;
    std::uint32_t vtable;
    std::uint32_t ownedOrNull;
    char text[32];

    bool operator==(const ClassOutcome& other) const {
        return eax == other.eax && popped == other.popped && vtable == other.vtable &&
               ownedOrNull == other.ownedOrNull && std::memcmp(text, other.text, sizeof(text)) == 0;
    }
};

std::vector<ClassOutcome> RunClassFunctions(const ClassFunctions& functions, std::uint64_t seed) {
    test::Rng rng(seed);
    std::vector<ClassOutcome> outcomes;
    const char* const texts[] = {"bad cast", "", "Access violation - no RTTI data!"};
    for (int round = 0; round < 30; ++round) {
        // type_info::~type_info and its deleting destructor (no freeing:
        // the object is not on the heap; flags bit 0 clear).
        {
            alignas(4) std::uint8_t storage[16] = {};
            auto* info = reinterpret_cast<TypeInfo*>(storage);
            info->vtable = rng.Next32();
            const bool withName = rng.Chance(1, 2);
            info->undecoratedName = withName ? GameMalloc(8) : nullptr;
            const bool deleting = rng.Chance(1, 2);
            const test::RawCall call = Invoke(deleting ? functions.typeInfoDeleting : functions.typeInfoDestroy,
                                              info, rng.Next32() & ~1u, deleting ? 1 : 0, rng);
            ClassOutcome outcome{};
            outcome.eax = deleting ? call.resultEax - static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(info))
                                   : 0;
            outcome.popped = call.popped;
            outcome.vtable = info->vtable;
            outcome.ownedOrNull = info->undecoratedName != nullptr;
            outcomes.push_back(outcome);
        }
        // The three copy constructors, then the destructor thunk / the
        // deleting destructors.
        for (int kind = 0; kind < 3; ++kind) {
            ExceptionObject source{};
            MakeException(&source, texts[rng.Below(3)]);
            source.owned = rng.Chance(1, 3) ? 0 : 1;
            ExceptionObject copy{rng.Next32(), reinterpret_cast<char*>(rng.Next32()), static_cast<std::int32_t>(rng.Next32())};
            const test::RawCall call =
                Invoke(functions.copies[kind], &copy,
                       static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&source)), 1, rng);
            ClassOutcome outcome{};
            outcome.eax = call.resultEax - static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&copy));
            outcome.popped = call.popped;
            outcome.vtable = copy.vtable;
            outcome.ownedOrNull = static_cast<std::uint32_t>(copy.owned) | ((copy.what == source.what) << 8);
            if (copy.what != nullptr) {
                std::strncpy(outcome.text, copy.what, sizeof(outcome.text) - 1);
            }
            outcomes.push_back(outcome);
            // what() of the copy, and of an exception without a text.
            // (EAX: the text; ECX and EDX unchanged, the flags of `test`.)
            ClassOutcome what{};
            test::RawCall whatCall = Invoke(functions.what, &copy, 0, 0, rng);
            what.eax = whatCall.resultEax == static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(copy.what));
            what.popped = whatCall.popped | ((whatCall.resultEdx ^ whatCall.edx) != 0) << 8;
            ExceptionObject empty{game::vtables::kCrtException, nullptr, 0};
            whatCall = Invoke(functions.what, &empty, 0, 0, rng);
            if (whatCall.resultEax != 0) {
                std::strncpy(what.text, reinterpret_cast<const char*>(whatCall.resultEax), sizeof(what.text) - 1);
            } else {
                what.popped |= 1u << 16;  // a null text (the wrong version's)
            }
            what.vtable = whatCall.resultFlags & test::kArithmeticFlags;
            what.ownedOrNull = whatCall.resultEcx - static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&empty));
            outcomes.push_back(what);
            // Destroy: the source through the thunk, the copy through one of
            // the deleting destructors (flags 0: not on the heap).
            test::RawCall destroy = Invoke(functions.destroyThunk, &source, 0, 0, rng);
            ClassOutcome destroyed{};
            destroyed.vtable = source.vtable;
            destroyed.popped = destroy.popped;
            outcomes.push_back(destroyed);
            const void* deleting = rng.Chance(1, 2) ? functions.rttiErrorDeleting : functions.exceptionDeleting;
            destroy = Invoke(deleting, &copy, 0, 1, rng);
            destroyed.vtable = copy.vtable;
            destroyed.popped = destroy.popped;
            destroyed.eax = destroy.resultEax - static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&copy));
            outcomes.push_back(destroyed);
        }
        // A deleting destructor that frees: an exception on the game's heap.
        {
            auto* object = reinterpret_cast<ExceptionObject*>(GameMalloc(sizeof(ExceptionObject)));
            MakeException(object, texts[rng.Below(3)]);
            const void* deleting = rng.Chance(1, 2) ? functions.rttiErrorDeleting : functions.exceptionDeleting;
            const test::RawCall destroy = Invoke(deleting, object, 1, 1, rng);
            ClassOutcome outcome{};
            outcome.eax = destroy.resultEax - static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(object));
            outcome.popped = destroy.popped;
            outcomes.push_back(outcome);
        }
    }
    return outcomes;
}

}  // namespace

S3RE_TEST(HostEh_MatchOriginal) {
    S3RE_EXPECT(CompareFrameHandler(ctx, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&HostCxxFrameHandler)),
                                    false));
    CompareUnwinding(ctx);
    const std::uint64_t seed = ctx.rng().Next64();
    const auto original = RunClassFunctions(kOriginalClasses, seed);
    const auto ours = RunClassFunctions(kHostClasses, seed);
    S3RE_EXPECT(original == ours);
}

S3RE_TEST(HostEh_ComparisonDetectsWrongImplementation) {
    // Forwarding to today's runtime without the game's SE translator: the
    // translated access violation is caught by catch (...) instead.
    S3RE_EXPECT(!CompareFrameHandler(
        ctx, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&WrongFrameHandler)), true));
    ClassFunctions wrong = kHostClasses;
    wrong.what = reinterpret_cast<const void*>(&WrongExceptionWhat);
    const std::uint64_t seed = ctx.rng().Next64();
    S3RE_EXPECT(!(RunClassFunctions(kOriginalClasses, seed) == RunClassFunctions(wrong, seed)));
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
