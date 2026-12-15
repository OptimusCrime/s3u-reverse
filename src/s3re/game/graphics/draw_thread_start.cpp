// CDrawThread::OnStart (0x0042c390; Dirk\dialog.cpp's unit, wip/dialog-r12):
// the draw thread's Win32::CThread slot 4 (CThread::Execute calls it once
// before the step loop; its EAX is ignored). Layout of the thread as in
// draw_thread_steps.cpp.
//
// Inside try { }:
//   the base OnStart: DirectX::CGameThread::OnStart 0x5b6160 when +0x68 (no
//   drawer: the menus' thread) is set, else CGameDrawThread::OnStart
//   0x5b65d0; message 0x800 with +0x6c to the application's message thread
//   (g_app + 0xc, CMessagedThread::PostThreadMessage 0x60f480(0x800, +0x6c,
//   0)); SignalFrameDone 0x42c810; DebugLog "CDrawThread::Initialisierung
//   abgeschlossen"; +0x69 (initialized) = 1.
// The catches (FuncInfo 0x66e618), in order:
//   1. DirectX::CAppNotActiveException* e: DebugLog("DRAW: Error during
//      Init %s", e->Describe() (slot 1, into a local string; its text or
//      "")), the string's destructor (inlined ~string), delete e (slot 0
//      with 1, if not null). OnStart ends (the rest of the try is skipped).
//   2. DirectX::CDirectDrawException* e: the same DebugLog; then when its
//      code (+0x18, the folded getter 0x613900) is DDERR_NOEXCLUSIVEMODE:
//      DebugLog "DRAW: DDERR_NOEXCLUSIVEMODE", delete e, end; otherwise
//      rethrown.
//   3. Win32::CException* e: the same DebugLog, rethrown.
//   4. catch (...): DebugLog "DRAW: Error during Init", rethrown.
//
// Ours: one SEH filter picks the clause in that order (matching the thrown
// type as MSVC's handler does, msvc6/catch_match.h) and saves the exception
// (msvc6::SaveForRethrow); the clause's body runs in the __except block,
// after the frames between the throw and OnStart are unwound, as in the
// original, and a rethrow raises the saved exception again
// (msvc6::Rethrow; b2-part4, was done in the filter before).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/unwind_marker.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CMessagedThread_PostThreadMessage(void* self, void*, std::uint32_t message, std::uint32_t wParam, std::uint32_t lParam);  // framework/win32_synchronize.cpp
std::uint32_t __fastcall CDrawThread_SignalFrameDone(void* self, void*);  // graphics/draw_thread.cpp
std::uint32_t __fastcall GetMemberDword18(void* self, void*);  // framework/win32_exception_copies.cpp

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kGameThreadOnStart = S3RE_CODE(0x005b6160, DirectX_CGameThread_OnStart);      // DirectX::CGameThread::OnStart (ours)
S3RE_CODE_CONSTANT std::uintptr_t kGameDrawThreadOnStart = S3RE_CODE(0x005b65d0, DirectX_CGameDrawThread_OnStart);  // DirectX::CGameDrawThread::OnStart (ours)
constexpr std::uintptr_t kPostThreadMessage = 0x0060f480;      // Win32::CMessagedThread::PostThreadMessage (ours)
constexpr std::uintptr_t kSignalFrameDone = 0x0042c810;        // CDrawThread::SignalFrameDone (ours)
constexpr std::uintptr_t kExceptionCode = 0x00613900;          // GetMemberDword18 (the folded getter, ours)

constexpr std::uint32_t kMessageThreadStarted = 0x800;   // to the application's message thread
constexpr std::int32_t kAppMessageThread = 0x0c;         // g_app's CMessagedThread part
constexpr std::uint32_t kDDErrNoExclusiveMode = 0x887600e1u;
constexpr std::uint32_t kSlotDelete = 0;    // scalar deleting destructor (1)
constexpr std::uint32_t kSlotDescribe = 1;  // (std::string* out) -> out

constexpr char kAppNotActiveName[] = ".PAVCAppNotActiveException@DirectX@@";
constexpr char kDirectDrawExceptionName[] = ".PAVCDirectDrawException@DirectX@@";
constexpr char kWin32ExceptionName[] = ".PAVCException@Win32@@";

#pragma pack(push, 1)
struct DrawThreadStart {
    void* const* vtable;          // +0x00
    std::uint8_t unk04[0x68 - 0x04];
    std::uint8_t no_drawer;       // +0x68 the menus' draw thread (CGameThread's OnStart)
    std::uint8_t initialized;     // +0x69
    std::uint8_t unk6a[2];
    std::uint32_t start_wparam;   // +0x6c
};
#pragma pack(pop)
static_assert(offsetof(DrawThreadStart, no_drawer) == 0x68);
static_assert(offsetof(DrawThreadStart, start_wparam) == 0x6c);

using MemberFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using PostFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t message, std::uint32_t wParam,
                                          std::uint32_t lParam);
using DescribeFn = msvc6::String*(__fastcall*)(void* self, void* edx, msvc6::String* out);
using DeleteFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t flags);

template <typename Fn>
Fn Slot(void* object, std::uint32_t slot) {
    return reinterpret_cast<Fn>((*static_cast<void* const* const*>(object))[slot]);
}

// The try block (0x42c3ba..0x42c3fa).
void Start(DrawThreadStart* self) {
    reinterpret_cast<MemberFn>(self->no_drawer != 0 ? kGameThreadOnStart : kGameDrawThreadOnStart)(self, nullptr);
    S3RE_CALL_AS(kPostThreadMessage, Win32_CMessagedThread_PostThreadMessage, PostFn)(reinterpret_cast<std::uintptr_t>(g_app.get()) + kAppMessageThread,
                                                 nullptr, kMessageThreadStarted, self->start_wparam, 0);
    S3RE_CALL(kSignalFrameDone, CDrawThread_SignalFrameDone)(self, nullptr);
    GameDebugLog(texts::kDrawInitDone);
    self->initialized = 1;
}

// DebugLog("DRAW: Error during Init %s", e->Describe()), the local string
// destroyed.
void LogDescription(void* caught) {
    msvc6::String text{};
    const msvc6::String* described = Slot<DescribeFn>(caught, kSlotDescribe)(caught, nullptr, &text);
    GameDebugLog(texts::kDrawInitErrorText, msvc6::detail::CStr(described));
    msvc6::String_Destroy(&text, nullptr);
}

void DeleteCaught(void* caught) {
    if (caught != nullptr) {
        Slot<DeleteFn>(caught, kSlotDelete)(caught, nullptr, 1);
    }
}

enum class Handled { kNone, kAppNotActive, kDirectDraw, kWin32, kAll };

struct Catch {
    Handled handled = Handled::kNone;
    void* object = nullptr;
};

// The four catch clauses, in order: which one takes the exception (all of
// them do; catch (...) takes the rest). The exception is saved for the
// rethrows; if it can't be (never for the game's pointer throws), the
// clause's body runs here and the exception goes on unchanged.
int StartFilter(const EXCEPTION_POINTERS* info, Catch* out, msvc6::SavedException* saved) {
    const EXCEPTION_RECORD* const record = info->ExceptionRecord;
    msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCAppNotActiveExceptionPointer, kAppNotActiveName);
    if (match.matched) {
        out->handled = Handled::kAppNotActive;
    } else if ((match = msvc6::MatchPointerCatch(record, type_descriptor::kCDirectDrawExceptionPointer,
                                                 kDirectDrawExceptionName))
                   .matched) {
        out->handled = Handled::kDirectDraw;
    } else if ((match = msvc6::MatchPointerCatch(record, type_descriptor::kCWin32ExceptionPointer,
                                                 kWin32ExceptionName))
                   .matched) {
        out->handled = Handled::kWin32;
    } else {
        out->handled = Handled::kAll;
    }
    out->object = match.object;
    if (msvc6::SaveForRethrow(info, saved)) {
        return EXCEPTION_EXECUTE_HANDLER;
    }
    switch (out->handled) {  // fallback: the body in the search phase
    case Handled::kAppNotActive:
        return EXCEPTION_EXECUTE_HANDLER;
    case Handled::kDirectDraw:
        LogDescription(out->object);
        return S3RE_CALL(kExceptionCode, GetMemberDword18)(out->object, nullptr) == kDDErrNoExclusiveMode
                   ? EXCEPTION_EXECUTE_HANDLER
                   : EXCEPTION_CONTINUE_SEARCH;
    case Handled::kWin32:
        LogDescription(out->object);
        return EXCEPTION_CONTINUE_SEARCH;
    default:
        GameDebugLog(texts::kDrawInitError);
        return EXCEPTION_CONTINUE_SEARCH;
    }
}

// The catch blocks (0x42c40e..): after the inner frames are unwound.
void HandleStartException(const Catch& caught, msvc6::SavedException* saved) {
    switch (caught.handled) {
    case Handled::kAppNotActive:
        LogDescription(caught.object);
        DeleteCaught(caught.object);
        return;
    case Handled::kDirectDraw:
        if (saved->saved) {
            LogDescription(caught.object);
            if (S3RE_CALL(kExceptionCode, GetMemberDword18)(caught.object, nullptr) != kDDErrNoExclusiveMode) {
                msvc6::Rethrow(saved);
            }
        }
        GameDebugLog(texts::kDrawNoExclusiveMode);
        DeleteCaught(caught.object);
        return;
    case Handled::kWin32:
        LogDescription(caught.object);
        msvc6::Rethrow(saved);
    default:
        GameDebugLog(texts::kDrawInitError);
        msvc6::Rethrow(saved);
    }
}

}  // namespace

