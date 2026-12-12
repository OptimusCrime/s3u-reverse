// The end of a menu video (Dirk\netdialogs.cpp; netdialogs-r17).
//
// Menus::priv::CDrawer::StopVideo (0x00498d60): () thiscall. A local
//   String alias = "test" (built through two temporaries: assign 0x4021c0,
//   assign(x, 0, -1) 0x401d60, then the local takes the second over with
//   assign(x, 0, npos); the temporaries freed second first, _Tidy(true)
//   0x402170). DebugLog "STOPAVI"; wsprintfA(command, "close %s wait",
//   alias) into a 0x100-byte local; mciSendStringA(command, a 0x80-byte
//   local for the answer, 0x80, the window +0xc); DebugLog "STOPAVI end
//   1"; SendMessageTimeoutA(window, 0x804, 1, 0, SMTO_BLOCK |
//   SMTO_ABORTIFHUNG, 10000, null): 0 -> throw new
//   CAppNotActiveException(string(""), 1) (framework::ThrowAppNotActive,
//   the same calls); otherwise virtual slot 11 (+0x2c) (1) (the drawer
//   restores its surfaces), DebugLog "STOPAVI end 2", SetCursor(0)
//   0x4986b0, DebugLog "STOPAVI end 3"; the alias destroyed (erase(0,
//   npos) 0x407b10, _Tidy(true)). On the throw the original's unwinding
//   frees the alias; ours does it in a destructor (our frame's unwinding
//   runs it as well). The allocator bytes of the alias and its temporaries
//   are uninitialized stack bytes in the original (0 in ours); they never
//   leave the function (docs/reimplementation_notes.md, "Uninitialized
//   stack data in general").

#include "game/call.h"
#include "game/ui/menus_layout.h"
#include "game/framework/app_not_active.h"
#include "game/globals.h"
#include "game/debug_log.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_AssignChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/menu_drawer_cursor.cpp
std::uint32_t __fastcall MenuDrawer_SetCursor(game::menus::CDrawer* self, void*, std::int32_t cursor);

namespace {

using msvc6::String;
using AssignCharsFn = String*(__fastcall*)(String* self, void* edx, const char* s, std::uint32_t n);
using SetCursorFn = void(__fastcall*)(std::uintptr_t self, void* edx, std::int32_t cursor);
using Slot1Fn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t argument);

constexpr std::uintptr_t kAssignSubstr = 0x00401d60;  // assign(x, pos, n) (ours)
constexpr std::uintptr_t kAssignChars = 0x004021c0;   // assign(s, n) (ours)
constexpr std::uintptr_t kErase = 0x00407b10;         // erase(pos, n) (ours)
constexpr std::uintptr_t kTidy = 0x00402170;          // _Tidy(built) (ours)
constexpr std::uintptr_t kSetCursor = 0x004986b0;     // Menus::priv::CDrawer::SetCursor
constexpr std::uint32_t kAll = 0xffffffffu;           // the literal -1 the original pushes as n
constexpr std::uint8_t kAllocator = 0;                // uninitialized stack bytes in the original
constexpr std::uint32_t kCommandBytes = 0x100;        // the original's command buffer (esp+0x158..)
constexpr std::uint32_t kAnswerBytes = 0x80;
constexpr std::uint32_t kMessageVideoEnded = 0x804;   // to the window thread
constexpr std::uint32_t kSendFlags = SMTO_BLOCK | SMTO_ABORTIFHUNG;
constexpr std::uint32_t kSendTimeout = 10000;         // milliseconds
constexpr std::uint32_t kSlotRestore = 11;            // +0x2c: (1) re-creates the drawer's surfaces
constexpr std::int32_t kDefaultCursor = 0;

#pragma pack(push, 1)
struct DrawerFields {
    const std::uintptr_t* vtable;  // 0x00
    std::uint8_t unk04[8];
    HWND window;                   // 0x0c
};
#pragma pack(pop)
static_assert(offsetof(DrawerFields, window) == 0x0c);

