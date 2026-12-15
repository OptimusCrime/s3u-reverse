// CSiedlerMainWindow::OnDisplayChange (Dirk\mainwindow.cpp; console-r11,
// was CSiedlerMainWindow::vf26) and SetGameCursor (round 13, was vf28;
// layout: main_window_layout.h).
//
// OnDisplayChange (0x0045b0d0; slot 26, WM_DISPLAYCHANGE): thiscall (hwnd,
//   bits per pixel, width, height) ret 0x10. DebugLog("BASE: OnDisplayChange
//   to %ux%ux%u", width, height, bits). Without a software cursor (+0x40):
//   +0x2c = LoadCursorA(0, IDC_ARROW), VERIFY("hCursor != NULL", line 138);
//   SetCursor(+0x2c); then, when +0x28 is not -1, +0x2c =
//   LoadCursorA(the application's instance (g_app +8), MAKEINTRESOURCE(the
//   low word of +0x28)), VERIFY(line 144). Finally SetCursor(+0x2c) (with a
//   software cursor only this). EAX: SetCursor's result (not used).
//
// SetGameCursor (0x0045c3a0; slot 28, the window's message 0x802 from the
//   console thread, dispatched by slot 30 0x45c860): thiscall (hwnd, id)
//   ret 8. With a software cursor (+0x40) it only keeps the id in +0x28
//   (EAX = the software cursor). Otherwise: +0x2c = LoadCursorA(0,
//   IDC_ARROW), VERIFY("hCursor != NULL", line 730), SetCursor(+0x2c); if
//   +0x28 was -1 (the cursor was hidden) ShowCursor(TRUE). Id -1:
//   ShowCursor(FALSE), +0x28 = -1 (EAX = ShowCursor's). Other ids go
//   through the window's cursor cache, a Watcom WCValSkipListDict<int,
//   HCURSOR> at +0x48 whose key buffer is +0xc0 (find 0x60bab0 and insert
//   0x60bbe0, Watcom library code, called by address; a found node's value
//   is the dword 4 bytes before the returned pointer): an id not in it is
//   loaded, LoadCursorA(the application's instance, MAKEINTRESOURCE(the
//   low word)), and inserted as the pair {id, cursor}; then cache[id]
//   (find, else insert the key buffer) must not be null, VERIFY
//   ("vLoadedCursor [wNewId] != NULL", line 743).
//   Finally +0x2c = cache[id] (looked up again the same way), SetCursor,
//   +0x28 = id (EAX = SetCursor's). An insert that returns null is
//   dereferenced (as the original).
//
// The VERIFY locations are "" built as the original builds them (line 138:
// through two constructed temporaries, line 144: _Tidy + assign + the copy
// constructor); their allocator byte is the low byte of the bits argument
// (the compiler used that stack slot), reproduced. The code after
// ThrowWin32Error (0x610de0, never returns), which destroys them, is not
// reached.

#include "game/framework/exception_strings.h"
#include "game/framework/main_window_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"
#include "game/call.h"
#include "game/debug_log.h"

#include <windows.h>

#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall WCSkipNonTempBase_BaseFind(void* self, void* /*edx*/,
                                                    std::uint32_t key);  // ../watcom/skiplist_ops.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void* /*edx*/,
                                                      std::uint32_t key);  // ../watcom/skiplist_ops.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp

