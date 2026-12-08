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

#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/debug_log.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using menus::CDrawer;
using msvc6::String;

using Slot1Fn = std::uint32_t(__fastcall*)(CDrawer* self, void* edx, std::uint32_t argument);
using SetCursorFn = std::uint32_t(__fastcall*)(CDrawer* self, void* edx, std::int32_t cursor);
using AtoiFn = std::int32_t(__cdecl*)(const char* text);
using ThrowWin32ErrorFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                            std::uint32_t error, const String* location);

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
        reinterpret_cast<ThrowWin32ErrorFn>(kThrowWin32Error)(texts::kVerifyClientToScreenMain.c_str(),
                                                              texts::kNetdialogsFile.c_str(), kLineClientToScreen,
                                                              error, &location);
    });
    framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
    __assume(0);
}

// 0x498aa9..0x498c1c: the video window placed over the menu window.
void PlaceVideoWindow(CDrawer* self, const char* answer) {
    void* const videoWindow =
        reinterpret_cast<void*>(static_cast<std::intptr_t>(reinterpret_cast<AtoiFn>(kAtoi)(answer)));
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
    reinterpret_cast<SetCursorFn>(kSetCursor)(self, nullptr, kHiddenCursor);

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
S3RE_HOOK_UNVERIFIED(0x004988d0, MenuDrawer_PlayVideo, MenuDrawerPlayVideoFn, Original_MenuDrawer_PlayVideo,
                     MenuDrawer_PlayVideo);

}  // namespace s3re::game
