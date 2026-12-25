// MSVC 6.0 C runtime: atexit, the CRT's own two atexit registrations, and
// the compiler support routines the game's code calls (libs-r13).
//
//   0x0061e812 atexit(function), cdecl -> 0, or -1 when _onexit 0x61e794
//              (platform: the table and its lock) returns null.
//   0x0061e6ca / 0x0061e6d6: `push function; call atexit; pop ecx; ret`,
//              the registrations behind the initializer-table entry
//              0x61e6a0 (two function-local statics with empty
//              destructors): DebugLog's `ret` 0x428720 and the `ret`
//              0x61e6e2. Return atexit's result.
//   0x0061f027 _CxxThrowException(object, throwInfo), stdcall: raises the
//              C++ exception 0xe06d7363 (noncontinuable) with the
//              parameters 0x19930520, object, throwInfo, from the CRT's
//              record template 0x65db90, through RaiseException.
//   0x00622c30 __EH_prolog: called first by functions with C++ unwinding,
//              EAX = their handler. Pushes the state -1, the handler and
//              the current SEH registration (fs:[0]), makes that the new
//              registration, puts the caller's EBP where the return
//              address was and points EBP at it, then returns: the caller
//              continues with the frame `EBP = old EBP slot, [EBP-4] state,
//              [EBP-8] handler, [EBP-12] next registration`.
//   0x0061ff50 _chkstk: EAX = the size of the caller's locals. Touches the
//              stack once per 4 KB page from the top down (the guard
//              page), moves ESP down by EAX and returns with ECX restored
//              and EAX = the return address.
//   0x00621fc0 _longjmp(buffer, value), cdecl, never returns: unwinds the
//              SEH frames registered since setjmp (__global_unwind2
//              0x61ee7c), then the frame's try levels (the buffer's unwind
//              function if its cookie 'VC20' checks out through 0x62a9c1,
//              otherwise __local_unwind2 0x61eebe), tells the debugger
//              (_NLG_Notify 0x61ef52), restores EBP EBX EDI ESI ESP and
//              jumps to the saved return address with EAX = value (1 if 0).
//              The callees are platform (the SEH runtime) and called at
//              their addresses.
// The last three work on the caller's registers and stack, so ours are
// assembly as well (S3RE_HOOK_NAKED), in the original's instruction order.

#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/exception_record.h"
#include "msvc6/not_in_64bit.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uintptr_t __cdecl HostOnexit(std::uintptr_t function);  // host/host_mode.cpp (_onexit, the host's)
std::int32_t __cdecl Crt_atexit(std::uintptr_t function);    // below

namespace {

const auto CrtOnexit = S3RE_CALL(0x0061e794, HostOnexit);  // _onexit
const auto Atexit = S3RE_CALL(0x0061e812, Crt_atexit);

#ifndef _WIN64
// The SEH runtime's routines _longjmp calls (platform), by address.
const std::uint32_t kGlobalUnwind2 = S3RE_CODE(0x0061ee7c, HostGlobalUnwind2);    // __global_unwind2(registration)
const std::uint32_t kCheckJumpCookie = S3RE_CODE(0x0062a9c1, HostIsReadable);  // checks the buffer's 'VC20' cookie is readable
const std::uint32_t kLocalUnwind2 = S3RE_CODE(0x0061eebe, HostLocalUnwind2);     // __local_unwind2(registration, try level)
const std::uint32_t kNlgNotify = S3RE_CODE(0x0061ef52, HostNlgNotify);        // _NLG_Notify (EAX = target)
#endif

S3RE_CODE_CONSTANT std::uintptr_t kDebugLogReturn = S3RE_CODE(0x00428720, Hooked_DebugLog);  // DebugLog: a bare `ret`
S3RE_CODE_CONSTANT std::uintptr_t kEmptyReturn = S3RE_CODE(0x0061e6e2, HostEmptyDestructor);  // a bare `ret` after 0x61e6d6

}  // namespace

using RegistrationFn = std::int32_t(__cdecl*)();
using NakedFn = void(__cdecl*)();
using LongjmpFn = void(__cdecl*)(void* buffer, std::int32_t value);

std::int32_t __cdecl Crt_atexit(std::uintptr_t function);
std::int32_t __cdecl AtexitReg_61e6ca();
std::int32_t __cdecl AtexitReg_61e6d6();
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);
void Crt_EH_prolog();
void Crt_chkstk();
void __cdecl Crt_longjmp(void* buffer, std::int32_t value);