void Tidy(String* s, bool built) { S3RE_CALL(kTidy, msvc6::String_Tidy)(s, nullptr, built ? 1 : 0); }

void Empty(String* s) {
    s->allocator = kAllocator;
    Tidy(s, false);
}

// The alias: destroyed (erase, _Tidy(true)) when the function ends or a
// throw unwinds it, like the original's local.
struct AliasString {
    String text;
    AliasString() { Empty(&text); }
    ~AliasString() {
        S3RE_CALL(kErase, msvc6::String_Erase)(&text, nullptr, 0, msvc6::detail::Npos());
        Tidy(&text, true);
    }
    AliasString(const AliasString&) = delete;
    AliasString& operator=(const AliasString&) = delete;
};

}  // namespace

// Purpose: Ends a video shown in the menus (intro, mission videos): closes
// the MCI device, waits for the window thread, restores the drawer's
// surfaces and the mouse cursor.
void __fastcall MenuDrawer_StopVideo(std::uintptr_t self, void*) {
    auto* drawer = reinterpret_cast<DrawerFields*>(self);
    AliasString alias;
    {
        String first;
        Empty(&first);
        const char* name = texts::kVideoAlias.c_str();
        S3RE_CALL(kAssignChars, msvc6::String_AssignChars)(&first, nullptr, name, msvc6::detail::Length(name));
        String second;
        Empty(&second);
        S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(&second, nullptr, &first, 0, kAll);
        S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr)(&alias.text, nullptr, &second, 0, msvc6::detail::Npos());
        Tidy(&second, true);
        Tidy(&first, true);
    }
    GameDebugLog(texts::kStopAvi);
    char command[kCommandBytes];
    char answer[kAnswerBytes];
    g_importWsprintfA.get()(command, texts::kMciCloseWait.c_str(), msvc6::detail::CStr(&alias.text));
    g_importMciSendStringA.get()(command, answer, kAnswerBytes, drawer->window);
    GameDebugLog(texts::kStopAviEnd1);
    if (g_importSendMessageTimeoutA.get()(drawer->window, kMessageVideoEnded, 1, 0, kSendFlags, kSendTimeout,
                                          nullptr) == 0) {
        framework::ThrowAppNotActive();
    }
    reinterpret_cast<Slot1Fn>(drawer->vtable[kSlotRestore])(self, nullptr, 1);
    GameDebugLog(texts::kStopAviEnd2);
    S3RE_CALL(kSetCursor, MenuDrawer_SetCursor)(reinterpret_cast<game::menus::CDrawer*>(self), nullptr, kDefaultCursor);
    GameDebugLog(texts::kStopAviEnd3);
}

using StopVideoFn = void(__fastcall*)(std::uintptr_t self, void* edx);
S3RE_HOOK(0x00498d60, MenuDrawer_StopVideo, StopVideoFn, Original_MenuDrawer_StopVideo, MenuDrawer_StopVideo);

// ---------------------------------------------------------------------------
// Tests (test/scene.h): the drawer in the scene with the scene's recording
// vtable; wsprintfA, mciSendStringA and SendMessageTimeoutA recording stubs
// in the import table (the texts by contents; SendMessageTimeoutA fails at
// random, so the throw and its unwinding are compared, sometimes with the
// exception's allocation failing); SetCursor a recording stub. Compared:
// the scene, the heap, the calls, DebugLog, the throw.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;

void LogText(const char* text) {
    const std::uint32_t length = static_cast<std::uint32_t>(std::strlen(text));
    scene::Log({length});
    for (std::uint32_t i = 0; i < length; ++i) {
        scene::Log({static_cast<std::uint8_t>(text[i])});
    }
}

int __cdecl WsprintfStub(char* buffer, const char* format, const char* argument) {
    scene::Log({0x6552d0u, scene::Norm(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(buffer)))});
    LogText(format);
    LogText(argument);
    return wsprintfA(buffer, format, argument);
}

std::uint32_t __stdcall MciStub(const char* command, char* answer, std::uint32_t length, void* window) {
    scene::Log({0x655370u, scene::Norm(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(answer))), length,
                static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(window))});
    LogText(command);
    return 0;
}

