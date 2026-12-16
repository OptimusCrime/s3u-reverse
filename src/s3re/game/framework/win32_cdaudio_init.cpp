// Win32::CCDAudio::Init (0x00615520, Win32\cdaudio.cpp; r18-part7):
// (HINSTANCE instance, HWND notifyWindow) ret 8, on the global CCDAudio
// 0x7a7a00 (called by CConsoleThread::OnStart). Layout as in
// win32_cdaudio.cpp (+4 instance, +8 device, +0xc callback window, +0x10
// notify window).
//
// +0x10 = notifyWindow, +4 = instance, then (FuncInfo 0x68f7a8):
//   try { CreateCallbackWindow 0x6157c0; Open 0x615740; }
//   catch (Win32::CMCIException* e) {
//       string s = e->Describe() (slot 1); string msg = "CD: Error during
//       open: " + s (0x408e50); both destroyed unused (the log call is
//       compiled out): msg with the out-of-line erase 0x407b10 and _Tidy
//       0x402170, s with 0x407b10 and the inlined free; delete e (slot 0
//       with 1, if not null).
//   }
// The code at 0x615601 (re/false_starts.tsv) is the rest of Init:
//   if (+8 != 0) {
//     try { SetTimeFormatTMSF 0x615e60; }     // EAX reaches the caller
//     catch (Win32::CMCIException* e) {
//         the same two strings (the same text), destroyed with the inlined
//         erase and _Tidy; Close 0x615e20; Init returns. e is not deleted.
//     }
//     catch (...) { Close; throw; }
//   }
// EAX: 0 when no device is open (+8), otherwise SetTimeFormatTMSF's; after
// the second catch the continuation address 0x615716 the CRT leaves in EAX
// when it jumps there.
//
// Ours: SEH filters take the clauses (msvc6/catch_match.h) and the catch
// blocks run in the __except blocks, after the unwinding, as in the
// original. catch (...) + rethrow: the filter saves the exception
// (msvc6::SaveForRethrow), the __except block closes after the inner frames
// unwound and raises it again (msvc6::Rethrow; b2-part4, Close ran in the
// filter before). Like the original's MSVC 6 catch (...), it also takes
// non-C++ (SEH) exceptions.

#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/unwind_marker.h"
#include "game/call.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CCDAudio_Open(s3re::game::framework::CCDAudio* self, void* /*edx*/);               // framework/win32_cdaudio.cpp
std::uint32_t __fastcall Win32_CCDAudio_Close(s3re::game::framework::CCDAudio* self, void* /*edx*/);              // framework/win32_cdaudio.cpp
std::uint32_t __fastcall Win32_CCDAudio_SetTimeFormatTMSF(s3re::game::framework::CCDAudio* self, void* /*edx*/);  // framework/win32_cdaudio.cpp
void __fastcall Win32_ThrowMCIError(const char* text, const char* file, std::int32_t line,
                                    std::uint32_t code);  // framework/win32_throwers.cpp

