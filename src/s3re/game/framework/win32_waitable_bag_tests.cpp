// Differential tests of the waitable bag's waits and its list's find
// (win32_waitable_bag.cpp). A bag of 0..5 waitables (links inserted with
// WCIsvList::insert 0x60b430, each waitable's +8 a random handle) is shared
// by both runs (the waits don't change it). MsgWaitForMultipleObjects,
// GetLastError and PostQuitMessage are scripted fakes in S3.EXE's import
// table (MsgWaitFor's answers: a message, WAIT_TIMEOUT, an index, beyond
// the handles; drawn from the case's seed, after eight calls the loop is
// ended); ProcessMessage 0x60d740 is a recording stub (WM_QUIT now and
// then, an exit code written). Compared: EAX, the fakes' logs (with the
// handle arrays' contents), the DebugLog calls and the thrown exception
// (CTimeout, CHResult with its code; caught and deleted).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"

#include <intrin.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using framework::PtrSList;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall WCIsvList_Insert(s3re::watcom::IsvSList* self, void* edx, std::uint32_t node);  // framework/framework_small.cpp

std::uint32_t __fastcall Win32_CWin32WaitableBag_WaitForDispatchingMessages(void* self, void* edx,
                                                                            std::uint32_t queue,
                                                                            std::uint32_t timeout,
                                                                            std::uint32_t wakeMask);
std::uint32_t __fastcall Win32_CWin32WaitableBag_MsgWaitFor(void* self, void* edx, std::uint32_t timeout,
                                                            std::uint32_t wakeMask);
std::uint32_t __fastcall WCPtrSList_CWin32Waitable_Find(PtrSList* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall Win32_CWin32WaitableBag_WaitFor(void* self, void* edx, std::uint32_t timeout,
                                                         std::uint32_t throwOnTimeout);

using WaitDispatchingFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t queue,
                                                     std::uint32_t timeout, std::uint32_t wakeMask);
using MsgWaitForFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t timeout,
                                                std::uint32_t wakeMask);
using FindFn = std::uint32_t(__fastcall*)(PtrSList* self, void* edx, std::uint32_t index);
using WaitForFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t timeout,
                                             std::uint32_t throwOnTimeout);
extern WaitDispatchingFn Original_Win32_CWin32WaitableBag_WaitForDispatchingMessages;
extern MsgWaitForFn Original_Win32_CWin32WaitableBag_MsgWaitFor;
extern FindFn Original_WCPtrSList_CWin32Waitable_Find;

namespace {

constexpr std::uintptr_t kListInsert = 0x0060b430;      // WCIsvList::insert (verified)
constexpr std::uintptr_t kProcessMessage = 0x0060d740;  // Win32::CMessageQueue::ProcessMessage
constexpr std::uint32_t kMaxWaitables = 5;
constexpr std::uint32_t kForcedEnd = 8;
constexpr std::uintptr_t kCrtStart = 0x0061e4ef;  // the statically linked C runtime (and the EH funclets after it)
constexpr std::uintptr_t kCrtEnd = 0x00700000;  // past S3.EXE's code (raw-ok: a bound, not data)  // calls after which the fake ends the loop

struct BagView {
    std::uint32_t vtable;
    PtrSList list;
};
static_assert(sizeof(BagView) == 0x1c);

struct LinkNode {
    std::uint32_t next;
    std::uint32_t element;
};

struct Waitable {
    std::uint32_t words[4];  // +8: the handle
};

struct TestBag {
    BagView bag{};
    LinkNode links[kMaxWaitables]{};
    Waitable waitables[kMaxWaitables]{};
};

void BuildBag(test::Rng& rng, TestBag* t, std::uint32_t n) {
    std::memset(t, 0, sizeof(*t));
    t->bag.vtable = vtables::kCWin32WaitableBag;
    t->bag.list.vtable = vtables::kWaitablePtrSList;
    t->bag.list.unk04 = 0x7f;
    for (std::uint32_t i = 0; i < n; ++i) {
        rng.Fill(&t->waitables[i], sizeof(Waitable));
        t->links[i].next = 0;
        t->links[i].element = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&t->waitables[i]));
        S3RE_CALL(kListInsert, WCIsvList_Insert)(reinterpret_cast<s3re::watcom::IsvSList*>(&t->bag.list), nullptr,
                                                 static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&t->links[i])));
    }
}

