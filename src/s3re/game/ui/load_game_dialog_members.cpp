// Members of the load game dialog (Dirk\netdialogs.cpp; wip/netdialogs-r16).
// thiscall.
//
// Menus::priv::CLoadGameDialog::FillList (0x0047a7b0): fills the list for
//   the active tab: the campaign tab (+0x11c set) jumps to FillCampaignList
//   0x47ad90, otherwise to FillSaveGameList 0x47b1d0 (both thiscall without
//   arguments). No result: the constructor (0x47a790) and OnTabButton call it.
// Menus::priv::CLoadGameDialog::OnTabButton (0x0047a7d0, netdialogs-r17):
//   (sender) ret 4, the CDefaultFunctor of the two tab buttons. Only for a
//   sender that is a CButton (dynamic_cast from CScreenElement) and is
//   checked (CButton::IsChecked 0x41a9a0): +0x11c = (sender is the
//   Campaigns button +0x848, compared as its CScreenElement virtual base),
//   the Saved Games button +0x7b4 gets SetChecked(!campaign), the
//   Campaigns button SetChecked(campaign) (0x41aa20), then FillList.
//   No result: the buttons' click functor calls it (CButton::Click writes
//   EAX before it reads it, 0x41a9e5). The original builds the first
//   SetChecked argument with `sete dl`, the rest of EDX left over from
//   IsChecked; SetChecked reads only the low byte (a bool).

#include "game/ui/load_game_dialog_methods.h"
#include "game/call.h"
#include "msvc6/dynamic_cast.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/vtables.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_rtti.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/load_game_dialog_members.cpp
void __fastcall CLoadGameDialog_FillList(CLoadGameDialog* self, void*);
// ui/ui_dialog_setters.cpp
std::uint8_t __fastcall CButton_IsChecked(CButton* self, void*);

namespace {

using Member0 = void(__fastcall*)(std::uintptr_t self, void* edx);

S3RE_CODE_CONSTANT std::uintptr_t kFillCampaignList = S3RE_CODE(0x0047ad90, CLoadGameDialog_FillCampaignList);  // CLoadGameDialog::FillCampaignList
S3RE_CODE_CONSTANT std::uintptr_t kFillSaveGameList = S3RE_CODE(0x0047b1d0, CLoadGameDialog_FillSaveGameList);  // CLoadGameDialog::FillSaveGameList
constexpr std::uintptr_t kFillList = 0x0047a7b0;          // CLoadGameDialog::FillList (ours)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;       // __RTDynamicCast (CRT, cdecl)
constexpr std::uintptr_t kButtonIsChecked = 0x0041a9a0;   // CButton::IsChecked (ours)
constexpr std::uintptr_t kButtonSetChecked = 0x0041aa20;  // CButton::SetChecked (ours)

using Member1 = void(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t argument);

}  // namespace

// Purpose: Fills the load game dialog's list with the campaigns or the
// savegames, whichever tab is active.
void __fastcall CLoadGameDialog_FillList(CLoadGameDialog* self, void*) {
    if (self->campaign_tab != 0) {
        self->FillCampaignList();
    } else {
        self->FillSaveGameList();
    }
}

S3RE_HOOK(0x0047a7b0, CLoadGameDialog_FillList, decltype(&CLoadGameDialog_FillList), Original_CLoadGameDialog_FillList, CLoadGameDialog_FillList);

// Purpose: Switches the load game dialog between its "Saved Games" and
// "Campaigns" tabs when one of the tab buttons is pressed.
void __fastcall CLoadGameDialog_OnTabButton(CLoadGameDialog* self, void*, ui::CScreenElement* sender) {
    auto* dialog = self;
    CButton* const button = msvc6::DynamicCast<CButton>(sender, type_descriptor::kCScreenElement, type_descriptor::kCButton);
    if (button->IsChecked() == 0) {
        return;
    }
    dialog->campaign_tab = sender == dialog->campaigns_button.Element() ? 1 : 0;
    dialog->saved_games_button.SetChecked(dialog->campaign_tab == 0 ? 1 : 0);
    dialog->campaigns_button.SetChecked(dialog->campaign_tab);
    self->FillList();
}

S3RE_HOOK(0x0047a7d0, CLoadGameDialog_OnTabButton, decltype(&CLoadGameDialog_OnTabButton), Original_CLoadGameDialog_OnTabButton,
          CLoadGameDialog_OnTabButton);

}  // namespace s3re::game
