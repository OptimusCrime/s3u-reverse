// In-process tests of win32_thread_members.cpp (framework-r12): the
// CGameThread constructor, CMessagedThread::Start and
// CApplication::DetachFromMedium. Their callees are recording stubs
// (CalleeStubs; operator new and DetachModule cdecl/stdcall stubs of their
// own: new hands out blocks of a static pool, or null when the case says
// so); the objects are random bytes. Compared: the object bytes, EAX and
// the calls (pointers into the pool as pool offsets).

#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

void* __fastcall DirectX_CGameThread_Construct(void* self, void* edx);
std::uint32_t __fastcall Win32_CMessagedThread_Start(void* self, void* edx, void* parent);
std::uint32_t __fastcall Win32_CApplication_DetachFromMedium(void* self, void* edx, std::uint32_t all);
using GameThreadCtorFn = decltype(&DirectX_CGameThread_Construct);
using MessagedStartFn = decltype(&Win32_CMessagedThread_Start);
using DetachFromMediumFn = decltype(&Win32_CApplication_DetachFromMedium);
extern GameThreadCtorFn Original_DirectX_CGameThread_Construct;
extern MessagedStartFn Original_Win32_CMessagedThread_Start;
extern DetachFromMediumFn Original_Win32_CApplication_DetachFromMedium;

namespace {

constexpr std::uintptr_t kOperatorNew = 0x0061efb9;
constexpr std::uintptr_t kThreadConstruct = 0x0060df70;
constexpr std::uintptr_t kThreadStart = 0x0060e060;
constexpr std::uintptr_t kEventConstruct = 0x0060c510;
constexpr std::uintptr_t kEventCreate = 0x0060c530;
constexpr std::uintptr_t kSectionConstruct = 0x0060d650;
constexpr std::uintptr_t kGetTimeout = 0x0060df50;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;
constexpr std::uintptr_t kDetachModule = 0x0061b190;
constexpr std::uintptr_t kThrowHResult = 0x00611050;

// The pool operator new hands out (static: the same addresses for both runs).
alignas(16) std::uint8_t g_pool[0x200];
std::uint32_t g_poolNext = 0;
std::uint32_t g_newFailMask = 0;  // bit n: the n-th allocation fails
std::uint32_t g_newCount = 0;
std::vector<std::uint32_t>* g_log = nullptr;

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

// A pointer as recorded: pool and object offsets, else the value.
std::uint32_t Normalize(std::uint32_t value, const std::uint8_t* object) {
    if (value >= Word(g_pool) && value < Word(g_pool) + sizeof(g_pool)) {
        return 0x70000000u + (value - Word(g_pool));
    }
    if (value >= Word(object) && value < Word(object) + 0x100) {
        return 0x60000000u + (value - Word(object));
    }
    return value;
}

void* __cdecl FakeNew(std::uint32_t size) {
    g_log->push_back(0x4e455700u + size);
    const bool fails = (g_newFailMask >> (g_newCount++ & 31)) & 1;
    if (fails) {
        return nullptr;
    }
    void* const block = g_pool + g_poolNext;
    g_poolNext += (size + 15) & ~15u;
    return block;
}

std::uint32_t __fastcall FakeGetTimeout(std::uint32_t kind) {
    g_log->push_back(0x71AE0000u + kind);
    return 0x1234 + kind;
}

std::int32_t g_detachResult = 0;
std::int32_t __stdcall FakeDetachModule(std::uint32_t module, std::uint32_t flags) {
    g_log->push_back(0xDE7AC400u);
    g_log->push_back(module);
    g_log->push_back(flags);
    return g_detachResult;
}

// ThrowHResult (fastcall: expression, file; line, result, message): records
// and returns (the code after it is never reached in the game; both
// versions just free the message).
void __fastcall FakeThrowHResult(const char* expression, const char* file, std::uint32_t line, std::int32_t result,
                                 const msvc6::String* message) {
    g_log->push_back(0x7470C000u);
    g_log->push_back(Word(expression));
    g_log->push_back(Word(file));
    g_log->push_back(line);
    g_log->push_back(static_cast<std::uint32_t>(result));
    g_log->push_back(message->allocator);
    g_log->push_back(message->len);
    g_log->push_back(message->ptr == nullptr ? 0u : 1u);
}

struct Outcome {
    std::vector<std::uint8_t> object;
    std::uint32_t eax = 0;
    std::vector<std::uint32_t> log;
    std::vector<std::uint8_t> pool;
    bool operator==(const Outcome&) const = default;
};

// Runs `call` on a copy of `start` with every callee stubbed.
template <typename Call>
Outcome RunStubbed(const std::uint8_t (&start)[0x100], std::uint32_t failMask, Call call) {
    Outcome outcome;
    alignas(4) std::uint8_t object[0x100];
    std::memcpy(object, start, sizeof(object));
    std::memset(g_pool, 0xa5, sizeof(g_pool));
    g_poolNext = 0;
    g_newCount = 0;
    g_newFailMask = failMask;
    g_log = &outcome.log;
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(nullptr);
        const auto returnsThis = [](CGameData*, std::uint32_t self, const std::uint32_t*) { return self; };
        stubs.Install<2, kThreadConstruct>(returnsThis);
        stubs.Install<0, kEventConstruct>(returnsThis);
        stubs.Install<4, kEventCreate>();
        stubs.Install<0, kSectionConstruct>(returnsThis);
        stubs.Install<1, kThreadStart>();
        stubs.Install<1, kThrowOutOfMemory>();  // fastcall (text, file; line): ECX recorded, EDX not
        test::ScopedJump timeout(kGetTimeout, reinterpret_cast<const void*>(&FakeGetTimeout));
        test::ScopedJump newJump(kOperatorNew, reinterpret_cast<const void*>(&FakeNew));
        test::ScopedJump detach(kDetachModule, reinterpret_cast<const void*>(&FakeDetachModule));
        test::ScopedJump throwHr(kThrowHResult, reinterpret_cast<const void*>(&FakeThrowHResult));
        outcome.eax = Normalize(call(object), object);
        for (const test::StubCall& c : stubs.Take()) {
            outcome.log.push_back(static_cast<std::uint32_t>(c.callee));
            outcome.log.push_back(Normalize(c.self, object));
            for (std::uint32_t a : c.args) {
                outcome.log.push_back(Normalize(a, object));
            }
        }
    }
    // Pointers the object holds, as offsets.
    for (std::size_t i = 0; i + 4 <= sizeof(object); i += 4) {
        std::uint32_t v;
        std::memcpy(&v, object + i, 4);
        v = Normalize(v, object);
        std::memcpy(object + i, &v, 4);
    }
    outcome.object.assign(object, object + sizeof(object));
    outcome.pool.assign(g_pool, g_pool + sizeof(g_pool));
    g_log = nullptr;
    return outcome;
}

