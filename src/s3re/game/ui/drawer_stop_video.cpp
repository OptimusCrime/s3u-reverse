#include "game/call.h"
#include "game/ui/menus_layout.h"
#include "game/framework/app_not_active.h"
#include "game/globals.h"
#include "game/debug_log.h"
#include "game/texts.h"
#include "registration.h"
#include "system/media.h"
#include "system/text_format.h"
#include "system/windowing.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kCommandBytes = 0x100;  // the original's command buffer (esp+0x158..)
constexpr std::uint32_t kAnswerBytes = 0x80;
constexpr std::uint32_t kMessageVideoEnded = 0x804;  // to the window thread
constexpr std::uint32_t kBlock = 1;                  // SMTO_BLOCK
constexpr std::uint32_t kAbortIfHung = 2;            // SMTO_ABORTIFHUNG
constexpr std::uint32_t kSendFlags = kBlock | kAbortIfHung;
constexpr std::uint32_t kSendTimeout = 10000;  // milliseconds
constexpr std::int32_t kDefaultCursor = 0;

}  // namespace

// Ends a video shown in the menus (intro, mission videos): closes the MCI device, waits for the window thread, restores
// the drawer's surfaces and the mouse cursor.
void menus::CDrawer::StopVideo() {
    const std::string alias = texts::kVideoAlias.c_str();
    DebugLog(texts::kStopAvi);
    char command[kCommandBytes];
    char answer[kAnswerBytes];
    FormatShortText(command, texts::kMciCloseWait.c_str(), alias.c_str());
    SendPlayerText(command, answer, kAnswerBytes, window);
    DebugLog(texts::kStopAviEnd1);
    if (SendToWindowWithin(window, kMessageVideoEnded, 1, 0, kSendFlags, kSendTimeout, nullptr) == 0) {
        framework::ThrowAppNotActive();
    }
    CreateSurfaces(1);
    DebugLog(texts::kStopAviEnd2);
    SetCursor(kDefaultCursor);
    DebugLog(texts::kStopAviEnd3);
}

S3RE_METHOD(0x00498d60, menus::CDrawer::StopVideo);

}  // namespace s3re::game
