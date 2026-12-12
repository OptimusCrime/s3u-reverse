// The start of a menu video (Dirk\netdialogs.cpp; re/ui_classes.md,
// "Menus::priv::CDrawer"). Its end is StopVideo 0x498d60
// (drawer_stop_video.cpp).
//
// Menus::priv::CDrawer::PlayVideo (0x004988d0): (const string* file)
//   thiscall, ret 4. A local String alias = "test" (string(text, al)
//   0x407a50, string(that, 0, -1, al) 0x4078a0, alias.assign(copy, 0, npos)
//   0x401d60, the temporaries freed second first). Then virtual slot 5
//   (+0x14) (1) (the drawer releases its surfaces, keeping the graphics),
//   SendMessageA(window +0xc, 0x804, 0, 0), SetCursor(-1) 0x4986b0 (the
//   cursor hidden). Four MCI commands are formatted (wsprintfA, 0x400-byte
//   buffers): "open AVIVideo!%s alias %s" (file, alias, and the window as
//   an extra argument the format ignores), "window %s handle %u" (alias,
//   window), "status %s window handle" (alias), "play %s window notify"
//   (alias). mciSendStringA(open, 0, 0, 0); DebugLog("MCI: %i %s", result,
//   file); a result with a non-zero low word ends it. mciSendStringA(status,
//   into the open command's buffer, 0x400, 0); when that returns 0 the
//   answer is the video window (atoi 0x61f39d): GetClientRect(window, local
//   rectangle; not used), POINT p = (0, 0), VERIFY(::ClientToScreen
//   (hMainWindow, &p)) (netdialogs.cpp line 6626; a failure throws through
//   Win32::ThrowWin32Error 0x610de0 with GetLastError and a location string
//   built from "": _Tidy + assign(text, n) 0x4021c0, string(that, 0, -1, al)
//   0x4078a0, assign(copy, 0, npos)), and MoveWindow(video window, -p.x,
//   -p.y, 640, 480, TRUE). Then mciSendStringA(window, a 0x80-byte answer,
//   0x80, window), DebugLog as above, a non-zero low word ends it;
//   mciSendStringA(play, the answer, 0x80, window), DebugLog. The alias is
//   destroyed (erase(0, npos) and _Tidy(true), inlined). EAX = the last
//   mciSendStringA's result.
//
// Known differences: the allocator bytes of the alias, the location and
// their temporaries are uninitialized stack bytes in the original (0 in
// ours; they never leave the function). The original's EH states also
// free the location's temporaries when their construction throws (out of
// memory); ours frees only the location and the alias then.

#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/debug_log.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "game/ui/dialog_test_kit.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_misc.cpp
std::int32_t __cdecl Crt_atoi(const char* text);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
// ui/menu_drawer_cursor.cpp
std::uint32_t __fastcall MenuDrawer_SetCursor(game::menus::CDrawer* self, void*, std::int32_t cursor);

namespace {

using menus::CDrawer;
using msvc6::String;

using Slot1Fn = std::uint32_t(__fastcall*)(CDrawer* self, void* edx, std::uint32_t argument);
using SetCursorFn = std::uint32_t(__fastcall*)(CDrawer* self, void* edx, std::int32_t cursor);

constexpr std::uintptr_t kSetCursor = 0x004986b0;       // Menus::priv::CDrawer::SetCursor(cursor) ret 4
constexpr std::uintptr_t kAtoi = 0x0061f39d;            // atoi (cdecl)
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0; // Win32::ThrowWin32Error (fastcall)
constexpr std::uint32_t kSlotReleaseSurfaces = 5;       // +0x14: (keepGraphics)
constexpr std::uint32_t kKeepGraphics = 1;
constexpr std::uint32_t kMessageVideoStarts = 0x804;    // to the window thread
constexpr std::int32_t kHiddenCursor = -1;
constexpr std::uint32_t kCommandBytes = 0x400;          // each formatted MCI command
constexpr std::uint32_t kAnswerBytes = 0x80;
constexpr std::uint32_t kMciErrorMask = 0xffff;         // the low word: the MCI error code
constexpr std::int32_t kVideoWidth = 640;
constexpr std::int32_t kVideoHeight = 480;
constexpr std::int32_t kRepaint = 1;
constexpr std::uint32_t kLineClientToScreen = 6626;     // netdialogs.cpp, the VERIFY
constexpr std::uint8_t kAllocator = 0;                  // uninitialized stack bytes in the original

void* WindowOf(const CDrawer* self) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(self->window)); }

// The alias: destroyed (erase, _Tidy(true)) when the function ends or a
// throw unwinds it, like the original's local.
struct AliasString {
    String text;
    AliasString() { framework::MakeEmpty(&text, kAllocator); }
    ~AliasString() { framework::EraseAndFree(&text); }
    AliasString(const AliasString&) = delete;
    AliasString& operator=(const AliasString&) = delete;
};

