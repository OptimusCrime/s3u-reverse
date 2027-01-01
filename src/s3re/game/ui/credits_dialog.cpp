#include "game/ui/screen_element.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/win32_cdaudio_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_lookup.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/credits_text.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kCloseResult = 1;
constexpr std::uint32_t kBackgroundImage = 0x2001d;  // GUI group 2, frame 29
constexpr PixelRect kScreen{0, 0, 800, 600};
constexpr std::uint32_t kTrackWithGroup61 = 10;  // CD track when GFX group 61 is the second table
constexpr std::uint32_t kTrackDefault = 12;

}  // namespace

// Builds the credits screen: a full-screen background with the scrolling credits view, one invisible button over the
// whole screen that closes it, and starts the credits music on the CD audio.
CCreditsDialog::CCreditsDialog(gfx::CGraphicsData* graphics)
    : CDialog(kScreen, graphics->GuiImagePointer(kBackgroundImage)), close_button(kScreen, 0) {
    view.Init(Dialog_Surface());
    close_button.command_id = kCloseResult;
    SetDefaultButton(&close_button);
    SetCancelButton(&close_button);
    CScreenGroup::AddChild(close_button.Element());
    // 0x492556: the credits music.
    const bool group61 = (g_config.get().GfxGroup61() & 0xff) != 0;
    const std::uint32_t track = group61 ? kTrackWithGroup61 : kTrackDefault;
    g_cdAudio.Play(track, track);
}

S3RE_METHOD(0x004923d0, CCreditsDialog::CCreditsDialog);

}  // namespace s3re::game