namespace {

using msvc6::String;
using Self = CSiedlerMainWindowFields;

constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;
constexpr std::uintptr_t kDebugLog = 0x00428720;

constexpr std::uint32_t kArrowCursor = 0x7f00;  // IDC_ARROW
constexpr std::uint32_t kNoCursorResource = 0xFFFFFFFFu;
constexpr std::uint32_t kAppInstance = 8;  // g_app +8: the HINSTANCE
constexpr std::uint32_t kLineArrow = 138;  // Dirk\mainwindow.cpp
constexpr std::uint32_t kLineGameCursor = 144;
constexpr std::uint32_t kLineSetArrow = 730;      // SetGameCursor's VERIFYs
constexpr std::uint32_t kLineCachedCursor = 743;
constexpr std::uintptr_t kCacheFind = 0x0060bab0;    // WCSkipNonTempBase::base_find (thiscall, key*)
constexpr std::uintptr_t kCacheInsert = 0x0060bbe0;  // WCSkipNonTempBase::base_insert (thiscall, pair*)
constexpr std::size_t kCursorCache = 0x48;           // the cursor cache (WCValSkipListDict<int, HCURSOR>)
constexpr std::size_t kCursorCacheKey = 0xc0;        // its key buffer (and value: +0xc4)

using ThrowWin32ErrorFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                            std::uint32_t error, const String* location);
using DebugLogFn = void(__cdecl*)(const char* format, ...);

void ThrowCursorVerify(std::uint32_t line, const String* location,
                       const char* expression = texts::kVerifyCursorNotNull.c_str()) {
    const std::uint32_t error = g_importGetLastError.get()();
    // The location is destroyed while the exception unwinds (its EH state in
    // the original, b2-part4).
    framework::DestroyedOnUnwind(const_cast<String*>(location), [&] {
        S3RE_CALL_AS(kThrowWin32Error, Win32_ThrowWin32Error, ThrowWin32ErrorFn)(
            expression, texts::kMainWindowFile.c_str(), line, error, location);
    });
}

// Line 144's location: _Tidy + assign(text, n), the copy constructor
// (0x4078a0), assign, both temporaries freed.
void AssignThroughAssignAndCopy(String* target, const char* text, std::uint8_t allocator) {
    String fromText;
    framework::MakeEmpty(&fromText, allocator);
    msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
    String copy;
    msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu, &allocator);
    msvc6::String_AssignSubstr(target, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

void* CursorHandle(const Self* self) {
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(self->cursor));
}

using CacheFn = std::uint8_t*(__fastcall*)(void* cache, void* edx, const void* key);

template <typename Target>
std::uint8_t* CacheCall(Target function, Self* self, const void* key) {
    return reinterpret_cast<CacheFn>(function)(reinterpret_cast<std::uint8_t*>(self) + kCursorCache, nullptr, key);
}

// cache[id] (0x45c551..0x45c579, 0x45c698..0x45c6c9): the value slot of the
// id's entry, inserted with the key buffer's pair if missing.
std::uint32_t* CachedCursorSlot(Self* self, std::uint32_t id) {
    auto* key = reinterpret_cast<std::uint32_t*>(reinterpret_cast<std::uint8_t*>(self) + kCursorCacheKey);
    *key = id;
    std::uint8_t* node = CacheCall(S3RE_CALL(kCacheFind, watcom::WCSkipNonTempBase_BaseFind), self, key);
    if (node == nullptr) {
        node = CacheCall(S3RE_CALL(kCacheInsert, watcom::WCSkipNonTempBase_BaseInsert), self, key);
        if (node == nullptr) {
            return nullptr;  // (dereferenced by the caller, as the original)
        }
    }
    return reinterpret_cast<std::uint32_t*>(node - 4);
}

}  // namespace

std::uint32_t __fastcall CSiedlerMainWindow_OnDisplayChange(Self* self, void* edx, std::uint32_t hwnd,
                                                            std::uint32_t bits, std::uint32_t width,
                                                            std::uint32_t height);
using OnDisplayChangeFn = decltype(&CSiedlerMainWindow_OnDisplayChange);

S3RE_HOOK(0x0045b0d0, CSiedlerMainWindow_OnDisplayChange, OnDisplayChangeFn,
          Original_CSiedlerMainWindow_OnDisplayChange, CSiedlerMainWindow_OnDisplayChange);

std::uint32_t __fastcall CSiedlerMainWindow_SetGameCursor(Self* self, void* edx, std::uint32_t hwnd,
                                                          std::uint32_t id);
using SetGameCursorFn = decltype(&CSiedlerMainWindow_SetGameCursor);