using AtexitFn = decltype(&Crt_atexit);
S3RE_HOOK(0x0061e812, Crt_atexit, AtexitFn, Original_Crt_atexit, Crt_atexit);
S3RE_HOOK(0x0061e6ca, AtexitReg_61e6ca, decltype(&AtexitReg_61e6ca), Original_AtexitReg_61e6ca, AtexitReg_61e6ca);
S3RE_HOOK(0x0061e6d6, AtexitReg_61e6d6, decltype(&AtexitReg_61e6d6), Original_AtexitReg_61e6d6, AtexitReg_61e6d6);
using CxxThrowFn = decltype(&Crt_CxxThrowException);
S3RE_HOOK(0x0061f027, Crt_CxxThrowException, CxxThrowFn, Original_Crt_CxxThrowException, Crt_CxxThrowException);
S3RE_HOOK_NAKED(0x00622c30, Crt_EH_prolog, NakedFn, Original_Crt_EH_prolog, Crt_EH_prolog);
S3RE_HOOK_NAKED(0x0061ff50, Crt_chkstk, NakedFn, Original_Crt_chkstk, Crt_chkstk);
S3RE_HOOK_NAKED(0x00621fc0, Crt_longjmp, LongjmpFn, Original_Crt_longjmp, Crt_longjmp);

// Purpose: Registers a function to run when the program exits (C runtime
// atexit; the destructors of the game's globals).
std::int32_t __cdecl Crt_atexit(std::uintptr_t function) {
    return CrtOnexit(function) != 0 ? 0 : -1;
}

// Purpose: The C runtime's registration of a function-local static's
// (empty) destructor: DebugLog's `ret`.
std::int32_t __cdecl AtexitReg_61e6ca() {
    return Atexit(kDebugLogReturn);
}

// Purpose: The same for a second function-local static: a bare `ret`.
std::int32_t __cdecl AtexitReg_61e6d6() {
    return Atexit(kEmptyReturn);
}

// Purpose: Throws a C++ exception (`throw object;` compiles to this): raises
// the Microsoft C++ exception with the object and its type information.
#ifdef _WIN64
#ifdef __clang__  // (the Microsoft compiler knows both without a declaration)
struct _ThrowInfo;
extern "C" [[noreturn]] void __stdcall _CxxThrowException(void* object, _ThrowInfo* info);
#endif
// (The 64-bit throw infos are the compiler's, relative to the program's base
// address, which its runtime adds as a fourth parameter.)
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo) {
    _CxxThrowException(object, static_cast<_ThrowInfo*>(const_cast<void*>(throwInfo)));
}
#else
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo) {
    game::CxxExceptionRecordTemplate record;
    std::memcpy(&record, &game::g_cxxExceptionTemplate.get(), sizeof(record));
    record.parameters[1] = static_cast<std::uint32_t>(ExceptionParameterOf(object));
    record.parameters[2] = static_cast<std::uint32_t>(ExceptionParameterOf(throwInfo));
    game::g_importRaiseException.get()(record.code, record.flags, record.parameterCount, record.parameters);
}
#endif

// Purpose: Sets up the exception-handling frame of a function with C++
// objects to unwind (the compiler's prologue helper).
#ifdef _WIN64
void Crt_EH_prolog() {
    NotIn64Bit("Crt_EH_prolog");
}
#else
__declspec(naked) void Crt_EH_prolog() {
    __asm {
        push -1                          // [EBP-4] the state: no object constructed yet
        push eax                         // [EBP-8] the function's handler
        mov eax, dword ptr fs:[0]
        push eax                         // [EBP-12] the previous registration
        mov eax, dword ptr [esp + 12]    // the return address
        mov dword ptr fs:[0], esp        // the new registration
        mov dword ptr [esp + 12], ebp    // the caller's EBP takes the return address's place
        lea ebp, [esp + 12]
        push eax
        ret
    }
}
#endif

// Purpose: Reserves a function's large stack frame page by page (the
// compiler's stack probe), so that the stack's guard page grows it.
#ifdef _WIN64
void Crt_chkstk() {
    NotIn64Bit("Crt_chkstk");
}
#else
__declspec(naked) void Crt_chkstk() {
    __asm {
        push ecx
        cmp eax, 0x1000
        lea ecx, [esp + 8]               // the caller's ESP before the call
        jb last_page
    next_page:
        sub ecx, 0x1000
        sub eax, 0x1000
        test dword ptr [ecx], eax        // touch the page
        cmp eax, 0x1000
        jae next_page
    last_page:
        sub ecx, eax
        mov eax, esp
        test dword ptr [ecx], eax
        mov esp, ecx                     // the new stack pointer
        mov ecx, dword ptr [eax]         // ECX as it was
        mov eax, dword ptr [eax + 4]     // the return address
        push eax
        ret
    }
}
#endif

