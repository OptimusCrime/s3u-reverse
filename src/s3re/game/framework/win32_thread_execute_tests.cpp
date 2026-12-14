// In-process tests of Win32::CThread::Execute 0x60e2d0 (win32_thread_execute.cpp).
//
// A fake thread (static, so both runs use the same address) whose vtable's
// OnStart / Main / OnExit record their calls with the thread's state and
// may throw, and whose HandleUnhandledException (slot 8) records the kind,
// the exception (for the static CStructuredException copy: its contents)
// and may throw itself. What they throw, from inside a frame that records
// its unwinding (test/unwind_marker.h, so "inner frames unwound, then the
// catch block" is compared):
//   - pointers through the game's throw infos (CHResult*, CException*,
//     CTimeout*, CAppNotActiveException*, CSocketError*, CMCIException*),
//   - a CStructuredException by value (message on the game heap, code,
//     record, context),
//   - Windows exceptions (RaiseException), with the game CRT's SE
//     translator set to a recording translator that throws such a
//     CStructuredException, or with none (then catch (...) takes them),
//     and a breakpoint (which nobody in Execute catches),
//   - std::out_of_range through the game's bitset::_Xran 0x559550 (catch
//     (exception&): DebugLog of what()),
//   - an unsigned int (a throw info made here: the game throws none), an
//     int and a char (the game's throw infos: catch (...)).
// The static copy (guard 0x7e8e28, object 0x7e8e30) starts constructed or
// not; it is saved and restored around each run. atexit 0x61e812 and
// DebugLog 0x428720 are recording jumps. Compared: EAX or the exception
// that came out (code, thrown pointer), the thread's state, the call log,
// the logged texts, the atexit calls and the static's contents (message by
// text). The stack below the caller is zeroed before each call, so the
// never-written allocator byte [ebp-0x11] is the same in both frames.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/structured_exception.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "log.h"
#include "msvc6/crt_thread_data.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/stack_fill.h"
#include "test/unwind_marker.h"

#include <windows.h>

#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Bitset_Xran(const void* self, void* edx);  // msvc6/exceptions.cpp
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

std::uint32_t __fastcall Win32_CThread_Execute(void* self, void* edx);
using ThreadExecuteFn = decltype(&Win32_CThread_Execute);
extern ThreadExecuteFn Original_Win32_CThread_Execute;

