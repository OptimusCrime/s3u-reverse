// Menus::priv::CCreditsDialog::CCreditsDialog (0x004923d0;
// Dirk\netdialogs.cpp, wip/r19-part5). thiscall (graphics, mostDerived)
// ret 8. EAX = this.
//
//   most derived: vbptrs +4 = 0x65831c, +0x3c = 0x658314, the virtual base
//     CScreenElement() 0x415610 at +0x1a8 (EH state 0);
//   background = *graphics->GuiImagePointer(0x2001d) (0x5fac70; group 2,
//     frame 29), CDialog(rect {0, 0, 800, 600} (Lobby_ScaleBy4 0x44c450 of
//     {0, 0, 200, 150}), background, not most derived) 0x427850 (state 1);
//   CreditsView() 0x5a3fa0 at +0xc0 (state 2);
//   CButton(rect {0, 0, 800, 600}, toggle 0, most derived 1) 0x41a830 at
//     +0x134 (state 3): one button over the whole screen;
//   the vtables (+0 0x658310, +0x38 0x658304, the element 0x658280) and the
//     vtordisp before the element (displacement - 0x1a4);
//   CreditsView::Init(the element's surface (Dialog::Surface 0x416870))
//     0x5a3fc0; +0x178 = 1; SetDefaultButton / SetCancelButton (0x427920 /
//     0x427930) with the button; the group part's AddChild (0x416f10) with
//     the button's element (its vbptr +0x138, entry [1]; null for a null
//     button, which can't happen). The credits view is not a child.
//   Finally the CD audio plays track 10 (GameConfig::GfxGroup61 0x413be0
//     set) or track 12 (CCDAudio::Play 0x615ea0, from = to).
// Unwinding (funcinfo 0x67a2b8): the button, the view, the CDialog part and
// (most derived) the element, as the C++ compiler does for ours.

#include "game/ui/screen_dialogs_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/win32_cdaudio_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_lookup.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/credits_text.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/virtual_base.h"

#include <cstdint>

namespace s3re::game::credits {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Credits_CreditsView_Init(CreditsView* self, void*, game::framework::CSurface* surface);  // ui/credits_view.cpp
}  // namespace s3re::game::credits

namespace s3re::game {
framework::CSurface* __cdecl Dialog_Surface();  // ui/screen_element.cpp

namespace {

constexpr std::uint32_t kCloseResult = 1;
constexpr std::uint32_t kBackgroundImage = 0x2001d;  // GUI group 2, frame 29
constexpr PixelRect kScreen{0, 0, 800, 600};
constexpr std::uint32_t kTrackWithGroup61 = 10;  // CD track when GFX group 61 is the second table
constexpr std::uint32_t kTrackDefault = 12;

}  // namespace

CCreditsDialog::CCreditsDialog(gfx::CGraphicsData* graphics)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCCreditsDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCCreditsDialog))),
      CDialog(kScreen, gfx::GuiImage(graphics, kBackgroundImage)),
      close_button(kScreen, 0) {
    S3RE_PART_FUNCTION(CCreditsDialog_ConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCCreditsDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCCreditsDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCCreditsDialog_element);
    S3RE_CALL(0x005a3fc0, credits::Credits_CreditsView_Init)(&view, nullptr, S3RE_CALL(0x00416870, Dialog_Surface)());
    close_button.command_id = kCloseResult;
    SetDefaultButton(&close_button);
    SetCancelButton(&close_button);
    CScreenGroup::AddChild(close_button.Element());
    // 0x492556: the credits music.
    const bool group61 = (g_config.get().GfxGroup61() & 0xff) != 0;
    const std::uint32_t track = group61 ? kTrackWithGroup61 : kTrackDefault;
    g_cdAudio.get().Play(track, track);
}

S3RE_CONSTRUCT_PART(CCreditsDialog, CCreditsDialog_ConstructPart, gfx::CGraphicsData* graphics,
                    std::uint32_t mostDerived);

// Purpose: Builds the credits screen: a full-screen background with the
// scrolling credits view, one invisible button over the whole screen that
// closes it, and starts the credits music on the CD audio.
s3re::game::CCreditsDialog* __fastcall CCreditsDialog_Construct(CCreditsDialog* dialog, void*, gfx::CGraphicsData* graphics,
                                                   std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CCreditsDialog_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphics, mostDerived);
    });
}

S3RE_HOOK(0x004923d0, CCreditsDialog_Construct, decltype(&CCreditsDialog_Construct), Original_CCreditsDialog_Construct,
          CCreditsDialog_Construct);

}  // namespace s3re::game
