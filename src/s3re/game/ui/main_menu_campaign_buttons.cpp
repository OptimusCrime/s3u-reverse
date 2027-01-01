#include "game/call.h"
#include "msvc6/address_number.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uint32_t kCdCampaign = 3;  // PromptForCD's CD argument per button
constexpr std::uint32_t kCdMissionCd = 4;
constexpr std::uint32_t kCdAmazons = 5;
constexpr std::uint32_t kCdPromptFlag = 1;
constexpr std::uint32_t kCommandCampaign = 3;  // PostCommand's command per button (probably the dialog result)
constexpr std::uint32_t kCommandMissionCd = 4;
constexpr std::uint32_t kCommandAmazons = 5;
constexpr std::uint32_t kTextNeedsMissionCd = 0x9016e;  // raw-ok: a text id

// A button's CScreenElement (null for a null button), which the sender is
// compared with.
const ui::CScreenElement* ElementOf(const ui::WithElement<ui::CTextButton>& button) {
    return ui::ElementOrNull(&button);
}

bool SerialOk(CMainMenu* self) { return static_cast<std::uint8_t>(self->CheckSerialNumber()) != 0; }

void Post(const CMainMenu* menu, std::uint32_t command) { menu->Element()->PostCommand(command, 0); }

// Asks for the CD, checks the serial number, then goes on.
void StartWithCd(CMainMenu* self, std::uint32_t which, std::uint32_t command) {
    if (!self->draw_thread->PromptForCD(which, kCdPromptFlag).empty() && SerialOk(self)) {
        Post(self, command);
    }
}

}  // namespace

// Starts a campaign (the original, the mission CD's or the Amazons') from the main menu after the CD and serial number
// checks, or says that the mission CD is needed.
void CMainMenu::OnCampaignButton(ui::CScreenElement* sender) {
    if (sender == ElementOf(campaign_button)) {
        StartWithCd(this, kCdCampaign, kCommandCampaign);
    } else if (sender == ElementOf(mission_cd_button)) {
        if (static_cast<std::uint8_t>(g_config.get().HasMissionCD()) != 0) {
            StartWithCd(this, kCdMissionCd, kCommandMissionCd);
        } else {
            ui::message::ShowTextMessage(graphics, draw_thread, kTextNeedsMissionCd);
        }
    } else if (sender == ElementOf(amazon_campaign_button)) {
        StartWithCd(this, kCdAmazons, kCommandAmazons);
    }
}

S3RE_METHOD(0x00475a20, CMainMenu::OnCampaignButton);

}  // namespace s3re::game
