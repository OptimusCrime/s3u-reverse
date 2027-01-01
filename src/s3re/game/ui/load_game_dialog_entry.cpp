#include "game/call.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::int32_t kNoEntry = -1;
constexpr std::int32_t kCampaignsPerCD = 24;
constexpr std::uint32_t kFirstCampaignCD = 3;
constexpr std::uint32_t kSaveGameCD = 7;
constexpr std::uint32_t kStartCampaign = 3;           // the element command: start the campaign (number)
constexpr std::uint32_t kGameLoaded = 10;             // the element command: the savegame is loaded
constexpr std::uint32_t kCannotOpenText = 0x90157;    // raw-ok: a text id ("The saved game could not be opened...")
constexpr std::uint32_t kWrongVersionText = 0x90158;  // raw-ok: a text id (the second error)

// The CD of a campaign mission (0: none).
std::uint32_t CampaignCD(std::int32_t mission) {
    for (std::uint32_t i = 0; i < 3; ++i) {
        if (mission < kCampaignsPerCD * static_cast<std::int32_t>(i + 1)) {
            return kFirstCampaignCD + i;
        }
    }
    return 0;
}

}  // namespace

S3RE_METHOD(0x0047a860, CLoadGameDialog::OnEntryChosen);

// Starts the chosen campaign mission or loads the chosen saved game, once its CD is there.
std::uint32_t CLoadGameDialog::OnEntryChosen(ui::CScreenElement*, std::int32_t index) {
    if (index == kNoEntry || static_cast<std::uint8_t>(g_gameSettings.get().FirstSetupHasParty()) != 0) {
        return 0;
    }
    if (campaign_tab != 0) {
        const std::int32_t mission = indices.At(index);
        const std::uint32_t cd = CampaignCD(mission);
        if (cd != 0 && !draw_thread->PromptForCD(cd, 1).empty()) {
            Element()->PostCommand(kStartCampaign, mission);
        }
        return 0;
    }
    if (draw_thread->PromptForCD(kSaveGameCD, 1).empty()) {
        return 0;
    }
    const std::string path = g_gameFolder.get() + texts::kSaveFolderPrefix.c_str() + names.At(index);
    switch (g_gameSettings.get().LoadSaveGame(&path, 0)) {
    case 0: Element()->PostCommand(kGameLoaded, 0); break;
    case 1: ui::message::ShowTextMessage(graphics, draw_thread, kCannotOpenText); break;
    case 2: ui::message::ShowTextMessage(graphics, draw_thread, kWrongVersionText); break;
    default: break;
    }
    return 0;
}

}  // namespace s3re::game
