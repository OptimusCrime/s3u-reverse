// The start of a menu video. Its end is StopVideo (drawer_stop_video.cpp).

#include "game/framework/win32_throwers.h"
#include "game/framework/virtuals.h"
#include "game/framework/win32_api_idioms.h"
#include "game/call.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/debug_log.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "msvc6/format.h"
#include "registration.h"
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
#include <string>

namespace s3re::game {

namespace {

using menus::CDrawer;

constexpr std::uint32_t kKeepGraphics = 1;
constexpr std::uint32_t kMessageVideoStarts = 0x804;  // to the window thread
constexpr std::int32_t kHiddenCursor = -1;
constexpr std::uint32_t kCommandBytes = 0x400;  // each formatted MCI command
constexpr std::uint32_t kAnswerBytes = 0x80;
constexpr std::uint32_t kMciErrorMask = 0xffff;  // the low word: the MCI error code
constexpr std::int32_t kVideoWidth = 640;
constexpr std::int32_t kVideoHeight = 480;
constexpr std::int32_t kRepaint = 1;
constexpr std::uint32_t kLineClientToScreen = 6626;  // netdialogs.cpp, the VERIFY

void* WindowOf(const CDrawer* self) { return self->window; }

std::uint32_t SendLogged(const char* command, char* answer, std::uint32_t length, void* window,
                         const std::string* file) {
    const std::uint32_t result = SendPlayerText(command, answer, length, window);
    DebugLog(texts::kMciResultLog, result, file->c_str());
    return result;
}

bool Failed(std::uint32_t result) { return (result & kMciErrorMask) != 0; }

// 0x498aec..0x498bc5: VERIFY(::ClientToScreen (hMainWindow, &p)) failed.
[[noreturn]] void ThrowClientToScreenFailed() {
    const std::string location;
    const std::uint32_t error = LastSystemError();
    Win32_ThrowWin32Error(texts::kVerifyClientToScreenMain.c_str(), texts::kNetdialogsFile.c_str(), kLineClientToScreen,
                          error, &location);
    S3RE_UNREACHABLE();
}

// 0x498aa9..0x498c1c: the video window placed over the menu window.
void PlaceVideoWindow(CDrawer* self, const char* answer) {
    void* const videoWindow = framework::WindowOfMciAnswer(msvc6::NumberOf(answer));
    PixelRect client;
    InsideOfWindow(WindowOf(self), &client);
    PixelPoint point{0, 0};
    if (PointOnScreen(WindowOf(self), &point) == 0) {
        ThrowClientToScreenFailed();
    }
    PlaceWindow(videoWindow, -point.x, -point.y, kVideoWidth, kVideoHeight, kRepaint);
}

}  // namespace

// Plays a video in the menus (the intro, the campaign videos): releases the drawer's surfaces, hides the cursor, opens
// the AVI file through MCI in a window placed over the menu window and starts it; the window is notified when it ends
// (then StopVideo runs).
std::uint32_t menus::CDrawer::PlayVideo(const std::string* file) {
    const std::string alias = texts::kVideoAlias.c_str();
    ReleaseSurfaces(kKeepGraphics);
    SendToWindow(WindowOf(this), kMessageVideoStarts, 0, 0);
    SetCursor(kHiddenCursor);

    char openCommand[kCommandBytes];
    char windowCommand[kCommandBytes];
    char statusCommand[kCommandBytes];
    char playCommand[kCommandBytes];
    const char* const aliasText = alias.c_str();
    FormatShortText(openCommand, texts::kMciOpenAviVideo.c_str(), file->c_str(), aliasText, window);
    FormatShortText(windowCommand, texts::kMciWindowHandle.c_str(), aliasText, window);
    FormatShortText(statusCommand, texts::kMciStatusWindowHandle.c_str(), aliasText);
    FormatShortText(playCommand, texts::kMciPlayWindowNotify.c_str(), aliasText);

    std::uint32_t result = SendLogged(openCommand, nullptr, 0, nullptr, file);
    if (Failed(result)) {
        return result;
    }
    // The status answer goes into the open command's buffer.
    if (SendPlayerText(statusCommand, openCommand, kCommandBytes, nullptr) == 0) {
        PlaceVideoWindow(this, openCommand);
    }
    char answer[kAnswerBytes];
    result = SendLogged(windowCommand, answer, kAnswerBytes, WindowOf(this), file);
    if (Failed(result)) {
        return result;
    }
    return SendLogged(playCommand, answer, kAnswerBytes, WindowOf(this), file);
}

S3RE_METHOD(0x004988d0, menus::CDrawer::PlayVideo);

}  // namespace s3re::game