// Purpose: longjmp (libpng's png_error): unwinds to the frame of the
// setjmp that filled the buffer and returns there once more with a value.
// Buffer: +0x00 EBP, +0x04 EBX, +0x08 EDI, +0x0c ESI, +0x10 ESP, +0x14 the
// return address, +0x18 the SEH registration, +0x1c the try level, +0x20
// the cookie 'VC20', +0x24 the unwind function (crt_setjmp.cpp).
#ifdef _WIN64
// (libpng uses the compiler's own setjmp and longjmp in 64 bits:
// thirdparty/png_create_read.cpp, png_error.cpp.)
void __cdecl Crt_longjmp(void* /*buffer*/, std::int32_t /*value*/) {
    NotIn64Bit("Crt_longjmp");
}
#else
__declspec(naked) void __cdecl Crt_longjmp(void* /*buffer*/, std::int32_t /*value*/) {
    __asm {
        mov ebx, dword ptr [esp + 4]     // the buffer
        mov ebp, dword ptr [ebx]
        mov esi, dword ptr [ebx + 24]    // setjmp's registration
        cmp esi, dword ptr fs:[0]
        je same_registration
        push esi
        call dword ptr [kGlobalUnwind2]  // unwind the frames registered since
        add esp, 4
    same_registration:
        cmp esi, 0
        je restore
        lea eax, [ebx + 32]
        push eax
        call dword ptr [kCheckJumpCookie]
        or eax, eax
        je local_unwind
        mov eax, dword ptr [ebx + 32]
        cmp eax, 0x56433230              // 'VC20': a buffer with an unwind function
        jne local_unwind
        mov eax, dword ptr [ebx + 36]
        or eax, eax
        je restore
        push ebx
        call eax                         // the buffer's unwind function
        jmp restore
    local_unwind:
        mov eax, dword ptr [ebx + 28]
        push eax                         // the try level at setjmp
        push esi
        call dword ptr [kLocalUnwind2]
        add esp, 8
    restore:
        push 0
        mov eax, dword ptr [ebx + 20]
        call dword ptr [kNlgNotify]
        mov edx, ebx
        mov ebx, dword ptr [edx + 4]
        mov edi, dword ptr [edx + 8]
        mov esi, dword ptr [edx + 12]
        mov eax, dword ptr [esp + 8]     // the value (_NLG_Notify popped its argument)
        cmp eax, 1
        adc eax, 0                       // 0 becomes 1
        mov esp, dword ptr [edx + 16]
        add esp, 4
        jmp dword ptr [edx + 20]
    }
}
#endif

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests.
// atexit and the two registrations: run original and ours, take each
// registration back off the CRT's table and compare it and the results.
// _CxxThrowException: thrown under SEH, the exception record (code, flags,
// parameters) compared. __EH_prolog / _chkstk: called from one call
// instruction with the same registers and stack; compared: the registers
// after the call, the stack around it and fs:[0]. _longjmp: back to a
// setjmp (the original _setjmp3) through nested __try / __finally frames
// of different depths and values 0..3; compared: the value, the order in
// which the __finally blocks ran, and the registers setjmp saved.

