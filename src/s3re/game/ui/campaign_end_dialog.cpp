#include "game/ui/screen_dialogs_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kCloseResult = 2;
constexpr std::int32_t kPictureStep = 8;
constexpr PixelRect kScreen{0, 0, 800, 600};

}  // namespace

// Builds the screen shown when a campaign is finished: a full-screen picture (chosen by `picture` / 8) covered by one
// invisible button that closes the dialog.
CCampaignEndDialog::CCampaignEndDialog(gfx::CGraphicsData* /*graphicsData*/, menus::CDrawThread* /*drawThread*/,
                                       std::int32_t pictureNumber)
    : CDialog(kScreen, gfx::GfxDword{}),
      picture(&kScreen, static_cast<std::uint32_t>(g_campaignEndPictures.get()[pictureNumber / kPictureStep])),
      close_button(kScreen, 0) {
    close_button.command_id = kCloseResult;
    SetCancelButton(&close_button);
    SetDefaultButton(&close_button);
    CScreenGroup::AddChild(&picture);
    CScreenGroup::AddChild(close_button.Element());
}

S3RE_METHOD(0x00476d60, CCampaignEndDialog::CCampaignEndDialog);

}  // namespace s3re::game
