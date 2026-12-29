// Menus::CDrawThread::OnGameEnded (0x00496190; Dirk\netdialogs.cpp,
// r20-part4). Slot 27, thiscall with five unused arguments, ret 0x14; AL =
// 1 (the rest of EAX is left over from the last call; ours 0).
//
//   three strings: login (+0x60), password (+0x50), video (+0x24) (EH
//   states 0, 2); GameConfig::GetLobbyLogin 0x4125c0 (&login, &password,
//   &extra):
//   - set (online play): SetActualScreen 0x494550 (6, new CLogonDialog 0x438d70
//     (0x5b4 bytes; resources +0xf4, this, +0xf0, 0, the flag as a dword,
//     &login, &password, extra, 1), null when operator new fails; state 3);
//   - otherwise unless the menu state (+0x104) is 15 (a campaign game):
//     SetActualScreen(0x12, 0);
//   - the mission (+0x144) -1, 0x61 or 0x62: it becomes -1,
//     SetActualScreen(0, new CMainMenu 0x474010 (0x98c bytes; resources,
//     this, 1); state 4);
//   - else PromptForCD 0x497040 (GameConfig::CampaignMissionCD 0x413bf0
//     (mission), 1) into a temporary (states 5, 6); an empty path:
//     SetActualScreen(0, 0); a game not won (g_gameOutcome != 1):
//     SetActualScreen(0x10, 0); then by the mission m:
//     m < 24: m + 1; odd: SetActualScreen(0x10, 0); even: the video
//       g_campaignVideos[m / 2 - 1] (or "") into `video` (state 7), +0x108
//       = 0 when m % 8 == 0 else 16, then PlayCampaignVideo (below; GetCD-
//       VideoDirectory 1, states 8..16);
//     24 <= m < 48: m + 1; SetActualScreen(m % 8 ? 0x10 : 0x16, 0) (0x16:
//       the campaign end);
//     48 <= m < 72: m + 1; at m 51, 56, 60 and then 63, 68, 72 the video
//       g_amazonsCampaignVideos[1..6] (or "") into `video` (states 17..22);
//       `video` empty: SetActualScreen(0x10, 0); else +0x108 = 0 at m 60 and
//       72, otherwise 16, and PlayCampaignVideo (directory 3, states
//       23..31);
//     m >= 72: nothing.
//   PlayCampaignVideo: menu state 10, Dialog::Shutdown 0x416760 on the
//     screen's element (vbptr +0x58), the file = GameConfig::GetCD-
//     VideoDirectory 0x412c30 + video (string_concat_string 0x4077f0),
//     CDrawer::PlayVideo 0x4988d0 on dynamic_cast<CDrawer*>(+0x44)
//     (__RTDynamicCast 0x61f9f0); its error code (a word) non-zero:
//     OnVideoFinished 0x497c40, sprintf(text 0x900da, "%s (Error code %i)")
//     as a string, ShowMessageBox 0x496d50 (text, 1);
//   the three strings erased and freed (states 32..34).
// The original tests the constant "" 0x7a7868 for null (never) before two
// comparisons; ours leaves that out.

#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/new_screen.h"
#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/ui/menus_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/string.h"
#include "game/ui/screen_dialogs_layout.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::game::ui {
// Our replacements called here.
// ui/lobby_logon_dialog.cpp
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/crt_format.cpp
std::int32_t Crt_sprintf(char* buffer, const char* format, ...);
// msvc6/crt_heap.cpp
std::uint32_t Crt_OperatorDelete(void* block);
void* Crt_OperatorNew(std::uint32_t size);
// msvc6/string.cpp
String* String_ConcatString(String* self, const String* left, const String* right);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here.
// framework/game_config.cpp
// framework/game_config_cd.cpp
// framework/game_config_lobby.cpp
// graphics/graphics_helpers.cpp
// ui/main_menu_construct.cpp
// ui/menu_drawer_video.cpp
// ui/menu_thread_members.cpp
// ui/menu_thread_screens.cpp
// ui/prompt_for_cd.cpp
// ui/ui_dialog_globals.cpp
std::uint32_t Dialog_Shutdown(ui::CScreenElement* element);