using OnStartFn = void(__fastcall*)(void* self, void* edx);

// Purpose: Starts the draw thread: the DirectX thread start (with or
// without the in-game drawer), tells the application thread, signals the
// first frame; a lost exclusive mode or an inactive application is logged
// and tolerated.
void __fastcall CDrawThread_OnStart(void* self, void* /*edx*/) {
    Catch caught;
    msvc6::SavedException saved;
    saved.saved = false;
    __try {
        Start(static_cast<DrawThreadStart*>(self));
    } __except (StartFilter(GetExceptionInformation(), &caught, &saved)) {
        HandleStartException(caught, &saved);
    }
}

S3RE_HOOK(0x0042c390, CDrawThread_OnStart, OnStartFn, Original_CDrawThread_OnStart, CDrawThread_OnStart);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a thread image (random bytes, +0x68 either way), the callees as
// recording stubs (the code getter 0x613900 runs); one of them (by the
// case) throws: a fake exception
// object (vtable: a recording deleting destructor and a Describe that
// fills the string with nothing or a shared static text) under the throw
// info of a CAppNotActiveException*, a CDirectDrawException* (code
// DDERR_NOEXCLUSIVEMODE or another), a Win32::CHResult* (a CException), or
// a C++ exception of another type (an int); the test catches what comes
// out. Compared: the thread image, the stub calls, the DebugLog calls, the
// fake's calls, what came out.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
const std::uintptr_t kIntThrowInfo = throw_info::kInt;

struct Fake {
    void* const* vtable;
    std::uint8_t unk04[0x18 - 0x04];
    std::uint32_t code;  // +0x18
};

struct Script {
    std::vector<std::uint32_t> log;
    std::uint32_t throwAt = 0;   // 1..4: the callee that throws (0: none)
    std::uint32_t kind = 0;      // 0 AppNotActive, 1 DirectDraw, 2 CHResult, 3 int
    bool describeText = false;
    Fake fake{};
};
Script* g_script = nullptr;
char g_sharedText[16];  // a count byte, then "abc"

void* __fastcall FakeDelete(void* self, void*, std::uint32_t flags) {
    g_script->log.insert(g_script->log.end(), {0xde1u, flags});
    return self;
}
msvc6::String* __fastcall FakeDescribe(void*, void*, msvc6::String* out) {
    g_script->log.push_back(0xde5u);
    std::memset(out, 0, sizeof(*out));
    if (g_script->describeText) {
        out->ptr = g_sharedText + 1;
        out->len = 3;
        out->res = 3;
    }
    return out;
}
void* const g_fakeVtable[2] = {reinterpret_cast<void*>(&FakeDelete), reinterpret_cast<void*>(&FakeDescribe)};

void MaybeThrow(std::uint32_t at) {
    if (g_script->throwAt != at) {
        return;
    }
    using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t info);
    static const std::uintptr_t kInfos[] = {throw_info::kAppNotActiveException, throw_info::kDirectDrawException,
                                            throw_info::kCHResultPointer};
    if (g_script->kind == 3) {
        static int value = 7;
        S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(&value, kIntThrowInfo);
    }
    void* object = &g_script->fake;
    S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(&object, kInfos[g_script->kind]);
}

// The throw inside a frame that unwinds (a marker in the log): the catch
// blocks' DebugLog / Describe / delete must come after it.
void MaybeThrowUnwinding(std::uint32_t at) {
    test::ThrowUnwinding([at] { MaybeThrow(at); }, [] { g_script->log.push_back(0x0f1u); });
}

std::uint32_t Effect(CGameData*, std::uint32_t self, const std::uint32_t*) {
    return self ^ 0x5eed;
}

struct Outcome {
    std::vector<test::StubCall> calls;
    std::vector<std::uint32_t> log;
    std::vector<DebugLogCall> logs;
    std::uint8_t image[0x80];
    int escaped = 0;  // 1: an exception came out
};

constexpr std::uint32_t kAtBaseStart = 1;
constexpr std::uint32_t kAtPost = 2;
constexpr std::uint32_t kAtSignal = 3;

template <std::uint32_t At>
std::uint32_t ThrowingStub(CGameData* world, std::uint32_t self, const std::uint32_t* args) {
    MaybeThrowUnwinding(At);
    return Effect(world, self, args);
}