// The scripted world of one run.
struct Script {
    test::Rng rng{0};
    std::uint32_t waits = 0;
    std::vector<std::uint32_t> log;
};
Script* g_script = nullptr;

std::uint32_t __stdcall FakeMsgWait(std::uint32_t count, const void* handles, std::int32_t waitAll,
                                    std::uint32_t timeout, std::uint32_t wakeMask) {
    Script& s = *g_script;
    s.log.insert(s.log.end(), {1, count, static_cast<std::uint32_t>(waitAll), timeout, wakeMask});
    const auto* h = static_cast<const std::uint32_t*>(handles);
    for (std::uint32_t i = 0; i < count; ++i) {
        s.log.push_back(h[i]);
    }
    ++s.waits;
    if (s.waits > kForcedEnd) {
        return count != 0 ? s.rng.Below(count) : 0x102;
    }
    const std::uint32_t roll = s.rng.Below(20);
    if (roll < 7) {
        return count;  // a message
    }
    if (roll < 8) {
        return 0x102;  // WAIT_TIMEOUT
    }
    if (roll < 14) {
        return count != 0 ? s.rng.Below(count) : count + 1;
    }
    if (roll < 17) {
        return 0xFFFFFFFFu;  // WAIT_FAILED
    }
    return count + 1 + s.rng.Below(0x90);
}

// WaitForMultipleObjects (WaitFor, s5): the same answers (a "message"
// result, count, is an index past the handles there), logged with a fixed
// wake mask.
std::uint32_t __stdcall FakeWait(std::uint32_t count, const void* handles, std::int32_t waitAll,
                                 std::uint32_t timeout) {
    return FakeMsgWait(count, handles, waitAll, timeout, 0x5eedu);
}

std::uint32_t __stdcall FakeGetLastError() {
    // The C runtime's exception dispatch (in the original's unwinding, not
    // ours) saves and restores the last error: not part of the comparison.
    const auto caller = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
    if (caller >= kCrtStart && caller < kCrtEnd) {
        return 0;
    }
    Script& s = *g_script;
    const std::uint32_t error = s.rng.Chance(1, 2) ? 0 : 1 + s.rng.Below(0x7fff);
    s.log.insert(s.log.end(), {2, error});
    return error;
}

void __stdcall FakePostQuitMessage(std::int32_t code) {
    g_script->log.insert(g_script->log.end(), {3, static_cast<std::uint32_t>(code)});
}

struct RunResult {
    std::uint32_t eax = 0;
    std::vector<std::uint32_t> log;
    std::vector<DebugLogCall> debugLog;
    test::CaughtException caught;
    bool operator==(const RunResult& o) const {
        return eax == o.eax && log == o.log && debugLog == o.debugLog && caught == o.caught;
    }
};

enum class WaitKind { Dispatching, MsgWaitFor, WaitFor };

struct Call {
    WaitDispatchingFn dispatching;
    MsgWaitForFn msgWaitFor;
    WaitForFn waitFor;
    WaitKind kind;
    BagView* bag;
    std::uint32_t queue, timeout, wakeMask;
};

std::uint32_t Invoke(const Call& c, test::CaughtException* caught) {
    std::uint32_t eax = 0xDEAD0000u;
    __try {
        switch (c.kind) {
        case WaitKind::Dispatching:
            eax = c.dispatching(c.bag, nullptr, c.queue, c.timeout, c.wakeMask);
            break;
        case WaitKind::MsgWaitFor:
            eax = c.msgWaitFor(c.bag, nullptr, c.timeout, c.wakeMask);
            break;
        case WaitKind::WaitFor:
            // wakeMask stands for throwOnTimeout (only its low byte counts).
            eax = c.waitFor(c.bag, nullptr, c.timeout, c.wakeMask);
            break;
        }
    } __except (test::CatchGameException(GetExceptionInformation(), caught)) {
    }
    return eax;
}