namespace {

using msvc6::String;

constexpr std::uint32_t kStateLogon = 6;
constexpr std::uint32_t kStateMainMenu = 0;
constexpr std::uint32_t kStateCampaign = 0x10;
constexpr std::uint32_t kStateNotCampaign = 0x12;
constexpr std::uint32_t kStateCampaignEnd = 0x16;
constexpr std::uint32_t kStateVideo = 10;
constexpr std::uint32_t kStateCampaignGame = 15;
constexpr std::uint32_t kVideoOriginCampaign = 16;
constexpr std::int32_t kNoMission = -1;
constexpr std::int32_t kMissionSpecialA = 0x61;
constexpr std::int32_t kMissionSpecialB = 0x62;
constexpr std::int32_t kGroupSize = 24;
constexpr std::uint32_t kVideoErrorText = 0x900da;  // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kSettlersVideos = 1;  // GetCDVideoDirectory's argument
constexpr std::uint32_t kAmazonsVideos = 3;

// Plays a video of the campaigns in state 10; an error code is shown in a
// message box.
void PlayCampaignVideo(menus::CDrawThread* self, std::uint32_t which, const char* video) {
    self->menuState = kStateVideo;
    Dialog_Shutdown(self->Element());
    const String file = g_config.get().GetCDVideoDirectory(which) + video;
    const std::uint32_t code = dynamic_cast<menus::CDrawer*>(self->drawer)->PlayVideo(&file);
    if (static_cast<std::uint16_t>(code) == 0) {
        return;
    }
    self->OnVideoFinished();
    char text[0x800];
    msvc6::Sprintf(text, texts::kVideoErrorFormat.c_str(), self->graphics->TextAddress(kVideoErrorText, kAnyVariant),
                   code);
    const String message(text);
    self->ShowMessageBox(&message, 1);
}

// The Amazons' campaign video before a mission (none: null).
const char* AmazonsVideo(std::int32_t mission) {
    switch (mission) {
    case 51: return g_amazonsCampaignVideos.get()[1];
    case 56: return g_amazonsCampaignVideos.get()[2];
    case 60: return g_amazonsCampaignVideos.get()[3];
    case 63: return g_amazonsCampaignVideos.get()[4];
    case 68: return g_amazonsCampaignVideos.get()[5];
    case 72: return g_amazonsCampaignVideos.get()[6];
    default: return nullptr;
    }
}

// After a campaign mission: the same one again when it was lost, else the
// next one, with the campaign's video when one belongs there.
void ContinueCampaign(menus::CDrawThread* self) {
    if (self->PromptForCD(g_config.get().CampaignMissionCD(self->unk144), 1).len == 0) {
        self->SetActualScreen(kStateMainMenu, 0);
        return;
    }
    if (g_gameOutcome.get() != 1) {
        self->SetActualScreen(kStateCampaign, 0);
        return;
    }
    const std::int32_t mission = self->unk144;
    if (mission >= 3 * kGroupSize) {
        return;
    }
    const std::int32_t next = ++self->unk144;
    if (mission < kGroupSize) {
        if (next % 2 != 0) {
            self->SetActualScreen(kStateCampaign, 0);
            return;
        }
        self->unk108 = next % 8 == 0 ? 0 : kVideoOriginCampaign;
        PlayCampaignVideo(self, kSettlersVideos, g_campaignVideos.get()[next / 2 - 1]);
    } else if (mission < 2 * kGroupSize) {
        self->SetActualScreen(next % 8 != 0 ? kStateCampaign : kStateCampaignEnd, 0);
    } else if (const char* const video = AmazonsVideo(next); video != nullptr && *video != '\0') {
        self->unk108 = next == 60 || next == 72 ? 0 : kVideoOriginCampaign;
        PlayCampaignVideo(self, kAmazonsVideos, video);
    } else {
        self->SetActualScreen(kStateCampaign, 0);
    }
}

}  // namespace

S3RE_METHOD(0x00496190, menus::CDrawThread::OnGameEnded);

// Purpose: Chooses the menu screen after a game: the lobby logon after a
// lobby game, the next campaign mission (with its video), or the main menu.
std::uint32_t menus::CDrawThread::OnGameEnded(std::uint32_t, std::uint32_t,
                                                 std::uint32_t, std::uint32_t, std::uint32_t) {
    String login;
    String password;
    std::uint8_t extra = 0;
    const auto online = static_cast<std::uint8_t>(g_config.get().GetLobbyLogin(&login, &password, &extra));
    if (online != 0) {
        auto* const dialog = new CLogonDialog(graphics, this, shared, static_cast<std::uint8_t>(0), online, &login, &password, static_cast<std::uint32_t>(extra));
        SetActualScreen(kStateLogon, dialog);
    } else if (menuState != kStateCampaignGame) {
        SetActualScreen(kStateNotCampaign, 0);
    } else if (unk144 == kNoMission || unk144 == kMissionSpecialB || unk144 == kMissionSpecialA) {
        unk144 = kNoMission;
        SetActualScreen(kStateMainMenu, new CMainMenu(graphics, this));
    } else {
        ContinueCampaign(this);
    }
    return 1;
}

}  // namespace s3re::game