namespace {

using framework::CStructuredException;
using framework::CThread;

constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
constexpr std::uintptr_t kBitsetXran = 0x00559550;  // throws std::out_of_range by value
constexpr std::uintptr_t kAtExit = 0x0061e812;
constexpr std::uintptr_t kDebugLog = 0x00428720;
constexpr std::uint32_t kCxxExceptionCode = 0xE06D7363;
constexpr std::uint32_t kNoSlot = 0xFFFFFFFFu;
constexpr std::uint32_t kEndedState = 0x12;
constexpr std::uint32_t kExitAfterException = 0xFFFFFFFFu;

// Tags of the call log.
enum LogTag : std::uint32_t {
    kTagSlot = 0x100,  // + slot number
    kTagUnwound = 0xf1,
    kTagTranslator = 0x7a,
    kTagDebugLog = 0xd0,
    kTagAtExit = 0xae,
    kTagHandleUnhandled = 0x800,
    kTagOtherSlot = 0xbad,
};

// A throw info for `unsigned int` in MSVC 6.0's layout (no game code throws one).
#pragma pack(push, 4)
struct CatchableType {
    std::uint32_t properties;  // 1: a simple type
    std::uint32_t type;
    std::int32_t mdisp, pdisp, vdisp;
    std::int32_t size;
    std::uint32_t copy;
};
struct CatchableTypeArray {
    std::int32_t count;
    const CatchableType* types[1];
};
struct ThrowInfo {
    std::uint32_t attributes;
    std::uint32_t unwind;
    std::uint32_t forwardCompat;
    const CatchableTypeArray* catchable;
};
#pragma pack(pop)
const CatchableType kUnsignedIntType = {1, type_descriptor::kUnsignedInt, 0, -1, 0, 4, 0};
const CatchableTypeArray kUnsignedIntTypes = {1, {&kUnsignedIntType}};
const ThrowInfo kUnsignedIntThrowInfo = {0, 0, 0, &kUnsignedIntTypes};

enum class Thrown {
    kPointer,
    kStructured,
    kWindowsException,
    kBreakpoint,
    kStdOutOfRange,
    kUnsignedInt,
    kInt,
    kChar,
    kCount,
};

const std::uintptr_t kPointerThrowInfos[] = {
    throw_info::kCHResultPointer,         throw_info::kCExceptionPointer,  throw_info::kCTimeoutPointer,
    throw_info::kAppNotActiveException,   throw_info::kCSocketErrorPointer, throw_info::kCMCIExceptionPointer,
};
const std::uint32_t kWindowsCodes[] = {EXCEPTION_ACCESS_VIOLATION, EXCEPTION_INT_DIVIDE_BY_ZERO,
                                       EXCEPTION_FLT_OVERFLOW, 0xE0001234u, EXCEPTION_STACK_OVERFLOW};
const char* const kMessages[] = {"", "could not be specified", "x",
                                 "a structured exception message longer than thirty-one characters"};

struct Plan {
    std::uint32_t initialState = 1;
    bool onStartSetsState = false;
    std::uint32_t onStartState = 0;
    std::uint32_t mainResult = 0;
    std::uint32_t throwSlot = kNoSlot;  // 4, 5 or 6
    Thrown thrown = Thrown::kPointer;
    std::uintptr_t pointerThrowInfo = 0;
    std::uint32_t pointer = 0;
    std::uint32_t code = 0;  // the Windows exception's / the CStructuredException's
    std::uint32_t value = 0;  // the thrown unsigned int / int / char
    const char* message = "";
    std::uint64_t contentSeed = 0;  // the CStructuredException's record and context
    bool translator = false;
    bool staticConstructed = false;
    bool handlerThrows = false;
    std::uint32_t handlerPointer = 0;
};

struct Script {
    const Plan* plan = nullptr;
    std::vector<std::uint32_t> log;
    std::vector<std::string> texts;
};
Script* g_script = nullptr;

struct FakeThread {
    const void* vtable;
    std::uint8_t unk04[0x14];
    std::uint32_t state;  // +0x18
    std::uint8_t rest[0x20];
};
static_assert(offsetof(FakeThread, state) == offsetof(CThread, state));
FakeThread g_thread;

void Log(std::initializer_list<std::uint32_t> values) { g_script->log.insert(g_script->log.end(), values); }

void LogText(const char* text) {
    g_script->texts.push_back(text != nullptr ? text : "(null)");
}

// A CStructuredException as the translator builds it (message on the game
// heap; record and context from the plan, so both runs throw the same).
void MakeStructured(CStructuredException* e, std::uint32_t code) {
    std::memset(e, 0, sizeof(*e));
    e->base.vtable = vtables::kCStructuredException;
    e->base.vbase = vbtables::kCStructuredException;
    const char* message = g_script->plan->message;
    msvc6::String_AssignChars(&e->base.message, nullptr, message, msvc6::detail::Length(message));
    e->code = code;
    test::Rng content(g_script->plan->contentSeed);
    content.Fill(&e->record, sizeof(e->record));
    content.Fill(&e->context, sizeof(e->context));
}

using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t throwInfo);

[[noreturn]] void ThrowStructured(std::uint32_t code) {
    alignas(4) std::uint8_t object[sizeof(CStructuredException)];
    MakeStructured(reinterpret_cast<CStructuredException*>(object), code);
    S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(object, throw_info::kCStructuredException);
    __assume(false);
}

// The SE translator in the game CRT's thread data (cdecl (code, pointers)).
void __cdecl TestTranslator(std::uint32_t code, EXCEPTION_POINTERS* pointers) {
    Log({kTagTranslator, code, pointers->ExceptionRecord->ExceptionCode});
    ThrowStructured(code ^ 0x100);
}

void Throw() {
    const Plan& plan = *g_script->plan;
    switch (plan.thrown) {
        case Thrown::kPointer: {
            std::uint32_t pointer = plan.pointer;
            S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(&pointer, plan.pointerThrowInfo);
            break;
        }
        case Thrown::kStructured: ThrowStructured(plan.code);
        case Thrown::kWindowsException: RaiseException(plan.code, 0, 0, nullptr); break;
        case Thrown::kBreakpoint: RaiseException(EXCEPTION_BREAKPOINT, 0, 0, nullptr); break;
        case Thrown::kStdOutOfRange: {
            S3RE_CALL(kBitsetXran, msvc6::Bitset_Xran)(&g_thread, nullptr);
            break;
        }
        case Thrown::kUnsignedInt: {
            std::uint32_t value = plan.value;
            S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(&value, reinterpret_cast<std::uintptr_t>(&kUnsignedIntThrowInfo));
            break;
        }
        case Thrown::kInt: {
            std::uint32_t value = plan.value;
            S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(&value, throw_info::kInt);
            break;
        }
        case Thrown::kChar: {
            char value = static_cast<char>(plan.value);
            S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(&value, throw_info::kChar);
            break;
        }
        case Thrown::kCount: break;
    }
}