S3RE_HOOK(0x0045c3a0, CSiedlerMainWindow_SetGameCursor, SetGameCursorFn, Original_CSiedlerMainWindow_SetGameCursor,
          CSiedlerMainWindow_SetGameCursor);

// Purpose: the screen mode changed (e.g. the game switched to full screen):
// loads the Windows cursor again and sets it, unless the game draws its own.
std::uint32_t __fastcall CSiedlerMainWindow_OnDisplayChange(Self* self, void*, std::uint32_t, std::uint32_t bits,
                                                            std::uint32_t width, std::uint32_t height) {
    S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, DebugLogFn)(texts::kDisplayChangeLog.c_str(), width, height, bits);
    const auto allocator = static_cast<std::uint8_t>(bits);
    if (self->mouse_surface == 0) {
        self->cursor = reinterpret_cast<std::uintptr_t>(
            g_importLoadCursorA.get()(nullptr, reinterpret_cast<const char*>(static_cast<std::uintptr_t>(kArrowCursor))));
        if (self->cursor == 0) {
            String location;
            framework::MakeEmpty(&location, allocator);
            framework::AssignThroughConstructors(&location, texts::kEmpty.c_str(), &allocator);
            ThrowCursorVerify(kLineArrow, &location);
            framework::CallEraseAndFree(&location);  // not reached
        }
        g_importSetCursor.get()(CursorHandle(self));
        if (self->unk28 != kNoCursorResource) {
            void* const instance = *reinterpret_cast<void* const*>(g_app.get() + kAppInstance);
            const std::uintptr_t resource = static_cast<std::uint16_t>(self->unk28);
            self->cursor = reinterpret_cast<std::uintptr_t>(
                g_importLoadCursorA.get()(instance, reinterpret_cast<const char*>(resource)));
            if (self->cursor == 0) {
                String location;
                framework::MakeEmpty(&location, allocator);
                AssignThroughAssignAndCopy(&location, texts::kEmpty.c_str(), allocator);
                ThrowCursorVerify(kLineGameCursor, &location);
                framework::CallEraseAndFree(&location);  // not reached
            }
        }
    }
    return reinterpret_cast<std::uintptr_t>(g_importSetCursor.get()(CursorHandle(self)));
}

