// In-process tests of the unhandled-exception handlers (win32_unhandled.cpp,
// framework-r12).
//
// The thread, its parent, the application and the exception are fakes with
// recording vtables (IsMessagedThread, Describe, the deleting destructor);
// __RTDynamicCast, CMessagedThread::PostThreadMessage, the cerr calls,
// MessageBoxA and exit are recording stubs (exit raises an SEH exception
// that the test catches: it never returns). The original and ours run on
// the same cases; the event logs (with texts by contents) and the DebugLog
// calls must be equal.

#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>

namespace s3re::game {

void __fastcall Win32_CThread_HandleUnhandledException(framework::CThread* self, void* edx, std::uint32_t kind, void* exception);
void __fastcall Win32_CApplication_HandleUnhandledException(framework::ThreadOverrideThis<framework::CApplication>* self,
                                                            void* edx, std::uint32_t kind,
                                                            void* exception);
using HandleUnhandledFn = decltype(&Win32_CThread_HandleUnhandledException);
extern HandleUnhandledFn Original_Win32_CThread_HandleUnhandledException;
extern decltype(&Win32_CApplication_HandleUnhandledException) Original_Win32_CApplication_HandleUnhandledException;

namespace {

using msvc6::String;

constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;
constexpr std::uintptr_t kExit = 0x0061f097;
constexpr std::uintptr_t kPostThreadMessage = 0x0060f480;
constexpr std::uintptr_t kStreamPutText = 0x0061c6b2;
constexpr std::uintptr_t kStreamPut = 0x0061c4f0;
constexpr std::uintptr_t kApplyManipulator = 0x004063f0;
constexpr DWORD kExitRaised = 0xE0E71701;  // the exit stub's exception code

struct Case {
    std::uint32_t kind = 0;
    bool hasParent = false;
    std::uint32_t parentMessaged = 0;
    bool castSucceeds = false;
    std::uint32_t appMessaged = 0;
    const char* description = "";
    bool describeEmpty = false;  // Describe leaves the result without a buffer
};

std::vector<std::string>* g_events = nullptr;
const Case* g_case = nullptr;

void Event(const char* format, ...) {
    char buffer[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    g_events->push_back(buffer);
}

// The fake objects (static: the same addresses for both runs).
struct FakeObject {
    const void* vtable;
    std::uint8_t rest[0x3c];
};
FakeObject g_thread;     // +0x24: the parent
FakeObject g_parent;
FakeObject g_exception;
FakeObject g_appBytes;   // +4: its vbtable; the CThread part at +0x14
const std::int32_t g_appVbtable[2] = {-4, 0x10};

const char* Name(const void* object) {
    if (object == &g_parent) {
        return "parent";
    }
    if (object == reinterpret_cast<const std::uint8_t*>(&g_appBytes) + 0x14) {
        return "app thread";
    }
    return "other";
}

std::uint32_t __fastcall FakeIsMessaged(FakeObject* self, void*) {
    Event("IsMessagedThread %s", Name(self));
    return self == &g_parent ? g_case->parentMessaged : g_case->appMessaged;
}

FakeObject* __fastcall FakeDeletingDestructor(FakeObject* self, void*, std::uint32_t flags) {
    Event("delete %s %u", self == &g_exception ? "exception" : "other", flags);
    return self;
}

String* __fastcall FakeDescribe(FakeObject* self, void*, String* result) {
    Event("Describe %s", self == &g_exception ? "exception" : "other");
    result->allocator = 0;
    msvc6::String_Tidy(result, nullptr, 0);
    if (!g_case->describeEmpty) {
        msvc6::String_AssignChars(result, nullptr, g_case->description,
                                  msvc6::detail::Length(g_case->description));
    }
    return result;
}

std::uint32_t __fastcall FakeUnused(void*, void*) {
    Event("unexpected virtual call");
    return 0;
}

const void* const g_threadVtable[] = {&FakeUnused, &FakeUnused, &FakeUnused, &FakeIsMessaged};
const void* const g_exceptionVtable[] = {&FakeDeletingDestructor, &FakeDescribe, &FakeUnused, &FakeUnused};

void* __cdecl FakeDynamicCast(void* object, std::int32_t delta, std::uintptr_t source, std::uintptr_t target,
                              std::int32_t isReference) {
    Event("dynamic_cast %s %d %08x %08x %d", Name(object), delta, static_cast<unsigned>(source),
          static_cast<unsigned>(target), isReference);
    return g_case->castSucceeds ? &g_parent.rest[8] : nullptr;
}

void __cdecl FakeExit(int code) {
    Event("exit %d", code);
    RaiseException(kExitRaised, 0, 0, nullptr);
}

int __stdcall FakeMessageBox(void* window, const char* text, const char* caption, std::uint32_t type) {
    Event("MessageBoxA %p '%s' '%s' %08x", window, text, caption, type);
    return IDOK;
}

std::string TargetName(std::uint32_t target) {
    if (target == reinterpret_cast<std::uintptr_t>(&g_parent.rest[8])) {
        return "cast parent";
    }
    if (target == reinterpret_cast<std::uintptr_t>(&g_appBytes) + 0xc) {
        return "app + 0xc";
    }
    return "other";
}

struct Outcome {
    std::vector<std::string> events;
    std::vector<DebugLogCall> logs;
    bool exited = false;
    bool operator==(const Outcome&) const = default;
};

bool RunGuarded(HandleUnhandledFn fn, std::uint32_t kind) {
    __try {
        fn(test::AnyPointer(&g_thread), nullptr, kind, &g_exception);
    } __except (GetExceptionCode() == kExitRaised ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return true;
    }
    return false;
}

Outcome Run(HandleUnhandledFn fn, const Case& c) {
    Outcome outcome;
    g_events = &outcome.events;
    g_case = &c;
    g_thread.vtable = g_threadVtable;
    *reinterpret_cast<FakeObject**>(&g_thread.rest[0x20]) = c.hasParent ? &g_parent : nullptr;  // +0x24
    g_parent.vtable = g_threadVtable;
    g_exception.vtable = g_exceptionVtable;
    *reinterpret_cast<const std::int32_t**>(&g_appBytes.rest[0]) = g_appVbtable;              // +4
    *reinterpret_cast<const void* const**>(&g_appBytes.rest[0x10]) = g_threadVtable;          // +0x14
    framework::CApplication* const savedApp = g_app.get();
    g_app = test::AnyPointer(&g_appBytes);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(nullptr);
        stubs.Install<3, kPostThreadMessage>([](CGameData*, std::uint32_t self, const std::uint32_t* args) {
            Event("PostThreadMessage %s %x %u %s", TargetName(self).c_str(), args[0], args[1],
                  args[2] == reinterpret_cast<std::uintptr_t>(&g_exception) ? "exception" : "other");
            return 1u;
        });
        stubs.Install<1, kStreamPutText>([](CGameData*, std::uint32_t self, const std::uint32_t* args) {
            Event("cerr %08x << '%s'", self, reinterpret_cast<const char*>(static_cast<std::uintptr_t>(args[0])));
            return self;
        });
        stubs.Install<1, kStreamPut>([](CGameData*, std::uint32_t self, const std::uint32_t* args) {
            Event("put %08x %u", self, args[0] & 0xff);
            return self ^ 0x10;  // the stream it returns gets the manipulator
        });
        stubs.Install<1, kApplyManipulator>([](CGameData*, std::uint32_t self, const std::uint32_t* args) {
            Event("manipulator %08x %08x", self, args[0]);
            return self;
        });
        test::ScopedJump cast(kDynamicCast, reinterpret_cast<const void*>(&FakeDynamicCast));
        test::ScopedJump exit(kExit, reinterpret_cast<const void*>(&FakeExit));
        const auto box = reinterpret_cast<std::uintptr_t>(&FakeMessageBox);
        test::PatchBytes(g_importMessageBoxA.address(), &box, 4);
        DebugLogRecorder logs;
        outcome.exited = RunGuarded(fn, c.kind);
        outcome.logs = logs.Take();
        test::UnpatchBytes(g_importMessageBoxA.address());
    }
    g_app = savedApp;
    g_events = nullptr;
    g_case = nullptr;
    return outcome;
}

const char* const kDescriptions[] = {"", "x", "Structured Exception c0000005 occurred at 401000. ",
                                     "a longer description of an exception, longer than thirty-one characters"};

Case RandomCase(test::Rng& rng) {
    Case c;
    const std::uint32_t kinds[] = {0, 1, 2, 3, 4, 0x100};
    c.kind = rng.Chance(1, 10) ? rng.Next32() : kinds[rng.Below(6)];
    c.hasParent = rng.Chance(2, 3);
    c.parentMessaged = rng.Chance(1, 2) ? 0 : (rng.Chance(1, 2) ? 1 : rng.Next32());
    c.castSucceeds = rng.Chance(1, 2);
    c.appMessaged = rng.Chance(1, 2) ? 0 : 1;
    c.description = kDescriptions[rng.Below(4)];
    c.describeEmpty = rng.Chance(1, 6);
    return c;
}

int Compare(test::Context& ctx, HandleUnhandledFn original, HandleUnhandledFn candidate, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        const Case c = RandomCase(ctx.rng());
        const Outcome expected = Run(original, c);
        const Outcome actual = Run(candidate, c);
        if (!S3RE_EXPECT(expected == actual)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: kind %u, parent %d/%u/%d, app %u", i, c.kind,
                     c.hasParent ? 1 : 0, c.parentMessaged, c.castSucceeds ? 1 : 0, c.appMessaged);
            for (const std::string& e : expected.events) {
                ctx.Fail(__FILE__, __LINE__, "    original: %s", e.c_str());
            }
            for (const std::string& e : actual.events) {
                ctx.Fail(__FILE__, __LINE__, "    ours:     %s", e.c_str());
            }
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: kind 0's exception not deleted (the thread's), and kinds 2 and 3
// swapped (the application's).
void __fastcall WrongThreadHandler(framework::CThread* self, void* edx, std::uint32_t kind, void* exception) {
    if (kind == 0) {
        kind = 1;  // described the same way, never deleted
    }
    Win32_CThread_HandleUnhandledException(reinterpret_cast<framework::CThread*>(self), edx, kind, exception);
}

void __fastcall WrongApplicationHandler(framework::ThreadOverrideThis<framework::CApplication>* self, void* edx, std::uint32_t kind, void* exception) {
    Win32_CApplication_HandleUnhandledException(self, edx, kind == 2 ? 3 : kind, exception);
}

}  // namespace

S3RE_TEST(Win32Unhandled_MatchOriginal) {
    Compare(ctx, Original_Win32_CThread_HandleUnhandledException, &Win32_CThread_HandleUnhandledException, 400);
    Compare(ctx, test::AnyFunction(Original_Win32_CApplication_HandleUnhandledException),
            test::AnyFunction(&Win32_CApplication_HandleUnhandledException), 200);
}

S3RE_TEST(Win32Unhandled_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, test::AnyFunction(Original_Win32_CThread_HandleUnhandledException), test::AnyFunction(&WrongThreadHandler), 100) > 0);
    S3RE_EXPECT(Compare(probe, test::AnyFunction(Original_Win32_CApplication_HandleUnhandledException), test::AnyFunction(&WrongApplicationHandler),
                        100) > 0);
}

}  // namespace s3re::game