RunResult Run(const Call& c, std::uint64_t seed) {
    Script script;
    script.rng = test::Rng(seed);
    g_script = &script;
    RunResult result;
    {
        DebugLogRecorder recorder;
        result.eax = Invoke(c, &result.caught);
        result.debugLog = recorder.Take();
    }
    g_script = nullptr;
    result.log = script.log;
    return result;
}

struct WaitMembers {
    WaitDispatchingFn dispatching;
    MsgWaitForFn msgWaitFor;
    WaitForFn waitFor;
};

// The original WaitFor: its hook is S3RE_HOOK_ALWAYS in tooling/fast.cpp.
WaitForFn OriginalWaitFor() {
    std::uintptr_t address = 0;
    const void* original = nullptr;
    hooks::FindHook("CWin32WaitableBag_WaitFor", &address, &original);
    return reinterpret_cast<WaitForFn>(const_cast<void*>(original));
}

int CompareWaits(test::Context& ctx, const WaitMembers& ours, int cases) {
    MsgWaitForMultipleObjectsImport fakeWait = &FakeMsgWait;
    WaitForMultipleObjectsImport fakePlainWait = &FakeWait;
    test::PatchBytes(g_importWaitForMultipleObjects.address(), &fakePlainWait, 4);
    GetLastErrorImport fakeError = &FakeGetLastError;
    PostQuitMessageImport fakeQuit = &FakePostQuitMessage;
    test::PatchBytes(g_importMsgWaitForMultipleObjects.address(), &fakeWait, 4);
    test::PatchBytes(g_importGetLastError.address(), &fakeError, 4);
    test::PatchBytes(g_importPostQuitMessage.address(), &fakeQuit, 4);
    int failures = 0;
    {
        test::CalleeStubs stubs;
        stubs.Install<1, kProcessMessage>([](CGameData*, std::uint32_t self, const std::uint32_t* args) {
            Script& s = *g_script;
            const std::uint32_t code = s.rng.Next32();
            *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[0])) = code;
            const std::uint32_t roll = s.rng.Below(6);
            const std::uint32_t eax = roll < 2 ? 1 : (roll < 5 ? 0 : 2 + s.rng.Below(5));
            s.log.insert(s.log.end(), {4, self, code, eax});
            return eax;
        });
        for (int i = 0; i < cases && failures < 3; ++i) {
            TestBag bag;
            BuildBag(ctx.rng(), &bag, ctx.rng().Below(kMaxWaitables + 1));
            const auto kind = static_cast<WaitKind>(ctx.rng().Below(3));
            const std::uint32_t queue = ctx.rng().Next32();
            const std::uint32_t timeout = ctx.rng().Next32();
            std::uint32_t wakeMask = ctx.rng().Next32();
            if (kind == WaitKind::WaitFor && ctx.rng().Chance(1, 2)) {
                wakeMask &= 0xFFFFFF00u;  // throwOnTimeout's low byte 0: a timeout returns null
            }
            const std::uint64_t seed = ctx.rng().Next64();
            const Call original{Original_Win32_CWin32WaitableBag_WaitForDispatchingMessages,
                                Original_Win32_CWin32WaitableBag_MsgWaitFor,
                                OriginalWaitFor(),
                                kind,
                                &bag.bag,
                                queue,
                                timeout,
                                wakeMask};
            const Call candidate{ours.dispatching, ours.msgWaitFor, ours.waitFor, kind, &bag.bag, queue, timeout,
                                 wakeMask};
            const RunResult expected = Run(original, seed);
            const RunResult actual = Run(candidate, seed);
            if (!S3RE_EXPECT(expected == actual)) {
                ctx.Fail(__FILE__, __LINE__, "  case %d (%s): eax %08x / %08x, threw %d / %d, log %zu / %zu", i,
                         kind == WaitKind::Dispatching ? "dispatching"
                         : kind == WaitKind::MsgWaitFor ? "MsgWaitFor"
                                                        : "WaitFor",
                         expected.eax, actual.eax,
                         expected.caught.threw, actual.caught.threw, expected.log.size(), actual.log.size());
                std::size_t k = 0;
                while (k < expected.log.size() && k < actual.log.size() && expected.log[k] == actual.log[k]) {
                    ++k;
                }
                for (std::size_t m = k; m < k + 6; ++m) {
                    ctx.Fail(__FILE__, __LINE__, "    log[%zu] %08x / %08x", m,
                             m < expected.log.size() ? expected.log[m] : 0, m < actual.log.size() ? actual.log[m] : 0);
                }
                ++failures;
            }
        }
    }
    test::UnpatchBytes(g_importPostQuitMessage.address());
    test::UnpatchBytes(g_importGetLastError.address());
    test::UnpatchBytes(g_importMsgWaitForMultipleObjects.address());
    test::UnpatchBytes(g_importWaitForMultipleObjects.address());
    return failures;
}

