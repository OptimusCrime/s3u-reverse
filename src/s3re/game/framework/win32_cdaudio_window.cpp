// Win32::CCDAudio::CreateCallbackWindow (Win32\cdaudio.cpp; console-r10):
// the hidden window that receives the CD player's messages (Play / Stop post
// 0x600 / 0x601 to it, MCI posts MM_MCINOTIFY there; its window procedure is
// 0x615bd0, still original).
//
// CreateCallbackWindow (0x006157c0): thiscall () (EAX not used):
//   RegisterClassExA({cbSize 0x30, style 0, WndProc 0x615bd0, no extra
//   bytes, hInstance = +4, no icon / cursor / brush / menu, class name
//   "CDAUDIO CALLBACKWINDOW"}) (VERIFY "RegisterClassEx (&wc)", line 104);
//   +0xc = CreateWindowExA(0, the class, "CDAUDIO", style 0,
//   CW_USEDEFAULT x 4, no parent, no menu, +4, lpParam = this) (VERIFY
//   "hWnd != NULL", line 107). Both VERIFYs throw ThrowWin32Error with
//   GetLastError() and an empty location: the first builds it through two
//   _Tidy + assign temporaries, the second through _Tidy + assign(text, n)
//   and the copy constructor string(that, 0, -1, al) (0x4078a0).
//
// The location's allocator byte is an uninitialized stack byte in the
// original, 0 in ours (never read). The code after the throws, which
// destroys the location, is not reached.

#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/fake_win32.h"
#include "game/call.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp

namespace {

using msvc6::String;

#pragma pack(push, 1)
struct CDAudioWindowFields {
    std::uint32_t vtable;  // +0x00
    void* instance;        // +0x04 HINSTANCE
    std::uint32_t device;  // +0x08
    void* window;          // +0x0c the callback window
};
#pragma pack(pop)
static_assert(offsetof(CDAudioWindowFields, window) == 0x0c);

constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;
S3RE_CODE_CONSTANT std::uintptr_t kWindowProc = S3RE_CODE(0x00615bd0, Win32_CCDAudio_CallbackWindowProc);  // the callback window's procedure (original)
constexpr std::uint32_t kLineRegisterClass = 104;  // Win32\cdaudio.cpp
constexpr std::uint32_t kLineCreateWindow = 107;

using ThrowWin32ErrorFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                            std::uint32_t error, const String* location);

void Throw(const GameText& expression, std::uint32_t line, const String* location) {
    const std::uint32_t error = g_importGetLastError.get()();
    // The location is destroyed while the exception unwinds (its EH state in
    // the original, b2-part4).
    framework::DestroyedOnUnwind(const_cast<String*>(location), [&] {
        S3RE_CALL_AS(kThrowWin32Error, Win32_ThrowWin32Error, ThrowWin32ErrorFn)(
            expression.c_str(), texts::kCDAudioFile.c_str(), line, error, location);
    });
}

// The second VERIFY's location: string(text) through _Tidy + assign(text,
// n) and the copy constructor.
void AssignThroughAssignAndCopy(String* target, const char* text, const std::uint8_t* allocator) {
    String fromText;
    framework::MakeEmpty(&fromText, *allocator);
    msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
    String copy;
    msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu, allocator);
    msvc6::String_AssignSubstr(target, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

}  // namespace

void __fastcall Win32_CCDAudio_CreateCallbackWindow(CDAudioWindowFields* self, void* edx);
using CreateCallbackWindowFn = void(__fastcall*)(CDAudioWindowFields* self, void* edx);

S3RE_HOOK(0x006157c0, Win32_CCDAudio_CreateCallbackWindow, CreateCallbackWindowFn,
          Original_Win32_CCDAudio_CreateCallbackWindow, Win32_CCDAudio_CreateCallbackWindow);

// Purpose: creates the hidden window the CD music player's commands and
// notifications go through.
void __fastcall Win32_CCDAudio_CreateCallbackWindow(CDAudioWindowFields* self, void*) {
    WNDCLASSEXA windowClass;
    windowClass.cbSize = sizeof(WNDCLASSEXA);
    windowClass.style = 0;
    windowClass.lpfnWndProc = reinterpret_cast<WNDPROC>(kWindowProc);
    windowClass.cbClsExtra = 0;
    windowClass.cbWndExtra = 0;
    windowClass.hInstance = static_cast<HINSTANCE>(self->instance);
    windowClass.hIcon = nullptr;
    windowClass.hCursor = nullptr;
    windowClass.hbrBackground = nullptr;
    windowClass.lpszMenuName = nullptr;
    windowClass.lpszClassName = texts::kCDAudioWindowClass.c_str();
    windowClass.hIconSm = nullptr;
    const std::uint8_t allocator = 0;
    if (g_importRegisterClassExA.get()(&windowClass) == 0) {
        String location;
        framework::MakeEmpty(&location, allocator);
        framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(), allocator);
        Throw(texts::kVerifyRegisterClassEx, kLineRegisterClass, &location);
        framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
    }
    self->window = g_importCreateWindowExA.get()(0, texts::kCDAudioWindowClass.c_str(), texts::kCDAudioTitle.c_str(),
                                                 0, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                                                 nullptr, nullptr, self->instance, self);
    if (self->window == nullptr) {
        String location;
        framework::MakeEmpty(&location, allocator);
        AssignThroughAssignAndCopy(&location, texts::kEmpty.c_str(), &allocator);
        Throw(texts::kVerifyCDWindow, kLineCreateWindow, &location);
        framework::EraseAndFree(&location);  // not reached
    }
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// RegisterClassExA, CreateWindowExA and GetLastError are scripted fakes
// (patched import slots) that log the class structure and the window
// arguments; failures throw (caught with CatchGameException).