// Purpose: switches the mouse pointer to one of the game's cursor shapes
// (loaded once and cached), or hides it; with the game's own drawn cursor it
// only remembers the shape.
std::uint32_t __fastcall CSiedlerMainWindow_SetGameCursor(Self* self, void*, std::uint32_t, std::uint32_t id) {
    if (self->mouse_surface != 0) {
        self->unk28 = id;
        return self->mouse_surface;
    }
    const auto allocator = static_cast<std::uint8_t>(id);
    self->cursor = reinterpret_cast<std::uintptr_t>(
        g_importLoadCursorA.get()(nullptr, reinterpret_cast<const char*>(static_cast<std::uintptr_t>(kArrowCursor))));
    if (self->cursor == 0) {
        String location;
        framework::MakeEmpty(&location, allocator);
        framework::AssignThroughConstructors(&location, texts::kEmpty.c_str(), &allocator);
        ThrowCursorVerify(kLineSetArrow, &location);
        framework::CallEraseAndFree(&location);  // not reached
    }
    g_importSetCursor.get()(CursorHandle(self));
    if (self->unk28 == kNoCursorResource) {
        g_importShowCursor.get()(1);
    }
    if (id == kNoCursorResource) {
        const std::int32_t shown = g_importShowCursor.get()(0);
        self->unk28 = id;
        return static_cast<std::uint32_t>(shown);
    }
    auto* key = reinterpret_cast<std::uint32_t*>(reinterpret_cast<std::uint8_t*>(self) + kCursorCacheKey);
    *key = id;
    if (CacheCall(S3RE_CALL(kCacheFind, watcom::WCSkipNonTempBase_BaseFind), self, key) == nullptr) {
        // 0x45c521..0x45c693: load the cursor and cache it.
        void* const instance = *reinterpret_cast<void* const*>(g_app.get() + kAppInstance);
        const std::uintptr_t resource = static_cast<std::uint16_t>(id);
        const std::uint32_t pair[2] = {
            id, reinterpret_cast<std::uintptr_t>(g_importLoadCursorA.get()(instance, reinterpret_cast<const char*>(resource)))};
        CacheCall(S3RE_CALL(kCacheInsert, watcom::WCSkipNonTempBase_BaseInsert), self, pair);
        if (*CachedCursorSlot(self, id) == 0) {
            String location;
            framework::MakeEmpty(&location, allocator);
            AssignThroughAssignAndCopy(&location, texts::kEmpty.c_str(), allocator);
            ThrowCursorVerify(kLineCachedCursor, &location, texts::kVerifyLoadedCursor.c_str());
            framework::CallEraseAndFree(&location);  // not reached
        }
    }
    self->cursor = *CachedCursorSlot(self, id);
    void* const result = g_importSetCursor.get()(CursorHandle(self));
    self->unk28 = id;
    return reinterpret_cast<std::uintptr_t>(result);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: LoadCursorA, SetCursor and GetLastError are recording fakes
// (LoadCursorA fails about one call in five: the VERIFY throws, caught),
// DebugLog a recording fake, g_app a fake application. Compared: EAX, the
// window's bytes, the calls and the throw (with the location's bytes).
// ---------------------------------------------------------------------------

namespace {

struct DisplayScript {
    test::Rng rng{1};
    std::vector<std::uint32_t> log;
};
DisplayScript* g_display = nullptr;
std::uint8_t g_fakeApp[16];

void* __stdcall FakeLoadCursor(void* instance, const char* name) {
    g_display->log.insert(g_display->log.end(),
                          {0x10adu, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(instance)),
                           static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(name))});
    if (g_display->rng.Chance(1, 5)) {
        return nullptr;
    }
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x50000 + g_display->rng.Below(0x1000)));
}

void* __stdcall FakeDisplaySetCursor(void* cursor) {
    g_display->log.insert(g_display->log.end(),
                          {0x5e7u, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(cursor))});
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(g_display->rng.Next32()));
}

std::uint32_t __stdcall FakeDisplayLastError() {
    g_display->log.push_back(0x1a5u);
    return 1400;
}

void __cdecl FakeDisplayLog(const char* format, ...) {
    va_list list;
    va_start(list, format);
    const std::uint32_t a = va_arg(list, std::uint32_t);
    const std::uint32_t b = va_arg(list, std::uint32_t);
    const std::uint32_t c = va_arg(list, std::uint32_t);
    va_end(list);
    g_display->log.insert(g_display->log.end(),
                          {0x109u, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(format)), a, b, c});
}

struct DisplayOutcome {
    std::uint32_t eax = 0;
    std::vector<std::uint8_t> window;
    std::vector<std::uint32_t> log;
    test::CaughtException caught;
};

std::uint32_t RunDisplayGuarded(OnDisplayChangeFn fn, Self* self, const std::uint32_t* a,
                                test::CaughtException* caught) {
    __try {
        return fn(self, nullptr, a[0], a[1], a[2], a[3]);
    } __except (test::CatchGameException(GetExceptionInformation(), caught)) {
        return 0xdead;
    }
}

template <typename T>
void PatchImport(const GameGlobal<T>& slot, T fake) {
    test::PatchBytes(slot.address(), &fake, sizeof(fake));
}

