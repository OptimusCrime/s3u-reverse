// Menus::CDrawThread::PromptForCD (0x00497040; Dirk\netdialogs.cpp,
// r20-part4). thiscall (String* result, fileKind, embeddedCheck) ret 0xc;
// EAX = result.
//
//   two unused local strings A, B (_Tidy 0x402170; EH states 1, 2);
//   which = GameConfig::PathIndexForFileKind(fileKind) 0x414050; the
//     insert-CD text by it: 0, 4: 0x900b9; 1, 5: 0x900ba; 2: 0x9011e; 3:
//     0x9015e; -1, -3: 0x900f2; -2: 0x9015a; others: the framework's assert
//     (Win32::ThrowAssertmentFailed 0x6119b0, "Invalid switch", line 6254),
//     text 0;
//   until found or cancelled:
//     three strings C1, C2, C3 (string_empty 0x523540; states 3..5);
//     which -1: FindCDByValue 0x4131b0 (0), (1), with g_config.has_mission_cd (2),
//       then with g_config +0x158 (3); -2: (0), then (3) as before; -3: (4),
//       (5) (which becomes the CD found); others: the CD's marker file
//       (assign_cstr_or_empty 0x413d70: S3CD1.DAT, S3CD2.DAT, S3MCD1.DAT,
//       S3QOTA1.DAT (and S3PLUS1.DAT into C2), S3GOLD1.DAT, S3GOLD2.DAT) into
//       C1, C3 = FindCDDrive 0x4137e0 (C1) (temporary, state 6), when C3 ==
//       "" (0x444710) and C2 != "" (0x413ad0) C3 = FindCDDrive(C2) (state
//       7), GameConfig::SetCDDrive 0x412830 (which, C3), found = C3 != "";
//     C3, C2, C1 destroyed (~string 0x401b60);
//     not found: the text (CGraphicsData::TextAddress 0x5faaa0 on +0xf4,
//       variant -1) as a string D (string_default 0x407880, string_cstr
//       0x407a50, string_substr 0x4078a0, assign 0x401d60; states 8..10),
//       ShowMessageBox 0x496d50 (D, 3) (11), cancelled unless it returns 1,
//       D erased (erase 0x407b10, 12) and _Tidy(true);
//     found: DebugLog "CHECK.1" (which, +0x148); for CD 3 while +0x148 is
//       clear and embeddedCheck is set: DebugLog "CHECK.2" (3, 0),
//       found = ProtectCD_RunEmbeddedCheck 0x5b2f70 (g_amazonsCdMarker's
//       text, 0x95) != 0, DebugLog "CHECK.3" (3, +0x148, found); found: +0x148
//       = 1; not: the message 0x9015f the same way (states 13..17), cancelled
//       unless it returns 1; DebugLog "CHECK.4" (3, +0x148, found);
//   g_config.cd_copies[0..4] = which; found: result = string_substr(
//     GameConfig::PathString 0x412b00 (which)) (state 18), the path and B
//     erased and freed (19, 20); not found: result = string_from_cstr
//     0x401a10 ("", -1) and ~B (state 1); then ~A.
// The CD check itself (FindCDByValue, FindCDDrive, ProtectCD) is called
// exactly as the original does; nothing is skipped.
// The result's is observable to the caller (it is copied with the
// string), known difference.
// Unwinding (funcinfo 0x67ab48, 21 states): state 0 destroys the result
// when its flag is set; the others the local strings (~string 0x401b60 or
// _Tidy_free 0x401d20) as the map gives them. Ours the same in a __finally.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menus_layout.h"
#include "registration.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/string.cpp
// msvc6/string_search.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here.
// framework/game_config.cpp
// framework/game_config_cd.cpp
msvc6::String GameConfig_FindCDDrive(const msvc6::String& file);
// framework/game_config_fields.cpp
// framework/protect_cd.cpp
std::int32_t ProtectCD_RunEmbeddedCheck(const char* marker, std::uint32_t key);
// framework/win32_errors.cpp
void Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
// graphics/graphics_helpers.cpp
// logic/draw_data.cpp
// ui/menu_thread_members.cpp