std::uint32_t SendLogged(const char* command, char* answer, std::uint32_t length, void* window, const String* file) {
    const std::uint32_t result = g_importMciSendStringA.get()(command, answer, length, window);
    GameDebugLog(texts::kMciResultLog, result, msvc6::detail::CStr(file));
    return result;
}

bool Failed(std::uint32_t result) { return (result & kMciErrorMask) != 0; }

// 0x498aec..0x498bc5: VERIFY(::ClientToScreen (hMainWindow, &p)) failed.
[[noreturn]] void ThrowClientToScreenFailed() {
    String location;
    framework::MakeEmpty(&location, kAllocator);
    {
        String fromText;
        framework::MakeEmpty(&fromText, kAllocator);
        const char* const text = texts::kEmpty.c_str();
        msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
        String copy;
        msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, 0xffffffffu, &kAllocator);
        msvc6::String_AssignSubstr(&location, nullptr, &copy, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&copy, nullptr, 1);
        msvc6::String_Tidy(&fromText, nullptr, 1);
    }
    const std::uint32_t error = g_importGetLastError.get()();
    framework::DestroyedOnUnwind(&location, [&] {
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(texts::kVerifyClientToScreenMain.c_str(),
                                                           texts::kNetdialogsFile.c_str(), kLineClientToScreen, error,
                                                           &location);
    });
    framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
    __assume(0);
}

// 0x498aa9..0x498c1c: the video window placed over the menu window.
void PlaceVideoWindow(CDrawer* self, const char* answer) {
    void* const videoWindow =
        reinterpret_cast<void*>(static_cast<std::intptr_t>(S3RE_CALL(kAtoi, msvc6::Crt_atoi)(answer)));
    RECT client;
    g_importGetClientRect.get()(WindowOf(self), &client);
    POINT point{0, 0};
    if (g_importClientToScreen.get()(WindowOf(self), &point) == 0) {
        ThrowClientToScreenFailed();
    }
    g_importMoveWindow.get()(videoWindow, -point.x, -point.y, kVideoWidth, kVideoHeight, kRepaint);
}

}  // namespace

// Purpose: plays a video in the menus (the intro, the campaign videos):
// releases the drawer's surfaces, hides the cursor, opens the AVI file
// through MCI in a window placed over the menu window and starts it; the
// window is notified when it ends (then StopVideo runs).
std::uint32_t __fastcall MenuDrawer_PlayVideo(CDrawer* self, void* /*edx*/, const String* file) {
    AliasString alias;
    framework::AssignThroughConstructors(&alias.text, texts::kVideoAlias.c_str(), &kAllocator);
    reinterpret_cast<Slot1Fn>(reinterpret_cast<const std::uintptr_t*>(
        static_cast<std::uintptr_t>(self->vtable))[kSlotReleaseSurfaces])(self, nullptr, kKeepGraphics);
    g_importSendMessageA.get()(WindowOf(self), kMessageVideoStarts, 0, 0);
    S3RE_CALL(kSetCursor, MenuDrawer_SetCursor)(reinterpret_cast<game::menus::CDrawer*>(self), nullptr, kHiddenCursor);

    char openCommand[kCommandBytes];
    char windowCommand[kCommandBytes];
    char statusCommand[kCommandBytes];
    char playCommand[kCommandBytes];
    const char* const aliasText = msvc6::detail::CStr(&alias.text);
    g_importWsprintfA.get()(openCommand, texts::kMciOpenAviVideo.c_str(), msvc6::detail::CStr(file), aliasText,
                            self->window);
    g_importWsprintfA.get()(windowCommand, texts::kMciWindowHandle.c_str(), aliasText, self->window);
    g_importWsprintfA.get()(statusCommand, texts::kMciStatusWindowHandle.c_str(), aliasText);
    g_importWsprintfA.get()(playCommand, texts::kMciPlayWindowNotify.c_str(), aliasText);

    std::uint32_t result = SendLogged(openCommand, nullptr, 0, nullptr, file);
    if (Failed(result)) {
        return result;
    }
    // The status answer goes into the open command's buffer.
    if (g_importMciSendStringA.get()(statusCommand, openCommand, kCommandBytes, nullptr) == 0) {
        PlaceVideoWindow(self, openCommand);
    }
    char answer[kAnswerBytes];
    result = SendLogged(windowCommand, answer, kAnswerBytes, WindowOf(self), file);
    if (Failed(result)) {
        return result;
    }
    return SendLogged(playCommand, answer, kAnswerBytes, WindowOf(self), file);
}