DisplayOutcome RunDisplay(OnDisplayChangeFn fn, const std::vector<std::uint8_t>& start, const std::uint32_t* args,
                          std::uint64_t seed) {
    DisplayOutcome out;
    out.window = start;
    DisplayScript script;
    script.rng = test::Rng(seed);
    g_display = &script;
    std::uint8_t* const savedApp = g_app.get();
    g_app.get() = g_fakeApp;
    PatchImport(g_importLoadCursorA, &FakeLoadCursor);
    PatchImport(g_importSetCursor, &FakeDisplaySetCursor);
    PatchImport(g_importGetLastError, &FakeDisplayLastError);
    {
        test::ScopedJump log(kDebugLog, reinterpret_cast<const void*>(&FakeDisplayLog));
        out.eax = RunDisplayGuarded(fn, reinterpret_cast<Self*>(out.window.data()), args, &out.caught);
    }
    test::UnpatchBytes(g_importGetLastError.address());
    test::UnpatchBytes(g_importSetCursor.address());
    test::UnpatchBytes(g_importLoadCursorA.address());
    g_app.get() = savedApp;
    out.log = std::move(script.log);
    g_display = nullptr;
    return out;
}

int CompareDisplay(test::Context& ctx, OnDisplayChangeFn fn, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        std::vector<std::uint8_t> start(0xc8);
        rng.Fill(start.data(), start.size());
        rng.Fill(g_fakeApp, sizeof(g_fakeApp));
        auto* self = reinterpret_cast<Self*>(start.data());
        if (rng.Chance(2, 3)) {
            self->mouse_surface = 0;
        }
        if (rng.Chance(1, 3)) {
            self->unk28 = kNoCursorResource;
        }
        std::uint32_t args[4];
        rng.Fill(args, sizeof(args));
        const std::uint64_t seed = rng.Next64();
        const DisplayOutcome expected = RunDisplay(Original_CSiedlerMainWindow_OnDisplayChange, start, args, seed);
        const DisplayOutcome actual = RunDisplay(fn, start, args, seed);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same = S3RE_EXPECT(expected.window == actual.window) && same;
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

// Wrong: the width and the height swapped in the log.
std::uint32_t __fastcall WrongDisplayChange(Self* self, void* edx, std::uint32_t hwnd, std::uint32_t bits,
                                            std::uint32_t width, std::uint32_t height) {
    return CSiedlerMainWindow_OnDisplayChange(self, edx, hwnd, bits, height, width);
}

}  // namespace

S3RE_TEST(MainWindowDisplayChange_MatchOriginal) {
    CompareDisplay(ctx, &CSiedlerMainWindow_OnDisplayChange, 2000);
}

S3RE_TEST(MainWindowDisplayChange_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareDisplay(probe, &WrongDisplayChange, 400) > 0);
}

// SetGameCursor: the same fakes plus ShowCursor; the cache's find and insert
// are recording stubs (the key, or the pair, by contents) that answer from
// the script: null, or one of four fake nodes whose value (the dword before
// the returned pointer) is 0 about one time in eight.