namespace {

struct WindowScript {
    test::Rng rng{1};
    std::vector<std::uint32_t> log;
    std::uintptr_t self = 0;
};
WindowScript* g_windowScript = nullptr;

std::uint32_t TextHash(const char* text) {
    std::uint32_t h = 2166136261u;
    for (; text != nullptr && *text != 0; ++text) {
        h = (h ^ static_cast<std::uint8_t>(*text)) * 16777619u;
    }
    return h;
}

std::uint16_t __stdcall FakeRegisterClassEx(const void* windowClass) {
    const auto* wc = static_cast<const WNDCLASSEXA*>(windowClass);
    std::uint32_t words[12];
    std::memcpy(words, wc, sizeof(words));
    g_windowScript->log.push_back(0x5e6u);
    g_windowScript->log.insert(g_windowScript->log.end(), words, words + 10);
    g_windowScript->log.push_back(TextHash(wc->lpszClassName));
    g_windowScript->log.push_back(words[11]);
    return g_windowScript->rng.Chance(1, 4) ? 0 : static_cast<std::uint16_t>(0xc000 + g_windowScript->rng.Below(99));
}

void* __stdcall FakeCreateWindowEx(std::uint32_t exStyle, const char* className, const char* title,
                                   std::uint32_t style, std::int32_t x, std::int32_t y, std::int32_t width,
                                   std::int32_t height, void* parent, void* menu, void* instance, void* param) {
    g_windowScript->log.insert(
        g_windowScript->log.end(),
        {0xc3eu, exStyle, TextHash(className), TextHash(title), style, static_cast<std::uint32_t>(x),
         static_cast<std::uint32_t>(y), static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height),
         static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(parent)),
         static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(menu)),
         static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(instance)),
         reinterpret_cast<std::uintptr_t>(param) == g_windowScript->self});
    return g_windowScript->rng.Chance(1, 4) ? nullptr : reinterpret_cast<void*>(0x10000u | g_windowScript->rng.Below(99));
}

std::uint32_t __stdcall FakeLastError() {
    g_windowScript->log.push_back(0x1a5u);
    return 1400;
}

struct WindowOutcome {
    std::vector<std::uint8_t> image;
    std::vector<std::uint32_t> log;
    test::CaughtException caught;
};

void RunGuarded(CreateCallbackWindowFn fn, CDAudioWindowFields* self, test::CaughtException* caught) {
    __try {
        fn(self, nullptr);
    } __except (test::CatchGameException(GetExceptionInformation(), caught)) {
    }
}

WindowOutcome RunWindow(const std::vector<std::uint8_t>& start, std::uint64_t seed, CreateCallbackWindowFn fn) {
    WindowOutcome out;
    out.image = start;
    WindowScript script;
    script.rng = test::Rng(seed);
    script.self = reinterpret_cast<std::uintptr_t>(out.image.data());
    g_windowScript = &script;
    const RegisterClassExAImport registerFake = &FakeRegisterClassEx;
    const CreateWindowExAImport createFake = &FakeCreateWindowEx;
    const GetLastErrorImport errorFake = &FakeLastError;
    test::PatchBytes(g_importRegisterClassExA.address(), &registerFake, sizeof(registerFake));
    test::PatchBytes(g_importCreateWindowExA.address(), &createFake, sizeof(createFake));
    test::PatchBytes(g_importGetLastError.address(), &errorFake, sizeof(errorFake));
    RunGuarded(fn, reinterpret_cast<CDAudioWindowFields*>(out.image.data()), &out.caught);
    test::UnpatchBytes(g_importGetLastError.address());
    test::UnpatchBytes(g_importCreateWindowExA.address());
    test::UnpatchBytes(g_importRegisterClassExA.address());
    out.log = std::move(script.log);
    g_windowScript = nullptr;
    return out;
}

int CompareWindows(test::Context& ctx, CreateCallbackWindowFn fn, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        std::vector<std::uint8_t> start(0x20);
        ctx.rng().Fill(start.data(), start.size());
        const std::uint64_t seed = ctx.rng().Next64();
        const WindowOutcome expected = RunWindow(start, seed, Original_Win32_CCDAudio_CreateCallbackWindow);
        const WindowOutcome actual = RunWindow(start, seed, fn);
        bool same = S3RE_EXPECT(expected.image == actual.image);
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        same = S3RE_EXPECT(expected.caught == actual.caught) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: the window handle is stored off by one.
void __fastcall WrongCreateCallbackWindow(CDAudioWindowFields* self, void* edx) {
    Win32_CCDAudio_CreateCallbackWindow(self, edx);
    if (self->window != nullptr) {
        self->window = static_cast<std::uint8_t*>(self->window) + 1;
    }
}

}  // namespace

S3RE_TEST(CDAudioWindow_MatchOriginal) {
    CompareWindows(ctx, &Win32_CCDAudio_CreateCallbackWindow, 1000);
}

S3RE_TEST(CDAudioWindow_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareWindows(probe, &WrongCreateCallbackWindow, 200) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
