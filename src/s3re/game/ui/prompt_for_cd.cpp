#include "game/framework/game_config_cd.h"
#include "game/framework/protect_cd.h"
#include "game/framework/win32_errors.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menus_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kAssertLine = 6254;
constexpr std::uint32_t kMessageButtons = 3;
constexpr std::uint32_t kMessageOk = 1;
constexpr std::int32_t kAmazonsCD = 3;
constexpr std::uint32_t kProtectCookie = 0x95;
constexpr std::uint32_t kEmbeddedCheckFailedText = 0x9015f;  // raw-ok: a text id

// The CD indices of GameConfig::PathIndexForFileKind (negative: any of a
// set).
constexpr std::int32_t kAnyMainCD = -1;  // CD 1, 2 or the mission CD
constexpr std::int32_t kAnyCDOrAmazons = -2;
constexpr std::int32_t kAnyGoldCD = -3;  // Gold Edition CD 1 or 2

// The original's local strings (frame offsets after the prologue).
std::uint32_t InsertCDText(std::int32_t which) {
    switch (which) {
    case 0:
    case 4: return 0x900b9;
    case 1:
    case 5: return 0x900ba;
    case 2: return 0x9011e;
    case 3: return 0x9015e;
    case kAnyMainCD:
    case kAnyGoldCD: return 0x900f2;
    case kAnyCDOrAmazons: return 0x9015a;
    default: {
        Win32_ThrowAssertmentFailed(texts::kNetdialogsInvalidSwitch.c_str(), texts::kNetdialogsFile.c_str(),
                                    kAssertLine);
        return 0;
    }
    }
}

bool FindCD(std::int32_t index) { return static_cast<std::uint8_t>(g_config.get().FindCDByValue(index)) != 0; }

// A message with OK and Cancel; true: cancelled.
bool Cancelled(menus::CDrawThread* self, std::uint32_t textId) {
    return ui::message::ShowTextMessage(self->graphics.get(), self, textId, kMessageButtons) != kMessageOk;
}

// The first of these CDs that is there.
bool FindAnyCD(std::initializer_list<std::int32_t> cds, std::int32_t& which) {
    for (const std::int32_t cd : cds) {
        if (FindCD(cd)) {
            which = cd;
            return true;
        }
    }
    return false;
}

// 0x4970c3..0x4975d0: looks for the CD on all drives; for "any of ..." the
// one found is put into `which`.
bool LookForCD(std::int32_t& which) {
    const GameConfig& config = g_config.get();
    switch (which) {
    case kAnyMainCD:
        return FindAnyCD({0, 1}, which) || (config.has_mission_cd != 0 && FindAnyCD({2}, which)) ||
               (config.has_amazons != 0 && FindAnyCD({kAmazonsCD}, which));
    case kAnyCDOrAmazons: return FindAnyCD({0}, which) || (config.has_amazons != 0 && FindAnyCD({kAmazonsCD}, which));
    case kAnyGoldCD: return FindAnyCD({4, 5}, which);
    default: break;
    }

    // A single CD: the file that marks it (the Amazons' CD has two names).
    std::string marker;
    std::string marker2;
    switch (which) {
    case 0: marker = texts::kMarkerCD1.c_str(); break;
    case 1: marker = texts::kMarkerCD2.c_str(); break;
    case 2: marker = texts::kMarkerMissionCD.c_str(); break;
    case kAmazonsCD:
        marker = texts::kMarkerAmazonsCD.c_str();
        marker2 = texts::kMarkerPlusCD.c_str();
        break;
    case 4: marker = texts::kMarkerGoldCD1.c_str(); break;
    case 5: marker = texts::kMarkerGoldCD2.c_str(); break;
    default: break;
    }
    std::string drive = GameConfig_FindCDDrive(marker);
    if (drive.empty() && !marker2.empty()) {
        drive = GameConfig_FindCDDrive(marker2);
    }
    g_config.get().SetCDDrive(which, drive);
    return !drive.empty();
}

}  // namespace

S3RE_METHOD(0x00497040, menus::CDrawThread::PromptForCD);

// Makes sure the CD a file kind needs is in a drive: looks for it, asks the player to insert it until it is found or
// the player cancels, runs the embedded copy protection check for the Amazons CD, and returns the CD's path (empty when
// cancelled).
std::string menus::CDrawThread::PromptForCD(std::uint32_t fileKind, std::uint32_t embeddedCheck) {
    std::int32_t which = static_cast<std::int32_t>(g_config.get().PathIndexForFileKind(fileKind));
    const std::uint32_t insertText = InsertCDText(which);
    bool found = false;
    bool cancelled = false;
    while (!found && !cancelled) {
        found = LookForCD(which);
        if (!found) {
            cancelled = Cancelled(this, insertText);
            continue;
        }
        DebugLog(texts::kCdCheck1, which, static_cast<std::uint32_t>(amazons_cd_checked));
        if (which == kAmazonsCD && amazons_cd_checked == 0 && static_cast<std::uint8_t>(embeddedCheck) != 0) {
            // The Amazons' CD is checked by ProtectCD, once.
            DebugLog(texts::kCdCheck2, which, 0);
            found = ProtectCD_RunEmbeddedCheck(g_amazonsCdMarker.c_str(), kProtectCookie) != 0;
            const std::uint32_t foundFlag = found ? 1u : 0u;
            DebugLog(texts::kCdCheck3, kAmazonsCD, static_cast<std::uint32_t>(amazons_cd_checked), foundFlag);
            if (found) {
                amazons_cd_checked = 1;
            } else {
                cancelled = Cancelled(this, kEmbeddedCheckFailedText);
            }
            DebugLog(texts::kCdCheck4, kAmazonsCD, static_cast<std::uint32_t>(amazons_cd_checked), foundFlag);
        }
    }
    for (std::uint32_t& index : g_config->cd_copies) {
        index = static_cast<std::uint32_t>(which);
    }
    return found ? g_config.get().PathString(which) : std::string();
}

}  // namespace s3re::game