namespace {

std::uint32_t g_cursorNodes[8];

std::int32_t __stdcall FakeShowCursor(std::int32_t show) {
    g_display->log.insert(g_display->log.end(), {0x5c0u, static_cast<std::uint32_t>(show)});
    return static_cast<std::int32_t>(g_display->rng.Below(5)) - 2;
}

std::uint32_t CacheAnswer(std::uint32_t callee, const std::uint32_t* args, bool mayFail) {
    const auto* entry = reinterpret_cast<const std::uint32_t*>(args[0]);
    g_display->log.insert(g_display->log.end(), {callee, entry[0], entry[1]});
    if (mayFail && g_display->rng.Chance(1, 2)) {
        return 0;
    }
    const std::uint32_t node = g_display->rng.Below(4);
    g_cursorNodes[2 * node] = g_display->rng.Chance(1, 8) ? 0 : 0x60000 + g_display->rng.Below(0x1000);
    return reinterpret_cast<std::uint32_t>(&g_cursorNodes[2 * node + 1]);
}

struct GameCursorOutcome {
    std::uint32_t eax = 0;
    std::vector<std::uint8_t> window;
    std::vector<std::uint32_t> log;
    test::CaughtException caught;
};

std::uint32_t RunGameCursorGuarded(SetGameCursorFn fn, Self* self, std::uint32_t hwnd, std::uint32_t id,
                                   test::CaughtException* caught) {
    __try {
        return fn(self, nullptr, hwnd, id);
    } __except (test::CatchGameException(GetExceptionInformation(), caught)) {
        return 0xdead;
    }
}

GameCursorOutcome RunGameCursor(SetGameCursorFn fn, const std::vector<std::uint8_t>& start, std::uint32_t hwnd,
                                std::uint32_t id, std::uint64_t seed) {
    GameCursorOutcome out;
    out.window = start;
    DisplayScript script;
    script.rng = test::Rng(seed);
    g_display = &script;
    std::uint8_t* const savedApp = g_app.get();
    g_app.get() = g_fakeApp;
    PatchImport(g_importLoadCursorA, &FakeLoadCursor);
    PatchImport(g_importSetCursor, &FakeDisplaySetCursor);
    PatchImport(g_importGetLastError, &FakeDisplayLastError);
    PatchImport(g_importShowCursor, &FakeShowCursor);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(nullptr);
        stubs.Install<1, kCacheFind>([](CGameData*, std::uint32_t, const std::uint32_t* args) {
            return CacheAnswer(0xf1d, args, true);
        });
        stubs.Install<1, kCacheInsert>([](CGameData*, std::uint32_t, const std::uint32_t* args) {
            return CacheAnswer(0x125, args, false);
        });
        out.eax = RunGameCursorGuarded(fn, reinterpret_cast<Self*>(out.window.data()), hwnd, id, &out.caught);
        for (const test::StubCall& call : stubs.Take()) {  // ECX: the cache inside the window
            out.log.push_back(call.self - reinterpret_cast<std::uint32_t>(out.window.data()));
        }
    }
    test::UnpatchBytes(g_importShowCursor.address());
    test::UnpatchBytes(g_importGetLastError.address());
    test::UnpatchBytes(g_importSetCursor.address());
    test::UnpatchBytes(g_importLoadCursorA.address());
    g_app.get() = savedApp;
    out.log.insert(out.log.end(), script.log.begin(), script.log.end());
    g_display = nullptr;
    return out;
}

int CompareGameCursor(test::Context& ctx, SetGameCursorFn fn, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        std::vector<std::uint8_t> start(0xc8);
        rng.Fill(start.data(), start.size());
        rng.Fill(g_fakeApp, sizeof(g_fakeApp));
        auto* self = reinterpret_cast<Self*>(start.data());
        if (rng.Chance(3, 4)) {
            self->mouse_surface = 0;
        }
        if (rng.Chance(1, 3)) {
            self->unk28 = kNoCursorResource;
        }
        const std::uint32_t hwnd = rng.Next32();
        const std::uint32_t id = rng.Chance(1, 4) ? kNoCursorResource : rng.Chance(1, 2) ? rng.Below(0x80) : rng.Next32();
        const std::uint64_t seed = rng.Next64();
        const GameCursorOutcome expected =
            RunGameCursor(Original_CSiedlerMainWindow_SetGameCursor, start, hwnd, id, seed);
        const GameCursorOutcome actual = RunGameCursor(fn, start, hwnd, id, seed);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same = S3RE_EXPECT(expected.window == actual.window) && same;
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        same = S3RE_EXPECT(expected.caught == actual.caught) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (id %08x)", i, id);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: a hidden cursor is not shown again.
std::uint32_t __fastcall WrongGameCursor(Self* self, void* edx, std::uint32_t hwnd, std::uint32_t id) {
    if (self->mouse_surface == 0 && self->unk28 == kNoCursorResource) {
        self->unk28 = 0;
    }
    return CSiedlerMainWindow_SetGameCursor(self, edx, hwnd, id);
}

}  // namespace

S3RE_TEST(MainWindowGameCursor_MatchOriginal) {
    CompareGameCursor(ctx, &CSiedlerMainWindow_SetGameCursor, 3000);
}

S3RE_TEST(MainWindowGameCursor_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareGameCursor(probe, &WrongGameCursor, 400) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