namespace {

std::uintptr_t PopRegistration() {
    std::uintptr_t*& end = game::g_onexitEnd.get();
    --end;
    return *end;
}

bool CompareRegistrations(test::Context& ctx, AtexitFn atexitOurs, RegistrationFn reg6ca, RegistrationFn reg6d6) {
    bool same = true;
    for (int k = 0; k < 8; ++k) {
        const std::uintptr_t function = k < 4 ? kDebugLogReturn : kEmptyReturn;
        const std::int32_t resultA = Original_Crt_atexit(function);
        const std::uintptr_t registeredA = PopRegistration();
        const std::int32_t resultB = atexitOurs(function);
        const std::uintptr_t registeredB = PopRegistration();
        same &= S3RE_EXPECT_EQ(resultA, resultB) && S3RE_EXPECT_EQ(registeredA, registeredB);
    }
    const std::int32_t resultA1 = Original_AtexitReg_61e6ca();
    const std::uintptr_t registeredA1 = PopRegistration();
    const std::int32_t resultB1 = reg6ca();
    const std::uintptr_t registeredB1 = PopRegistration();
    const std::int32_t resultA2 = Original_AtexitReg_61e6d6();
    const std::uintptr_t registeredA2 = PopRegistration();
    const std::int32_t resultB2 = reg6d6();
    const std::uintptr_t registeredB2 = PopRegistration();
    same &= S3RE_EXPECT_EQ(resultA1, resultB1) && S3RE_EXPECT_EQ(registeredA1, registeredB1) &&
            S3RE_EXPECT_EQ(registeredA1, kDebugLogReturn);
    same &= S3RE_EXPECT_EQ(resultA2, resultB2) && S3RE_EXPECT_EQ(registeredA2, registeredB2) &&
            S3RE_EXPECT_EQ(registeredA2, kEmptyReturn);
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "atexit registrations");
    }
    return same;
}

std::int32_t __cdecl WrongRegistration() {
    return Atexit(kDebugLogReturn + 1);
}

// _CxxThrowException under SEH: the record as the filter sees it.
struct ThrownRecord {
    DWORD code = 0;
    DWORD flags = 0;
    DWORD count = 0;
    ULONG_PTR parameters[EXCEPTION_MAXIMUM_PARAMETERS] = {};
};

int CaptureThrow(EXCEPTION_POINTERS* pointers, ThrownRecord* out) {
    const EXCEPTION_RECORD* record = pointers->ExceptionRecord;
    out->code = record->ExceptionCode;
    out->flags = record->ExceptionFlags;
    out->count = record->NumberParameters;
    for (DWORD i = 0; i < record->NumberParameters && i < EXCEPTION_MAXIMUM_PARAMETERS; ++i) {
        out->parameters[i] = record->ExceptionInformation[i];
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

bool Throw(CxxThrowFn thrower, void* object, const void* info, ThrownRecord* out) {
    __try {
        thrower(object, info);
    } __except (CaptureThrow(GetExceptionInformation(), out)) {
        return true;
    }
    return false;
}

bool CompareThrow(test::Context& ctx, CxxThrowFn ours) {
    test::Rng& rng = ctx.rng();
    bool same = true;
    for (int k = 0; k < 50; ++k) {
        // Addresses above 2 GB are never mapped here: the system reads the
        // throw info while it dispatches, and a random address below hit a
        // guard page once (0x80000001 instead of the C++ exception).
        constexpr std::uint32_t kNeverMapped = 0x80000000u;
        void* object = reinterpret_cast<void*>(static_cast<std::uintptr_t>(rng.Next32() | kNeverMapped));
        const void* info = reinterpret_cast<const void*>(static_cast<std::uintptr_t>(rng.Chance(1, 4) ? 0 : rng.Next32() | kNeverMapped));
        ThrownRecord a;
        ThrownRecord b;
        same &= S3RE_EXPECT(Throw(Original_Crt_CxxThrowException, object, info, &a));
        same &= S3RE_EXPECT(Throw(ours, object, info, &b));
        same &= S3RE_EXPECT_EQ(a.code, b.code) && S3RE_EXPECT_EQ(a.flags, b.flags) &&
                S3RE_EXPECT_EQ(a.count, b.count) && S3RE_EXPECT_MEM_EQ(a.parameters, b.parameters, sizeof(a.parameters));
    }
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "_CxxThrowException");
    }
    return same;
}

void __stdcall WrongThrow(void* object, const void* throwInfo) {
    Crt_CxxThrowException(const_cast<void*>(throwInfo), object);  // wrong: swapped
}

// The state after calling a stack helper from a fixed frame.
struct HelperState {
    std::uint32_t eax, ecx, edx, ebp, esp, fs0;
};