using MenuDrawerPlayVideoFn = decltype(&MenuDrawer_PlayVideo);
S3RE_HOOK(0x004988d0, MenuDrawer_PlayVideo, MenuDrawerPlayVideoFn, Original_MenuDrawer_PlayVideo,
          MenuDrawer_PlayVideo);

// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the drawer (the
// scene's thiscall vtable, slot 5 recorded) and the file name string in the
// scene; wsprintfA (formats for real, logs the format and the commands),
// mciSendStringA (logs the command; mostly 0, sometimes an MCI error, the
// status answer a window number or a failure), SendMessageA, GetClientRect,
// ClientToScreen (fails one time in eight), MoveWindow and GetLastError
// recording stubs in the import table; SetCursor, atoi and ThrowWin32Error
// (logs the location's contents, then throws a game exception) recording
// stubs. Compared: the scene, the heap, the calls, DebugLog, the throw, EAX.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kTestThis = 0x100;
constexpr std::size_t kTestFile = 0x300;
constexpr std::size_t kTestFileBuffer = 0x340;

std::uint32_t TextHash(const char* text) {
    std::uint32_t hash = 0x811c9dc5u;
    for (const char* p = text; p != nullptr && *p != 0; ++p) {
        hash = (hash ^ static_cast<std::uint8_t>(*p)) * 16777619u;
    }
    return hash;
}

std::uint32_t Word(const void* p) { return scene::Norm(scene::Address(p)); }

int __cdecl WsprintfStub(char* buffer, const char* format, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    const int written = wsprintfA(buffer, format, a, b, c);
    scene::Log({0x6552d0u, Word(buffer), TextHash(format), TextHash(buffer)});
    return written;
}

std::uint32_t __stdcall MciStub(const char* command, char* answer, std::uint32_t length, void* window) {
    scene::Log({0x655370u, TextHash(command), Word(answer), length, Word(window)});
    test::Rng& rng = scene::Current().rng;
    if (length == kCommandBytes) {  // the status command: the video window
        if (rng.Chance(1, 4)) {
            return 0x100u + rng.Below(8);
        }
        wsprintfA(answer, "%u", rng.Below(100000));
        return 0;
    }
    return rng.Chance(1, 6) ? (rng.Next32() & 0xffff0000u) | (1 + rng.Below(0x200)) : rng.Next32() & 0xffff0000u;
}

std::uint32_t __stdcall SendMessageStub(void* window, std::uint32_t message, std::uint32_t wParam,
                                        std::uint32_t lParam) {
    scene::Log({0x6552f4u, Word(window), message, wParam, lParam});
    return 0x5e0du;
}

std::uint32_t __stdcall GetClientRectStub(void* window, RECT* rect) {
    scene::Log({0x6552ccu, Word(window), Word(rect)});
    rect->left = 1;
    rect->top = 2;
    rect->right = 3;
    rect->bottom = 4;
    return 1;
}

std::uint32_t __stdcall ClientToScreenStub(void* window, POINT* point) {
    scene::Log({0x6552bcu, Word(window), Word(point), static_cast<std::uint32_t>(point->x),
                static_cast<std::uint32_t>(point->y)});
    test::Rng& rng = scene::Current().rng;
    if (rng.Chance(1, 8)) {
        return 0;
    }
    point->x = static_cast<LONG>(rng.Below(2000)) - 1000;
    point->y = static_cast<LONG>(rng.Below(2000)) - 1000;
    return 1;
}

std::uint32_t __stdcall MoveWindowStub(void* window, std::int32_t x, std::int32_t y, std::int32_t w, std::int32_t h,
                                       std::int32_t repaint) {
    scene::Log({0x6552c8u, Word(window), static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y),
                static_cast<std::uint32_t>(w), static_cast<std::uint32_t>(h), static_cast<std::uint32_t>(repaint)});
    return 1;
}

std::uint32_t __stdcall GetLastErrorStub() {
    scene::Log({0x6550e8u});
    return 1400;
}

std::uint32_t __fastcall SetCursorStub(CDrawer* self, void*, std::int32_t cursor) {
    scene::Log({static_cast<std::uint32_t>(kSetCursor), Word(self), static_cast<std::uint32_t>(cursor)});
    return 0x5c00u;
}

std::int32_t __cdecl AtoiStub(const char* text) {
    scene::Log({static_cast<std::uint32_t>(kAtoi), TextHash(text)});
    return std::atoi(text);
}

void __fastcall ThrowWin32ErrorStub(const char* expression, const char* file, std::uint32_t line,
                                    std::uint32_t error, const String* location) {
    scene::Log({static_cast<std::uint32_t>(kThrowWin32Error), Word(expression), Word(file), line, error,
                dt::StringContents(scene::Address(location))});
    using ThrowFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line);
    reinterpret_cast<ThrowFn>(dt::kThrowOutOfMemory)("x", "y", 1);
}

