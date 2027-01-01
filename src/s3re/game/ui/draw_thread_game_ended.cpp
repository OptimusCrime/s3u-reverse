#include "game/ui/ui_dialog_globals.h"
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
#include "game/ui/screen_dialogs_layout.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <memory>

namespace s3re::game {

namespace {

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
    const std::string file = g_config.get().GetCDVideoDirectory(which) + video;
    const std::uint32_t code = dynamic_cast<menus::CDrawer*>(self->drawer.get())->PlayVideo(&file);
    if (static_cast<std::uint16_t>(code) == 0) {
        return;
    }
    self->OnVideoFinished();
    char text[0x800];
    msvc6::Sprintf(text, texts::kVideoErrorFormat.c_str(), self->graphics->TextAddress(kVideoErrorText, kAnyVariant),
                   code);
    const std::string message(text);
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
    if (self->PromptForCD(g_config.get().CampaignMissionCD(self->unk144), 1).empty()) {
        self->SetActualScreen(kStateMainMenu, nullptr);
        return;
    }
    if (g_gameOutcome.get() != 1) {
        self->SetActualScreen(kStateCampaign, nullptr);
        return;
    }
    const std::int32_t mission = self->unk144;
    if (mission >= 3 * kGroupSize) {
        return;
    }
    const std::int32_t next = ++self->unk144;
    if (mission < kGroupSize) {
        if (next % 2 != 0) {
            self->SetActualScreen(kStateCampaign, nullptr);
            return;
        }
        self->unk108 = next % 8 == 0 ? 0 : kVideoOriginCampaign;
        PlayCampaignVideo(self, kSettlersVideos, g_campaignVideos.get()[next / 2 - 1]);
    } else if (mission < 2 * kGroupSize) {
        self->SetActualScreen(next % 8 != 0 ? kStateCampaign : kStateCampaignEnd, nullptr);
    } else if (const char* const video = AmazonsVideo(next); video != nullptr && *video != '\0') {
        self->unk108 = next == 60 || next == 72 ? 0 : kVideoOriginCampaign;
        PlayCampaignVideo(self, kAmazonsVideos, video);
    } else {
        self->SetActualScreen(kStateCampaign, nullptr);
    }
}

}  // namespace

S3RE_METHOD(0x00496190, menus::CDrawThread::OnGameEnded);

// Chooses the menu screen after a game: the lobby logon after a lobby game, the next campaign mission (with its video),
// or the main menu.
std::uint32_t menus::CDrawThread::OnGameEnded(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                                              std::uint32_t) {
    std::string login;
    std::string password;
    std::uint8_t extra = 0;
    const auto online = static_cast<std::uint8_t>(g_config.get().GetLobbyLogin(&login, &password, &extra));
    if (online != 0) {
        SetActualScreen(kStateLogon,
                        std::make_unique<CLogonDialog>(graphics.get(), this, shared, static_cast<std::uint8_t>(0),
                                                       online, &login, &password, static_cast<std::uint32_t>(extra)));
    } else if (menuState != kStateCampaignGame) {
        SetActualScreen(kStateNotCampaign, nullptr);
    } else if (unk144 == kNoMission || unk144 == kMissionSpecialB || unk144 == kMissionSpecialA) {
        unk144 = kNoMission;
        SetActualScreen(kStateMainMenu, std::make_unique<CMainMenu>(graphics.get(), this));
    } else {
        ContinueCampaign(this);
    }
    return 1;
}

}  // namespace s3re::game