// Calls `helper` with EAX = `eaxValue` and its return address at the top of
// `area` (12 KB, used as the stack), records the registers and fs:[0], and
// undoes what the helper changed (ESP, EBP, fs:[0]). Neither helper touches
// EBX, ESI or EDI.
__declspec(noinline) void CallStackHelper(NakedFn helper, std::uint32_t eaxValue, std::uint8_t* area,
                                          HelperState* result) {
    __asm {
        mov edi, result
        mov esi, helper
        mov edx, eaxValue
        mov ecx, area
        push ebp
        mov eax, dword ptr fs:[0]
        push eax                              // restored below
        mov ebx, esp                          // our own stack pointer
        lea esp, [ecx + 0x3000]               // the helper's stack: the area's end
        mov eax, edx
        mov ecx, 0x13572468
        mov edx, 0x24681357
        mov ebp, 0x0badf00d
        call esi
        mov dword ptr [edi + 0], eax
        mov dword ptr [edi + 4], ecx
        mov dword ptr [edi + 8], edx
        mov dword ptr [edi + 12], ebp
        mov dword ptr [edi + 16], esp
        mov eax, dword ptr fs:[0]
        mov dword ptr [edi + 20], eax
        mov esp, ebx
        pop eax
        mov dword ptr fs:[0], eax
        pop ebp
    }
}

bool CompareStackHelper(test::Context& ctx, const char* name, NakedFn original, NakedFn ours,
                        std::uint32_t eaxLimit) {
    test::Rng& rng = ctx.rng();
    static std::uint8_t areaA[0x3000];
    static std::uint8_t areaB[0x3000];
    bool same = true;
    for (int k = 0; k < 200 && same; ++k) {
        const std::uint32_t eax = rng.Chance(1, 8) ? rng.Below(16) : rng.Below(eaxLimit);
        std::memset(areaA, 0x6c, sizeof(areaA));
        std::memset(areaB, 0x6c, sizeof(areaB));
        HelperState a{};
        HelperState b{};
        CallStackHelper(original, eax, areaA, &a);
        CallStackHelper(ours, eax, areaB, &b);
        // Addresses into the areas compare by their offsets.
        const auto offset = [](std::uint32_t value, const std::uint8_t* area) {
            const auto base = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(area));
            return value - base <= 0x3000 ? value - base : value;  // the end too (_chkstk with EAX 0); noqa-style: an address range
        };
        same &= S3RE_EXPECT_EQ(offset(a.eax, areaA), offset(b.eax, areaB)) && S3RE_EXPECT_EQ(a.ecx, b.ecx) &&
                S3RE_EXPECT_EQ(a.edx, b.edx) && S3RE_EXPECT_EQ(offset(a.ebp, areaA), offset(b.ebp, areaB)) &&
                S3RE_EXPECT_EQ(offset(a.esp, areaA), offset(b.esp, areaB)) &&
                S3RE_EXPECT_EQ(offset(a.fs0, areaA), offset(b.fs0, areaB));
        // The stack: compare the area, with addresses into it (the saved
        // registrations, EBPs) as offsets.
        for (std::size_t i = 0; i + 4 <= sizeof(areaA) && same; i += 4) {
            std::uint32_t wa;
            std::uint32_t wb;
            std::memcpy(&wa, areaA + i, 4);
            std::memcpy(&wb, areaB + i, 4);
            if (offset(wa, areaA) != offset(wb, areaB)) {
                same = S3RE_EXPECT_EQ(offset(wa, areaA), offset(wb, areaB));
            }
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "%s with EAX 0x%x", name, eax);
        }
    }
    return same;
}

__declspec(naked) void WrongEHProlog() {
    __asm {
        push -2                          // wrong: the state
        push eax
        mov eax, dword ptr fs:[0]
        push eax
        mov eax, dword ptr [esp + 12]
        mov dword ptr fs:[0], esp
        mov dword ptr [esp + 12], ebp
        lea ebp, [esp + 12]
        push eax
        ret
    }
}

// longjmp through __try / __finally frames.
struct JumpLog {
    int order[16];
    int count;
};

using SetjmpFn = std::int32_t(__cdecl*)(std::uint32_t* buffer, std::uint32_t count, ...);
const auto OriginalSetjmp = reinterpret_cast<SetjmpFn>(0x00621d18);  // _setjmp3 (ours or the original: verified)

__declspec(noinline) void Nest(LongjmpFn jump, std::uint32_t* buffer, std::int32_t value, int depth, JumpLog* log) {
    __try {
        if (depth == 0) {
            jump(buffer, value);
        } else {
            Nest(jump, buffer, value, depth - 1, log);
        }
    } __finally {
        if (log->count < 16) {
            log->order[log->count++] = depth;
        }
    }
}

struct JumpResult {
    std::int32_t value;
    std::uint32_t ebx, esi, edi;
};