std::uint32_t RecordSlot(std::uint32_t slot) {
    const Plan& plan = *g_script->plan;
    Log({kTagSlot + slot, g_thread.state});
    if (slot == 4 && plan.onStartSetsState) {
        g_thread.state = plan.onStartState;
    }
    if (plan.throwSlot == slot) {
        test::ThrowUnwinding([] { Throw(); }, [] { Log({kTagUnwound}); });
    }
    return slot == 5 ? plan.mainResult : 0xdead0000u + slot;
}

std::uint32_t __fastcall SlotOnStart(void*, void*) { return RecordSlot(4); }
std::uint32_t __fastcall SlotMain(void*, void*) { return RecordSlot(5); }
std::uint32_t __fastcall SlotOnExit(void*, void*) { return RecordSlot(6); }
std::uint32_t __fastcall SlotOther(void*, void*) {
    Log({kTagOtherSlot});
    return 0;
}

void __fastcall SlotHandleUnhandled(void* self, void*, std::uint32_t kind, const void* exception) {
    const Plan& plan = *g_script->plan;
    const auto address = reinterpret_cast<std::uintptr_t>(exception);
    Log({kTagHandleUnhandled, self == &g_thread ? 1u : 0u, kind, address == g_caughtStructuredException.address() ? 1u
                                                                                                    : address});
    if (address == g_caughtStructuredException.address()) {
        const CStructuredException& e = g_caughtStructuredException.get();
        Log({e.base.vtable, e.base.vbase, e.code, e.record.ExceptionCode, e.context.Eip});
        LogText(msvc6::detail::CStr(&e.base.message));
    }
    if (plan.handlerThrows) {
        std::uint32_t pointer = plan.handlerPointer;
        S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(&pointer, throw_info::kCHResultPointer);
    }
}

const void* const g_vtable[9] = {
    reinterpret_cast<const void*>(&SlotOther),   reinterpret_cast<const void*>(&SlotOther),
    reinterpret_cast<const void*>(&SlotOther),   reinterpret_cast<const void*>(&SlotOther),
    reinterpret_cast<const void*>(&SlotOnStart), reinterpret_cast<const void*>(&SlotMain),
    reinterpret_cast<const void*>(&SlotOnExit),  reinterpret_cast<const void*>(&SlotOther),
    reinterpret_cast<const void*>(&SlotHandleUnhandled),
};

void __cdecl RecordDebugLog(const char* format, ...) {
    va_list args;
    va_start(args, format);
    const char* text = va_arg(args, const char*);
    va_end(args);
    Log({kTagDebugLog, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(format))});
    LogText(text);
}

int __cdecl RecordAtExit(std::uint32_t function) {
    Log({kTagAtExit, function});
    return 0;
}

struct Outcome {
    std::uint32_t eax = 0;
    bool escaped = false;
    std::uint32_t escapedCode = 0;
    std::uint32_t escapedPointer = 0;
    std::uint32_t state = 0;
    std::vector<std::uint32_t> log;
    std::vector<std::string> texts;
    std::uint8_t guard = 0;
    std::vector<std::uint8_t> copy;  // the static's bytes but the message's buffer pointer
    std::string copyText;
    bool operator==(const Outcome&) const = default;
};