namespace {

using msvc6::String;

#pragma pack(push, 1)
struct CCDAudioInit {
    std::uint32_t vtable;  // +0x00
    void* instance;        // +0x04 HINSTANCE
    std::uint32_t device;  // +0x08 MCI device id (0: closed)
    void* window;          // +0x0c the hidden callback window
    void* notifyWindow;    // +0x10 MM_MCINOTIFY is forwarded there
};
#pragma pack(pop)
static_assert(offsetof(CCDAudioInit, notifyWindow) == 0x10);

S3RE_CODE_CONSTANT std::uintptr_t kCreateCallbackWindow = S3RE_CODE(0x006157c0, Win32_CCDAudio_CreateCallbackWindow);  // CCDAudio::CreateCallbackWindow (ours)
constexpr std::uintptr_t kOpen = 0x00615740;                  // CCDAudio::Open (ours)
constexpr std::uintptr_t kSetTimeFormatTMSF = 0x00615e60;     // CCDAudio::SetTimeFormatTMSF (ours)
constexpr std::uintptr_t kClose = 0x00615e20;                 // CCDAudio::Close (ours)
constexpr std::uintptr_t kConcatTextLeft = 0x00408e50;        // self = text + string
constexpr std::uint32_t kAfterSecondCatch = 0x00615716;       // the continuation (EAX after the catch)
constexpr std::uint32_t kSlotDescribe = 1;                    // (std::string* out) -> out

constexpr char kMCIExceptionName[] = ".PAVCMCIException@Win32@@";

using MemberFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using DescribeFn = String*(__fastcall*)(void* self, void* edx, String* out);
using ConcatTextLeftFn = String*(__fastcall*)(String* self, const char* left, const String* right);

template <typename Target>
std::uint32_t CallMember(Target address, void* self) {
    return reinterpret_cast<MemberFn>(address)(self, nullptr);
}

// The catch blocks' message: s = e->Describe(), msg = text + s.
void BuildMessage(void* caught, String* described, String* message) {
    const auto describe = reinterpret_cast<DescribeFn>((*static_cast<void* const* const*>(caught))[kSlotDescribe]);
    const String* s = describe(caught, nullptr, described);
    S3RE_CALL_AS(kConcatTextLeft, msvc6::String_ConcatCharsLeft, ConcatTextLeftFn)(message, texts::kCDOpenError.c_str(),
                                                                                   s);
}

// The first try's clause: CMCIException* only.
int OpenFilter(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCMCIExceptionPointer, kMCIExceptionName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// The try block of 0x615520 and its catch.
void CreateAndOpen(CCDAudioInit* self) {
    void* caught = nullptr;
    __try {
        CallMember(kCreateCallbackWindow, self);
        CallMember(S3RE_CALL(kOpen, Win32_CCDAudio_Open), self);
    } __except (OpenFilter(GetExceptionInformation()->ExceptionRecord, &caught)) {
        String described{};
        String message{};
        BuildMessage(caught, &described, &message);
        msvc6::String_Erase(&message, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&message, nullptr, 1);
        msvc6::String_Erase(&described, nullptr, 0, msvc6::detail::Npos());
        msvc6::detail::Release(described.ptr);
        msvc6::DeleteCaughtException(caught);
    }
}

// The clauses of the second try: CMCIException* (handled after the
// unwinding), then catch (...): saved, closed and rethrown after the
// unwinding (`*caught` stays null). An exception that can't be saved (none
// of the game's) is closed in the search phase and passed on.
int SetTimeFormatFilter(const EXCEPTION_POINTERS* info, CCDAudioInit* self, void** caught,
                        msvc6::SavedException* saved) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(info->ExceptionRecord, type_descriptor::kCMCIExceptionPointer, kMCIExceptionName);
    if (match.matched) {
        *caught = match.object;
        return EXCEPTION_EXECUTE_HANDLER;
    }
    if (msvc6::SaveForRethrow(info, saved)) {
        return EXCEPTION_EXECUTE_HANDLER;
    }
    CallMember(S3RE_CALL(kClose, Win32_CCDAudio_Close), self);
    return EXCEPTION_CONTINUE_SEARCH;
}

}  // namespace

using CDInitFn = std::uint32_t(__fastcall*)(void* self, void* edx, void* instance, void* notifyWindow);

// Purpose: opens the CD drive for the game's CD music at startup: creates
// the hidden window that receives the MCI notifications, opens the MCI
// "cdaudio" device and sets its time format to tracks; an MCI error leaves
// the CD music off (probably the normal case without a music CD).
std::uint32_t __fastcall Win32_CCDAudio_Init(void* selfPtr, void*, void* instance, void* notifyWindow) {
    auto* self = static_cast<CCDAudioInit*>(selfPtr);
    self->notifyWindow = notifyWindow;
    self->instance = instance;
    CreateAndOpen(self);
    if (self->device == 0) {
        return 0;
    }
    void* caught = nullptr;
    msvc6::SavedException saved;
    saved.saved = false;
    std::uint32_t eax = 0;
    __try {
        eax = CallMember(S3RE_CALL(kSetTimeFormatTMSF, Win32_CCDAudio_SetTimeFormatTMSF), self);
    } __except (SetTimeFormatFilter(GetExceptionInformation(), self, &caught, &saved)) {
        if (saved.saved) {  // catch (...)
            CallMember(S3RE_CALL(kClose, Win32_CCDAudio_Close), self);
            msvc6::Rethrow(&saved);
        }
        String described{};
        String message{};
        BuildMessage(caught, &described, &message);
        msvc6::detail::Erase(&message, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&message, nullptr, 1);
        msvc6::detail::Erase(&described, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&described, nullptr, 1);
        CallMember(S3RE_CALL(kClose, Win32_CCDAudio_Close), self);
        return kAfterSecondCatch;
    }
    return eax;
}

S3RE_HOOK(0x00615520, Win32_CCDAudio_Init, CDInitFn, Original_Win32_CCDAudio_Init, Win32_CCDAudio_Init);

#if S3RE_WITH_TESTS
// --- tests ---------------------------------------------------------------------