std::uint32_t __stdcall SendStub(void* window, std::uint32_t message, std::uint32_t wParam, std::uint32_t lParam,
                                 std::uint32_t flags, std::uint32_t timeout, std::uint32_t* result) {
    scene::Log({0x6552d4u, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(window)), message, wParam,
                lParam, flags, timeout, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(result))});
    return scene::Current().rng.Chance(1, 3) ? 0 : 1;
}

void __fastcall SetCursorStub(std::uintptr_t self, void*, std::int32_t cursor) {
    scene::Log({static_cast<std::uint32_t>(kSetCursor), scene::Norm(static_cast<std::uint32_t>(self)),
                static_cast<std::uint32_t>(cursor)});
}

void PatchImport(std::uintptr_t slot, const void* stub) {
    const auto value = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(stub));
    test::PatchBytes(slot, &value, 4);
}

void Compare(test::Context& ctx, StopVideoFn ours, int cases) {
    PatchImport(g_importWsprintfA.address(), reinterpret_cast<const void*>(&WsprintfStub));
    PatchImport(g_importMciSendStringA.address(), reinterpret_cast<const void*>(&MciStub));
    PatchImport(g_importSendMessageTimeoutA.address(), reinterpret_cast<const void*>(&SendStub));
    test::ScopedJump setCursor(kSetCursor, reinterpret_cast<const void*>(&SetCursorStub));
    scene::ThisSlot(4 * kSlotRestore, 1);
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis, scene::ThisVtableAddress());
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        scene::RunOptions options;
        options.seed = fill.Next64();
        if (fill.Chance(1, 6)) {
            options.failAllocation = 1;  // the exception (allocation 0 is the alias's text)
        }
        const scene::Result a = scene::Run(initial, options, [&] {
            Original_MenuDrawer_StopVideo(self, nullptr);
            return 0u;
        });
        const scene::Result b = scene::Run(initial, options, [&] {
            ours(self, nullptr);
            return 0u;
        });
        if (!scene::Same(ctx, a, b, 0, "MenuDrawer_StopVideo", i)) {
            break;
        }
    }
    test::UnpatchBytes(g_importSendMessageTimeoutA.address());
    test::UnpatchBytes(g_importMciSendStringA.address());
    test::UnpatchBytes(g_importWsprintfA.address());
}

// Wrong: no "STOPAVI end 2".
void __fastcall WrongStopVideo(std::uintptr_t self, void*) {
    auto* drawer = reinterpret_cast<DrawerFields*>(self);
    AliasString alias;
    const char* name = texts::kVideoAlias.c_str();
    reinterpret_cast<AssignCharsFn>(kAssignChars)(&alias.text, nullptr, name, msvc6::detail::Length(name));
    GameDebugLog(texts::kStopAvi);
    char command[kCommandBytes];
    char answer[kAnswerBytes];
    g_importWsprintfA.get()(command, texts::kMciCloseWait.c_str(), msvc6::detail::CStr(&alias.text));
    g_importMciSendStringA.get()(command, answer, kAnswerBytes, drawer->window);
    GameDebugLog(texts::kStopAviEnd1);
    if (g_importSendMessageTimeoutA.get()(drawer->window, kMessageVideoEnded, 1, 0, kSendFlags, kSendTimeout,
                                          nullptr) == 0) {
        framework::ThrowAppNotActive();
    }
    reinterpret_cast<Slot1Fn>(drawer->vtable[kSlotRestore])(self, nullptr, 1);
    reinterpret_cast<SetCursorFn>(kSetCursor)(self, nullptr, kDefaultCursor);
    GameDebugLog(texts::kStopAviEnd3);
}

}  // namespace

S3RE_TEST(MenuDrawerStopVideo_MatchOriginal) {
    Compare(ctx, &MenuDrawer_StopVideo, 600);
}

S3RE_TEST(MenuDrawerStopVideo_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongStopVideo, 100);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game
