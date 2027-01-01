// The load game dialog's two tabs.

#include "game/call.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using Member0 = void (*)(std::uintptr_t);

using Member1 = void (*)(std::uintptr_t, std::uint32_t argument);

}  // namespace

// Fills the load game dialog's list with the campaigns or the savegames, whichever tab is active.
void CLoadGameDialog::FillList() {
    if (campaign_tab != 0) {
        FillCampaignList();
    } else {
        FillSaveGameList();
    }
}

S3RE_METHOD(0x0047a7b0, CLoadGameDialog::FillList);

// Switches the load game dialog between its "Saved Games" and "Campaigns" tabs when one of the tab buttons is pressed.
void CLoadGameDialog::OnTabButton(ui::CScreenElement* sender) {
    auto* dialog = this;
    CButton* const button = dynamic_cast<CButton*>(sender);
    if (button->IsChecked() == 0) {
        return;
    }
    dialog->campaign_tab = sender == dialog->campaigns_button.Element() ? 1 : 0;
    dialog->saved_games_button.SetChecked(dialog->campaign_tab == 0 ? 1 : 0);
    dialog->campaigns_button.SetChecked(dialog->campaign_tab);
    FillList();
}

S3RE_METHOD(0x0047a7d0, CLoadGameDialog::OnTabButton);

}  // namespace s3re::game