// setjmp, then (first time) Nest ... longjmp; returns what setjmp returned
// the second time and the callee-saved registers then.
__declspec(noinline) void JumpOnce(LongjmpFn jump, std::uint32_t* buffer, std::int32_t value, int depth, JumpLog* log,
                                   JumpResult* result) {
    __asm {
        push ebx
        push esi
        push edi
        mov ebx, 0x11223344
        mov esi, 0x55667788
        mov edi, 0x99aabbcc
        push 0
        push buffer
        call OriginalSetjmp
        add esp, 8
        test eax, eax
        jne returned
        push log
        push depth
        push value
        push buffer
        push jump
        call Nest
        add esp, 20
        xor eax, eax                     // not reached
    returned:
        mov ecx, result
        mov dword ptr [ecx], eax
        mov dword ptr [ecx + 4], ebx
        mov dword ptr [ecx + 8], esi
        mov dword ptr [ecx + 12], edi
        pop edi
        pop esi
        pop ebx
    }
}

bool CompareLongjmp(test::Context& ctx, LongjmpFn ours) {
    test::Rng& rng = ctx.rng();
    bool same = true;
    for (int k = 0; k < 100 && same; ++k) {
        const std::int32_t value = static_cast<std::int32_t>(rng.Below(4)) - (rng.Chance(1, 8) ? 1 : 0);
        const int depth = static_cast<int>(rng.Below(6));
        std::uint32_t bufferA[16] = {};
        std::uint32_t bufferB[16] = {};
        JumpLog logA{};
        JumpLog logB{};
        JumpResult a{};
        JumpResult b{};
        JumpOnce(Original_Crt_longjmp, bufferA, value, depth, &logA, &a);
        JumpOnce(ours, bufferB, value, depth, &logB, &b);
        same &= S3RE_EXPECT_EQ(a.value, b.value) && S3RE_EXPECT_EQ(a.ebx, b.ebx) && S3RE_EXPECT_EQ(a.esi, b.esi) &&
                S3RE_EXPECT_EQ(a.edi, b.edi) && S3RE_EXPECT_EQ(logA.count, logB.count) &&
                S3RE_EXPECT_MEM_EQ(logA.order, logB.order, sizeof(logA.order)) &&
                S3RE_EXPECT_EQ(logA.count, depth + 1);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "longjmp value %d depth %d", value, depth);
        }
    }
    return same;
}

__declspec(naked) void WrongLongjmp() {
    __asm {
        mov eax, dword ptr [esp + 8]
        inc eax                          // wrong: the value
        mov dword ptr [esp + 8], eax
        jmp Crt_longjmp
    }
}

struct SupportOps {
    AtexitFn atexit;
    RegistrationFn reg6ca;
    RegistrationFn reg6d6;
    CxxThrowFn cxxThrow;
    NakedFn ehProlog;
    NakedFn chkstk;
    LongjmpFn longjmp;
};

const SupportOps kOurSupport{&Crt_atexit, &AtexitReg_61e6ca, &AtexitReg_61e6d6, &Crt_CxxThrowException,
                             &Crt_EH_prolog, &Crt_chkstk, &Crt_longjmp};

void CompareSupport(test::Context& ctx, const SupportOps& ours) {
    CompareRegistrations(ctx, ours.atexit, ours.reg6ca, ours.reg6d6) && CompareThrow(ctx, ours.cxxThrow) &&
        CompareStackHelper(ctx, "__EH_prolog", Original_Crt_EH_prolog, ours.ehProlog, 0xffffffffu) &&
        CompareStackHelper(ctx, "_chkstk", Original_Crt_chkstk, ours.chkstk, 0x2c00) &&
        CompareLongjmp(ctx, ours.longjmp);
}

}  // namespace

S3RE_TEST(CrtSupport_MatchOriginal) {
    CompareSupport(ctx, kOurSupport);
}

S3RE_TEST(CrtSupport_ComparisonDetectsWrongImplementation) {
    const auto expectCaught = [&](const SupportOps& wrong) {
        test::Context probe(ctx.name(), 0x5E240014, true);
        CompareSupport(probe, wrong);
        S3RE_EXPECT(probe.failures() > 0);
    };
    SupportOps wrong = kOurSupport;
    wrong.reg6d6 = &WrongRegistration;
    expectCaught(wrong);
    wrong = kOurSupport;
    wrong.cxxThrow = &WrongThrow;
    expectCaught(wrong);
    wrong = kOurSupport;
    wrong.ehProlog = &WrongEHProlog;
    expectCaught(wrong);
    wrong = kOurSupport;
    wrong.longjmp = reinterpret_cast<LongjmpFn>(&WrongLongjmp);
    expectCaught(wrong);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