namespace {

constexpr std::uintptr_t kThrowMCIError = 0x006114f0;
constexpr std::uint32_t kForeignCode = 0xE0003333;  // a non-C++ exception

// What each stubbed callee does in a case.
struct Plan {
    std::uint32_t openOutcome;  // 0: sets the device, 1: throws CMCIException, 2: throws a SEH exception
    std::uint32_t device;
    std::uint32_t timeOutcome;  // 0: returns timeResult, 1: CMCIException, 2: a SEH exception
    std::uint32_t timeResult;
    std::uint32_t error;
};

Plan g_plan{};
test::CalleeStubs* g_stubs = nullptr;

// Throws from a frame whose unwinding is recorded among the stub calls (a
// marker call): the catch blocks' Close must come after it.
void ThrowUnwinding(std::uint32_t outcome) {
    test::ThrowUnwinding(
        [outcome] {
            if (outcome == 1) {
                S3RE_CALL(kThrowMCIError, Win32_ThrowMCIError)(texts::kErrorCheck.c_str(), texts::kCDAudioFile.c_str(),
                                                               83, g_plan.error);
            } else {
                RaiseException(kForeignCode, 0, 0, nullptr);
            }
        },
        [] { g_stubs->calls().push_back(test::StubCall{0xf1f1u, 0, {}}); });
}

std::uint32_t Act(std::uint32_t outcome) {
    if (outcome != 0) {
        ThrowUnwinding(outcome);
    }
    return 0;
}

using InitFn = CDInitFn;

void Compare(test::Context& ctx, InitFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        rng.Fill(initial.data(), 0x40);
        const auto pick = [&]() { return rng.Chance(1, 2) ? 0u : rng.Below(3); };
        g_plan.openOutcome = pick();
        g_plan.device = rng.Chance(1, 4) ? 0 : rng.Next32();
        g_plan.timeOutcome = pick();
        g_plan.timeResult = rng.Next32();
        g_plan.error = 1 + rng.Below(0x200);
        if (rng.Chance(1, 4)) {
            std::memset(initial.data() + 8, 0, 4);  // no device before Open
        }
        const std::uint32_t instance = rng.Next32();
        const std::uint32_t notify = rng.Next32();
        auto run = [&](InitFn f) {
            test::CalleeStubs stubs;
            g_stubs = &stubs;
            stubs.Install<0, kCreateCallbackWindow>();
            stubs.Install<0, kOpen>([](CGameData*, std::uint32_t self, const std::uint32_t*) -> std::uint32_t {
                if (g_plan.openOutcome == 0) {
                    std::memcpy(test::scene::ScenePtr(self + 8), &g_plan.device, 4);
                    return g_plan.device;
                }
                return Act(g_plan.openOutcome);
            });
            stubs.Install<0, kSetTimeFormatTMSF>([](CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
                return g_plan.timeOutcome == 0 ? g_plan.timeResult : Act(g_plan.timeOutcome);
            });
            stubs.Install<0, kClose>([](CGameData*, std::uint32_t self, const std::uint32_t*) -> std::uint32_t {
                std::memset(test::scene::ScenePtr(self + 8), 0, 4);
                return 0;
            });
            test::scene::RunOptions options;
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    return f(test::scene::ScenePtr(0), nullptr, reinterpret_cast<void*>(instance),
                             reinterpret_cast<void*>(notify));
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_Win32_CCDAudio_Init);
        const test::scene::Result b = run(ours);
        // A throw leaves EAX undefined.
        const std::uint32_t mask = a.caught.threw ? 0 : 0xffffffffu;
        if (!test::scene::Same(ctx, a, b, mask, "CCDAudio::Init", n)) {
            return;
        }
    }
}

// Wrong: the second catch deletes the exception too.
std::uint32_t __fastcall WrongInit(void* selfPtr, void*, void* instance, void* notifyWindow) {
    auto* self = static_cast<CCDAudioInit*>(selfPtr);
    self->notifyWindow = notifyWindow;
    self->instance = instance;
    CreateAndOpen(self);
    if (self->device == 0) {
        return 0;
    }
    void* caught = nullptr;
    std::uint32_t eax = 0;
    __try {
        eax = CallMember(kSetTimeFormatTMSF, self);
    } __except (OpenFilter(GetExceptionInformation()->ExceptionRecord, &caught)) {
        CallMember(kClose, self);
        msvc6::DeleteCaughtException(caught);
        return kAfterSecondCatch;
    }
    return eax;
}

}  // namespace

S3RE_TEST(CDAudioInit_MatchOriginal) {
    Compare(ctx, &Win32_CCDAudio_Init, 3000);
}

S3RE_TEST(CDAudioInit_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongInit, 1000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