struct ImportPatch {
    std::uintptr_t slot;
    const void* stub;
};

void Compare(test::Context& ctx, MenuDrawerPlayVideoFn ours, int cases) {
    const ImportPatch imports[] = {
        {g_importWsprintfA.address(), reinterpret_cast<const void*>(&WsprintfStub)},
        {g_importMciSendStringA.address(), reinterpret_cast<const void*>(&MciStub)},
        {g_importSendMessageA.address(), reinterpret_cast<const void*>(&SendMessageStub)},
        {g_importGetClientRect.address(), reinterpret_cast<const void*>(&GetClientRectStub)},
        {g_importClientToScreen.address(), reinterpret_cast<const void*>(&ClientToScreenStub)},
        {g_importMoveWindow.address(), reinterpret_cast<const void*>(&MoveWindowStub)},
        {g_importGetLastError.address(), reinterpret_cast<const void*>(&GetLastErrorStub)},
    };
    for (const ImportPatch& patch : imports) {
        const auto value = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(patch.stub));
        test::PatchBytes(patch.slot, &value, 4);
    }
    dt::Stubs stubs;
    stubs.Custom(static_cast<std::uint32_t>(kSetCursor), reinterpret_cast<const void*>(&SetCursorStub))
        .Custom(static_cast<std::uint32_t>(kAtoi), reinterpret_cast<const void*>(&AtoiStub))
        .Custom(static_cast<std::uint32_t>(kThrowWin32Error), reinterpret_cast<const void*>(&ThrowWin32ErrorStub));
    scene::ThisSlot(4 * kSlotReleaseSurfaces, 1);
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(scene::Current().scene, scene::kSceneBytes);
        scene::Put32(kTestThis, scene::ThisVtableAddress());
        scene::PutRandomString(fill, kTestFile, kTestFileBuffer);
        std::memcpy(initial, scene::Current().scene, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kTestThis);
        const std::uint32_t file = scene::SceneAt(kTestFile);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = dt::RunCase(initial, options, -1, [&] {
            return Original_MenuDrawer_PlayVideo(reinterpret_cast<CDrawer*>(self), nullptr,
                                                 reinterpret_cast<const String*>(file));
        });
        const scene::Result b = dt::RunCase(initial, options, -1, [&] {
            return ours(reinterpret_cast<CDrawer*>(self), nullptr, reinterpret_cast<const String*>(file));
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "MenuDrawer_PlayVideo", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
    for (const ImportPatch& patch : imports) {
        test::UnpatchBytes(patch.slot);
    }
}

// Wrong: the video window is not moved by the menu window's position.
std::uint32_t __fastcall WrongPlayVideo(CDrawer* self, void* edx, const String* file) {
    AliasString alias;
    framework::AssignThroughConstructors(&alias.text, texts::kVideoAlias.c_str(), &kAllocator);
    reinterpret_cast<Slot1Fn>(reinterpret_cast<const std::uintptr_t*>(
        static_cast<std::uintptr_t>(self->vtable))[kSlotReleaseSurfaces])(self, edx, kKeepGraphics);
    g_importSendMessageA.get()(WindowOf(self), kMessageVideoStarts, 0, 0);
    reinterpret_cast<SetCursorFn>(kSetCursor)(self, nullptr, kHiddenCursor);
    char openCommand[kCommandBytes];
    char windowCommand[kCommandBytes];
    char playCommand[kCommandBytes];
    const char* const aliasText = msvc6::detail::CStr(&alias.text);
    g_importWsprintfA.get()(openCommand, texts::kMciOpenAviVideo.c_str(), msvc6::detail::CStr(file), aliasText,
                            self->window);
    g_importWsprintfA.get()(windowCommand, texts::kMciWindowHandle.c_str(), aliasText, self->window);
    g_importWsprintfA.get()(playCommand, texts::kMciPlayWindowNotify.c_str(), aliasText);
    std::uint32_t result = SendLogged(openCommand, nullptr, 0, nullptr, file);
    if (Failed(result)) {
        return result;
    }
    char answer[kAnswerBytes];
    result = SendLogged(windowCommand, answer, kAnswerBytes, WindowOf(self), file);
    if (Failed(result)) {
        return result;
    }
    return SendLogged(playCommand, answer, kAnswerBytes, WindowOf(self), file);
}

}  // namespace

S3RE_TEST(MenuDrawerPlayVideo_MatchOriginal) {
    Compare(ctx, &MenuDrawer_PlayVideo, 1500);
}

S3RE_TEST(MenuDrawerPlayVideo_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongPlayVideo, 200);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game