int EscapeFilter(const EXCEPTION_POINTERS* info, Outcome* out) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    out->escaped = true;
    out->escapedCode = record->ExceptionCode;
    if (record->ExceptionCode == kCxxExceptionCode && record->NumberParameters >= 3 &&
        record->ExceptionInformation[1] != 0) {
        out->escapedPointer = *reinterpret_cast<const std::uint32_t*>(record->ExceptionInformation[1]);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

__declspec(noinline) void GuardedCall(ThreadExecuteFn fn, Outcome* out) {
    test::ZeroStackBelow();
    __try {
        out->eax = fn(&g_thread, nullptr);
    } __except (EscapeFilter(GetExceptionInformation(), out)) {
    }
}

const std::uintptr_t kStaticBegin = g_caughtStructuredGuard.address();  // the guard ... the end of the static copy
constexpr std::size_t kStaticBytes = 8 + sizeof(CStructuredException);

Outcome Run(ThreadExecuteFn fn, const Plan& plan) {
    Outcome out;
    Script script;
    script.plan = &plan;
    g_script = &script;
    std::memset(&g_thread, 0, sizeof(g_thread));
    g_thread.vtable = g_vtable;
    g_thread.state = plan.initialState;

    std::uint8_t savedStatic[kStaticBytes];
    std::memcpy(savedStatic, reinterpret_cast<const void*>(kStaticBegin), kStaticBytes);  // raw-ok: save/restore
    CStructuredException& copy = g_caughtStructuredException.get();
    if (plan.staticConstructed) {
        g_caughtStructuredGuard |= 1;
        std::memset(&copy, 0, sizeof(copy));  // an earlier copy (empty message)
        copy.base.vtable = vtables::kCStructuredException;
        copy.code = 0x5a5a5a5a;
    } else {
        g_caughtStructuredGuard &= static_cast<std::uint8_t>(~1u);
    }
    msvc6::ThreadData* const ptd = msvc6::CrtGetPtd();
    void* const savedTranslator = ptd->translator;
    ptd->translator = plan.translator ? reinterpret_cast<void*>(&TestTranslator) : nullptr;
    {
        test::ScopedJump atexitJump(kAtExit, reinterpret_cast<const void*>(&RecordAtExit));
        test::ScopedJump logJump(kDebugLog, reinterpret_cast<const void*>(&RecordDebugLog));
        GuardedCall(fn, &out);
    }
    ptd->translator = savedTranslator;

    out.state = g_thread.state;
    out.guard = g_caughtStructuredGuard;
    if (!plan.staticConstructed && (out.guard & 1) != 0) {
        const auto* bytes = reinterpret_cast<const std::uint8_t*>(&copy);
        out.copy.assign(bytes, bytes + sizeof(copy));
        std::memset(out.copy.data() + offsetof(CStructuredException, base.message.ptr), 0, 4);
        out.copyText = msvc6::detail::CStr(&copy.base.message);
        msvc6::String_TidyFree(&copy.base.message, nullptr);
    }
    std::memcpy(reinterpret_cast<void*>(kStaticBegin), savedStatic, kStaticBytes);  // raw-ok: save/restore
    out.log = std::move(script.log);
    out.texts = std::move(script.texts);
    g_script = nullptr;
    return out;
}

Plan RandomPlan(test::Rng& rng) {
    Plan p;
    p.initialState = rng.Chance(1, 2) ? 1 : rng.Next32();
    p.onStartSetsState = rng.Chance(1, 4);
    p.onStartState = rng.Next32();
    p.mainResult = rng.Chance(1, 4) ? 0 : rng.Next32();
    p.throwSlot = rng.Chance(1, 5) ? kNoSlot : 4 + rng.Below(3);
    p.thrown = static_cast<Thrown>(rng.Below(static_cast<std::uint32_t>(Thrown::kCount)));
    p.pointerThrowInfo = kPointerThrowInfos[rng.Below(std::size(kPointerThrowInfos))];
    p.pointer = rng.Chance(1, 8) ? 0 : rng.Next32();
    p.code = rng.Chance(1, 4) ? (rng.Next32() & ~0x10000000u) : kWindowsCodes[rng.Below(std::size(kWindowsCodes))];
    p.value = rng.Next32();
    p.message = kMessages[rng.Below(std::size(kMessages))];
    p.contentSeed = rng.Next64();
    p.translator = rng.Chance(1, 2);
    p.staticConstructed = rng.Chance(1, 3);
    p.handlerThrows = rng.Chance(1, 8);
    p.handlerPointer = rng.Next32();
    return p;
}

// What the original's runs went through (that the cases reach every path).
struct Coverage {
    int kinds[4] = {};
    int translated = 0;
    int logged = 0;
    int escaped = 0;
    int copied = 0;
    int atExit = 0;
    int unwoundBeforeCatch = 0;
    int normal = 0;
};

void Tally(const Outcome& out, Coverage* coverage) {
    const std::vector<std::uint32_t>& log = out.log;
    bool unwound = false;
    for (std::size_t k = 0; k < log.size(); ++k) {
        switch (log[k]) {
            case kTagHandleUnhandled:
                if (k + 2 < log.size() && log[k + 2] < 4) {
                    ++coverage->kinds[log[k + 2]];
                    coverage->unwoundBeforeCatch += unwound ? 1 : 0;
                }
                break;
            case kTagUnwound: unwound = true; break;
            case kTagTranslator: ++coverage->translated; break;
            case kTagDebugLog: ++coverage->logged; break;
            case kTagAtExit: ++coverage->atExit; break;
            default: break;
        }
    }
    coverage->escaped += out.escaped ? 1 : 0;
    coverage->copied += out.copy.empty() ? 0 : 1;
    coverage->normal += (!out.escaped && out.state == kEndedState && out.eax != kExitAfterException) ? 1 : 0;
}

int Compare(test::Context& ctx, ThreadExecuteFn candidate, int cases, Coverage* coverage = nullptr) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        const Plan plan = RandomPlan(ctx.rng());
        const Outcome expected = Run(Original_Win32_CThread_Execute, plan);
        const Outcome actual = Run(candidate, plan);
        if (coverage != nullptr) {
            Tally(expected, coverage);
        }
        if (!S3RE_EXPECT(expected == actual)) {
            ctx.Fail(__FILE__, __LINE__,
                     "  case %d: slot %d thrown %d code %08x translator %d static %d handler throws %d", i,
                     static_cast<int>(plan.throwSlot), static_cast<int>(plan.thrown), plan.code,
                     plan.translator ? 1 : 0, plan.staticConstructed ? 1 : 0, plan.handlerThrows ? 1 : 0);
            ctx.Fail(__FILE__, __LINE__, "    eax %08x/%08x escaped %d/%d %08x/%08x state %08x/%08x guard %u/%u",
                     expected.eax, actual.eax, expected.escaped ? 1 : 0, actual.escaped ? 1 : 0,
                     expected.escapedCode, actual.escapedCode, expected.state, actual.state, expected.guard,
                     actual.guard);
            for (std::size_t k = 0; k < expected.log.size() || k < actual.log.size(); ++k) {
                ctx.Fail(__FILE__, __LINE__, "    log[%u] %08x %08x", static_cast<unsigned>(k),
                         k < expected.log.size() ? expected.log[k] : 0xffffffffu,
                         k < actual.log.size() ? actual.log[k] : 0xffffffffu);
            }
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: bit 0 of the state kept after OnStart, and every exception
// reported as kind 3 by an SEH catch-all.
std::uint32_t __fastcall WrongExecute(void* self, void* /*edx*/) {
    auto* const thread = static_cast<CThread*>(self);
    const auto vtable = *static_cast<void* const* const*>(self);
    using Slot0 = std::uint32_t(__fastcall*)(void*, void*);
    using Slot8 = void(__fastcall*)(void*, void*, std::uint32_t, const void*);
    __try {
        thread->state = 5;
        reinterpret_cast<Slot0>(vtable[4])(self, nullptr);
        thread->state |= 2;
        const std::uint32_t result = reinterpret_cast<Slot0>(vtable[5])(self, nullptr);
        reinterpret_cast<Slot0>(vtable[6])(self, nullptr);
        thread->state = 0x12;
        return result;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        reinterpret_cast<Slot8>(vtable[8])(self, nullptr, 3, nullptr);
        thread->state = 0x12;
        return 0xFFFFFFFFu;
    }
}

}  // namespace

S3RE_TEST(Win32ThreadExecute_MatchOriginal) {
    Coverage coverage;
    Compare(ctx, &Win32_CThread_Execute, 1500, &coverage);
    for (int kind = 0; kind < 4; ++kind) {
        S3RE_EXPECT(coverage.kinds[kind] > 10);
    }
    S3RE_EXPECT(coverage.translated > 10);
    S3RE_EXPECT(coverage.logged > 10);
    S3RE_EXPECT(coverage.escaped > 10);
    S3RE_EXPECT(coverage.copied > 10);
    S3RE_EXPECT(coverage.atExit > 10);
    S3RE_EXPECT(coverage.unwoundBeforeCatch > 10);
    S3RE_EXPECT(coverage.normal > 10);
    S3RE_LOG("[test]   %s coverage: kinds %d %d %d %d, translated %d, logged %d, escaped %d, copied %d, "
             "atexit %d, unwound first %d, normal %d", ctx.name(), coverage.kinds[0], coverage.kinds[1], coverage.kinds[2],
             coverage.kinds[3], coverage.translated, coverage.logged, coverage.escaped, coverage.copied,
             coverage.atExit, coverage.unwoundBeforeCatch, coverage.normal);
}

S3RE_TEST(Win32ThreadExecute_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongExecute, 200) > 0);
}

}  // namespace s3re::game