namespace {

using msvc6::String;

constexpr std::uint32_t kAssertLine = 6254;
constexpr std::uint32_t kMessageButtons = 3;
constexpr std::uint32_t kMessageOk = 1;
constexpr std::int32_t kAmazonsCD = 3;
constexpr std::uint32_t kProtectCookie = 0x95;
constexpr std::uint32_t kEmbeddedCheckFailedText = 0x9015f;  // raw-ok: a text id

// The CD indices of GameConfig::PathIndexForFileKind (negative: any of a
// set).
constexpr std::int32_t kAnyMainCD = -1;     // CD 1, 2 or the mission CD
constexpr std::int32_t kAnyCDOrAmazons = -2;
constexpr std::int32_t kAnyGoldCD = -3;     // Gold Edition CD 1 or 2

// The original's local strings (frame offsets after the prologue).
std::uint32_t InsertCDText(std::int32_t which) {
    switch (which) {
        case 0:
        case 4:
            return 0x900b9;
        case 1:
        case 5:
            return 0x900ba;
        case 2:
            return 0x9011e;
        case 3:
            return 0x9015e;
        case kAnyMainCD:
        case kAnyGoldCD:
            return 0x900f2;
        case kAnyCDOrAmazons:
            return 0x9015a;
        default: {
            Win32_ThrowAssertmentFailed(texts::kNetdialogsInvalidSwitch.c_str(),
                                        texts::kNetdialogsFile.c_str(), kAssertLine);
            return 0;
        }
    }
}

bool FindCD(std::int32_t index) {
    return static_cast<std::uint8_t>(
               g_config.get().FindCDByValue(index)) != 0;
}

// A message with OK and Cancel; true: cancelled.
bool Cancelled(menus::CDrawThread* self, std::uint32_t textId) {
    return ui::message::ShowTextMessage(self->graphics, self, textId, kMessageButtons) != kMessageOk;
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
    case kAnyCDOrAmazons:
        return FindAnyCD({0}, which) || (config.has_amazons != 0 && FindAnyCD({kAmazonsCD}, which));
    case kAnyGoldCD:
        return FindAnyCD({4, 5}, which);
    default:
        break;
    }

    // A single CD: the file that marks it (the Amazons' CD has two names).
    String marker;
    String marker2;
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
    String drive = GameConfig_FindCDDrive(marker);
    if (drive.len == 0 && marker2.len != 0) {
        drive = GameConfig_FindCDDrive(marker2);
    }
    g_config.get().SetCDDrive(which, drive);
    return drive.len != 0;
}

}  // namespace

S3RE_METHOD(0x00497040, menus::CDrawThread::PromptForCD);

// Purpose: Makes sure the CD a file kind needs is in a drive: looks for
// it, asks the player to insert it until it is found or the player cancels,
// runs the embedded copy protection check for the Amazons CD, and returns
// the CD's path (empty when cancelled).
String menus::CDrawThread::PromptForCD(std::uint32_t fileKind, std::uint32_t embeddedCheck) {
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
        DebugLog(texts::kCdCheck1, which, static_cast<std::uint32_t>(unk148));
        if (which == kAmazonsCD && unk148 == 0 && static_cast<std::uint8_t>(embeddedCheck) != 0) {
            // The Amazons' CD is checked by ProtectCD, once.
            DebugLog(texts::kCdCheck2, which, 0);
            found = ProtectCD_RunEmbeddedCheck(g_amazonsCdMarker.get().CStr(), kProtectCookie) != 0;
            const std::uint32_t foundFlag = found ? 1u : 0u;
            DebugLog(texts::kCdCheck3, kAmazonsCD, static_cast<std::uint32_t>(unk148), foundFlag);
            if (found) {
                unk148 = 1;
            } else {
                cancelled = Cancelled(this, kEmbeddedCheckFailedText);
            }
            DebugLog(texts::kCdCheck4, kAmazonsCD, static_cast<std::uint32_t>(unk148), foundFlag);
        }
    }
    for (std::uint32_t& index : g_config->cd_copies) {
        index = static_cast<std::uint32_t>(which);
    }
    return found ? g_config.get().PathString(which) : String();
}

}  // namespace s3re::game