int CompareFind(test::Context& ctx, FindFn ours, int cases) {
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        TestBag bag;
        BuildBag(ctx.rng(), &bag, ctx.rng().Below(kMaxWaitables + 1));
        const auto index = static_cast<std::uint32_t>(ctx.rng().Range(-2, kMaxWaitables + 2));
        if (!S3RE_EXPECT_EQ(Original_WCPtrSList_CWin32Waitable_Find(&bag.bag.list, nullptr, index),
                            ours(&bag.bag.list, nullptr, index))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: index %d", i, static_cast<int>(index));
            ++failures;
        }
    }
    return failures;
}

// Wrong: waits with another wake mask.
std::uint32_t __fastcall WrongDispatching(void* self, void* edx, std::uint32_t queue, std::uint32_t timeout,
                                          std::uint32_t wakeMask) {
    return Win32_CWin32WaitableBag_WaitForDispatchingMessages(self, edx, queue, timeout, wakeMask ^ 1);
}

// Wrong: a timeout never throws.
std::uint32_t __fastcall WrongWaitFor(void* self, void* edx, std::uint32_t timeout, std::uint32_t /*throwOnTimeout*/) {
    return Win32_CWin32WaitableBag_WaitFor(self, edx, timeout, 0);
}

// Wrong: index 0 is "not found".
std::uint32_t __fastcall WrongFind(PtrSList* self, void* edx, std::uint32_t index) {
    return index == 0 ? 0 : WCPtrSList_CWin32Waitable_Find(self, edx, index);
}

}  // namespace

S3RE_TEST(Win32WaitableBag_MatchOriginal) {
    CompareWaits(ctx,
                 {&Win32_CWin32WaitableBag_WaitForDispatchingMessages, &Win32_CWin32WaitableBag_MsgWaitFor,
                  &Win32_CWin32WaitableBag_WaitFor},
                 4500);
    CompareFind(ctx, &WCPtrSList_CWin32Waitable_Find, 2000);
}

S3RE_TEST(Win32WaitableBag_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareWaits(probe,
                             {&WrongDispatching, &Win32_CWin32WaitableBag_MsgWaitFor,
                              &Win32_CWin32WaitableBag_WaitFor},
                             3000) > 0);
    test::Context probe3(ctx.name(), 3, /*quiet=*/true);
    S3RE_EXPECT(CompareWaits(probe3,
                             {&Win32_CWin32WaitableBag_WaitForDispatchingMessages,
                              &Win32_CWin32WaitableBag_MsgWaitFor, &WrongWaitFor},
                             3000) > 0);
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    S3RE_EXPECT(CompareFind(probe2, &WrongFind, 2000) > 0);
}

}  // namespace s3re::game