// Fake vtables of the started event for CMessagedThread::Start.
std::uint32_t __fastcall FakeEventWait(void* self, void*, std::uint32_t timeout, std::uint32_t flag) {
    g_log->push_back(0xEE000000u);
    g_log->push_back(Word(self));
    g_log->push_back(timeout);
    g_log->push_back(flag);
    return 7;
}
std::uint32_t __fastcall FakeHandleClose(void* self, void*) {
    g_log->push_back(0xEE000001u);
    g_log->push_back(Word(self));
    return 0x5151;
}
const void* const g_eventVtable[] = {&FakeEventWait};
const void* const g_handleVtable[] = {nullptr, &FakeHandleClose};
const std::int32_t g_vbtable[2] = {0, 0x0c};

int CompareAll(test::Context& ctx, GameThreadCtorFn construct, MessagedStartFn start, DetachFromMediumFn detach,
               int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        std::uint8_t object[0x100];
        ctx.rng().Fill(object, sizeof(object));
        const std::uint32_t which = static_cast<std::uint32_t>(i % 3);
        // (Start doesn't check its operator new: a failure crashes the original.)
        const std::uint32_t failMask = ctx.rng().Chance(1, 4) && which != 1 ? ctx.rng().Below(4) : 0;
        const std::uint32_t argument = ctx.rng().Chance(1, 2) ? ctx.rng().Below(3) : ctx.rng().Next32();
        g_detachResult = ctx.rng().Chance(1, 2) ? static_cast<std::int32_t>(ctx.rng().Below(3))
                                                : static_cast<std::int32_t>(0x80000000u | ctx.rng().Next32());
        if (which == 1) {
            const std::uint32_t vbtable = Word(g_vbtable);
            std::memcpy(object, &vbtable, 4);
        }
        Outcome expected;
        Outcome actual;
        const auto run = [&](GameThreadCtorFn c, MessagedStartFn s, DetachFromMediumFn d) {
            return RunStubbed(object, failMask, [&](std::uint8_t* self) -> std::uint32_t {
                if (which == 0) {
                    return Word(c(self, nullptr));
                }
                if (which == 1) {
                    // The event the stubs "construct": the pool block gets
                    // the fake vtables once operator new hands it out.
                    for (std::size_t b = 0; b + 8 <= 0x40; b += 16) {  // noqa-style: offsets
                        const std::uint32_t e = Word(g_eventVtable);
                        const std::uint32_t h = Word(g_handleVtable);
                        std::memcpy(g_pool + b, &e, 4);
                        std::memcpy(g_pool + b + 4, &h, 4);
                    }
                    return s(self, nullptr, reinterpret_cast<void*>(static_cast<std::uintptr_t>(argument)));
                }
                return d(self, nullptr, argument);
            });
        };
        expected = run(Original_DirectX_CGameThread_Construct, Original_Win32_CMessagedThread_Start,
                       Original_Win32_CApplication_DetachFromMedium);
        actual = run(construct, start, detach);
        if (which == 2 && g_detachResult < 0) {
            // EAX after the throw stub returned: never in the game
            // (ThrowHResult doesn't return).
            expected.eax = actual.eax = 0;
        }
        if (!S3RE_EXPECT(expected == actual)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: function %u, fail mask %u, eax %08x / %08x", i, which, failMask,
                     expected.eax, actual.eax);
            for (std::size_t k = 0; k < expected.log.size() || k < actual.log.size(); ++k) {
                const std::uint32_t a = k < expected.log.size() ? expected.log[k] : 0xFFFFFFFFu;
                const std::uint32_t b = k < actual.log.size() ? actual.log[k] : 0xFFFFFFFFu;
                if (a != b) {
                    ctx.Fail(__FILE__, __LINE__, "    log[%u]: %08x / %08x", static_cast<unsigned>(k), a, b);
                }
            }
            for (std::size_t k = 0; k < expected.object.size(); ++k) {
                if (expected.object[k] != actual.object[k]) {
                    ctx.Fail(__FILE__, __LINE__, "    object[%02x]: %02x / %02x", static_cast<unsigned>(k),
                             expected.object[k], actual.object[k]);
                }
            }
            for (std::size_t k = 0; k < expected.pool.size(); ++k) {
                if (expected.pool[k] != actual.pool[k]) {
                    ctx.Fail(__FILE__, __LINE__, "    pool[%02x]: %02x / %02x", static_cast<unsigned>(k),
                             expected.pool[k], actual.pool[k]);
                }
            }
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong implementations, one per function.
void* __fastcall WrongGameThreadConstruct(void* self, void* edx) {
    DirectX_CGameThread_Construct(self, edx);
    static_cast<std::uint8_t*>(self)[0x29] = 1;
    return self;
}
std::uint32_t __fastcall WrongMessagedStart(void* self, void* edx, void* parent) {
    return Win32_CMessagedThread_Start(self, edx, static_cast<std::uint8_t*>(parent) + 4);
}
std::uint32_t __fastcall WrongDetach(void* self, void* edx, std::uint32_t all) {
    return Win32_CApplication_DetachFromMedium(self, edx, all == 0 ? 1 : all);
}

}  // namespace

S3RE_TEST(Win32ThreadMembers_MatchOriginal) {
    CompareAll(ctx, &DirectX_CGameThread_Construct, &Win32_CMessagedThread_Start,
               &Win32_CApplication_DetachFromMedium, 600);
}

S3RE_TEST(Win32ThreadMembers_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAll(probe, &WrongGameThreadConstruct, &Win32_CMessagedThread_Start,
                           &Win32_CApplication_DetachFromMedium, 60) > 0);
    S3RE_EXPECT(CompareAll(probe, &DirectX_CGameThread_Construct, &WrongMessagedStart,
                           &Win32_CApplication_DetachFromMedium, 60) > 0);
    S3RE_EXPECT(CompareAll(probe, &DirectX_CGameThread_Construct, &Win32_CMessagedThread_Start, &WrongDetach,
                           60) > 0);
}

}  // namespace s3re::game
