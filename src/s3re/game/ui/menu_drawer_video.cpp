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

#include "game/framework/virtuals.h"
#include "game/framework/win32_api_idioms.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/debug_log.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "system/compiler.h"
#include "system/media.h"
#include "system/program.h"
#include "system/text_format.h"
#include "system/windowing.h"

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

void* WindowOf(const CDrawer* self) { return self->window; }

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
    const std::uint32_t result = SendPlayerText(command, answer, length, window);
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
    const std::uint32_t error = LastSystemError();
    framework::DestroyedOnUnwind(&location, [&] {
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(texts::kVerifyClientToScreenMain.c_str(),
                                                           texts::kNetdialogsFile.c_str(), kLineClientToScreen, error,
                                                           &location);
    });
    framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
    S3RE_UNREACHABLE();
}

// 0x498aa9..0x498c1c: the video window placed over the menu window.
void PlaceVideoWindow(CDrawer* self, const char* answer) {
    void* const videoWindow =
        framework::WindowOfMciAnswer(S3RE_CALL(kAtoi, msvc6::Crt_atoi)(answer));
    PixelRect client;
    InsideOfWindow(WindowOf(self), &client);
    PixelPoint point{0, 0};
    if (PointOnScreen(WindowOf(self), &point) == 0) {
        ThrowClientToScreenFailed();
    }
    PlaceWindow(videoWindow, -point.x, -point.y, kVideoWidth, kVideoHeight, kRepaint);
}

}  // namespace

// Purpose: plays a video in the menus (the intro, the campaign videos):
// releases the drawer's surfaces, hides the cursor, opens the AVI file
// through MCI in a window placed over the menu window and starts it; the
// window is notified when it ends (then StopVideo runs).
std::uint32_t __fastcall MenuDrawer_PlayVideo(CDrawer* self, void* /*edx*/, const String* file) {
    AliasString alias;
    framework::AssignThroughConstructors(&alias.text, texts::kVideoAlias.c_str(), &kAllocator);
    self->ReleaseSurfaces(kKeepGraphics);
    SendToWindow(WindowOf(self), kMessageVideoStarts, 0, 0);
    self->SetCursor(kHiddenCursor);

    char openCommand[kCommandBytes];
    char windowCommand[kCommandBytes];
    char statusCommand[kCommandBytes];
    char playCommand[kCommandBytes];
    const char* const aliasText = msvc6::detail::CStr(&alias.text);
    FormatShortText(openCommand, texts::kMciOpenAviVideo.c_str(), msvc6::detail::CStr(file), aliasText,
                            self->window);
    FormatShortText(windowCommand, texts::kMciWindowHandle.c_str(), aliasText, self->window);
    FormatShortText(statusCommand, texts::kMciStatusWindowHandle.c_str(), aliasText);
    FormatShortText(playCommand, texts::kMciPlayWindowNotify.c_str(), aliasText);

    std::uint32_t result = SendLogged(openCommand, nullptr, 0, nullptr, file);
    if (Failed(result)) {
        return result;
    }
    // The status answer goes into the open command's buffer.
    if (SendPlayerText(statusCommand, openCommand, kCommandBytes, nullptr) == 0) {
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

}  // namespace s3re::game