int EscapedFilter(const EXCEPTION_RECORD* record) {
    return record->ExceptionCode == 0xe06d7363u ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH;
}

int RunGuarded(OnStartFn fn, void* image) {
    __try {
        fn(image, nullptr);
    } __except (EscapedFilter(GetExceptionInformation()->ExceptionRecord)) {
        return 1;
    }
    return 0;
}

Outcome Run(std::uint64_t seed, const Script& base, OnStartFn fn) {
    Script script = base;
    script.fake.vtable = g_fakeVtable;
    g_script = &script;
    g_sharedText[0] = 2;
    std::memcpy(g_sharedText + 1, "abc", 4);
    Outcome out{};
    test::Rng rng(seed);
    rng.Fill(out.image, sizeof(out.image));
    out.image[0x68] = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : 1 + rng.Below(255));
    {
        test::CalleeStubs stubs;
        stubs.Install<0, kGameThreadOnStart>(&ThrowingStub<kAtBaseStart>);
        stubs.Install<0, kGameDrawThreadOnStart>(&ThrowingStub<kAtBaseStart>);
        stubs.Install<3, kPostThreadMessage>(&ThrowingStub<kAtPost>);
        stubs.Install<0, kSignalFrameDone>(&ThrowingStub<kAtSignal>);
        stubs.SetWorld(reinterpret_cast<CGameData*>(out.image));
        DebugLogRecorder recorder;
        out.escaped = RunGuarded(fn, out.image);
        out.calls = stubs.Take();
        out.logs = recorder.Take();
    }
    out.log = script.log;
    out.log.push_back(static_cast<std::uint8_t>(g_sharedText[0]));
    g_script = nullptr;
    return out;
}

bool Compare(test::Context& ctx, OnStartFn ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        const std::uint64_t seed = ctx.rng().Next64();
        Script script;
        script.throwAt = ctx.rng().Chance(1, 4) ? 0 : 1 + ctx.rng().Below(3);
        script.kind = ctx.rng().Below(4);
        script.describeText = ctx.rng().Chance(1, 2);
        script.fake.code = ctx.rng().Chance(1, 2) ? kDDErrNoExclusiveMode : 0x88760005u;
        const Outcome a = Run(seed, script, Original_CDrawThread_OnStart);
        const Outcome b = Run(seed, script, ours);
        const bool same = S3RE_EXPECT_EQ(a.escaped, b.escaped) && S3RE_EXPECT(a.calls == b.calls) &&
                          S3RE_EXPECT(a.log == b.log) && S3RE_EXPECT(a.logs == b.logs) &&
                          S3RE_EXPECT_MEM_EQ(a.image, b.image, sizeof(a.image));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: throw at %u, kind %u", i, script.throwAt, script.kind);
            return false;
        }
    }
    return true;
}

// Wrong: a lost exclusive mode is rethrown like any DirectDraw error.
void __fastcall WrongOnStart(void* self, void*) {
    __try {
        Start(static_cast<DrawThreadStart*>(self));
    } __except (EXCEPTION_CONTINUE_SEARCH) {
    }
}

// Wrong (the old order): a Win32::CException's description logged in the
// filter, before the throwing frame unwinds; the other clauses as ours.
int LogWin32First(const EXCEPTION_POINTERS* info, Catch* caught, msvc6::SavedException* saved) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(info->ExceptionRecord, type_descriptor::kCWin32ExceptionPointer, kWin32ExceptionName);
    if (match.matched &&
        !msvc6::MatchPointerCatch(info->ExceptionRecord, type_descriptor::kCDirectDrawExceptionPointer,
                                  kDirectDrawExceptionName)
             .matched) {
        LogDescription(match.object);
        return EXCEPTION_CONTINUE_SEARCH;
    }
    return StartFilter(info, caught, saved);
}

void __fastcall WrongOnStartLogFirst(void* self, void*) {
    Catch caught;
    msvc6::SavedException saved;
    saved.saved = false;
    __try {
        Start(static_cast<DrawThreadStart*>(self));
    } __except (LogWin32First(GetExceptionInformation(), &caught, &saved)) {
        HandleStartException(caught, &saved);
    }
}

}  // namespace

S3RE_TEST(CDrawThread_OnStart_MatchesOriginal) { Compare(ctx, &CDrawThread_OnStart, 2000); }

S3RE_TEST(CDrawThread_OnStart_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnStart, 400);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context order(ctx.name(), 1, /*quiet=*/true);
    Compare(order, &WrongOnStartLogFirst, 400);
    S3RE_EXPECT(order.failures() > 0);  // only the order of the log and the unwinding differs
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
