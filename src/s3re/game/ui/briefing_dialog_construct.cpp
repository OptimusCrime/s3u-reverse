#include "game/ui/screen_dialogs_layout.h"
#include "game/call.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kOkResult = 2;
constexpr std::uint32_t kBackResult = 1;
constexpr std::uint32_t kBackgroundImage = 0x20008;
constexpr std::uint32_t kOkText = 0x900d1;    // raw-ok: a text id
constexpr std::uint32_t kBackText = 0x900d2;  // raw-ok: a text id
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr PixelRect kScreen{0, 0, 800, 600};

namespace build = ui::build;

// A text view's text, scrolled to the top, transparent.
void FillView(ui::CTextView& view, const std::string* text) {
    view.SetText(text);
    view.ScrollTo(0);
    view.Element()->SetFlag1F(1);
}

}  // namespace

// Builds the mission briefing screen: the briefing text and its title in two text views over the briefing background,
// with two buttons (start and back, probably).
CBriefingDialog::CBriefingDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                 const std::string* text, const std::string* title)
    : CDialog(kScreen, build::GuiImage(graphicsData, kBackgroundImage)),
      draw_thread(drawThread),
      graphics(graphicsData),
      text_view(Place{Scaled(21, 15, 175, 72)}, 1),
      title_view(Place{Scaled(83, 83, 175, 135)}, 0),
      ok_button(Place{Scaled(170, 139, 195, 145)}, kOkText, 0, kButtonStyle),
      back_button(Place{Scaled(140, 139, 165, 145)}, kBackText, 0, kButtonStyle) {
    FillView(text_view, text);
    FillView(title_view, title);
    back_button.command_id = kBackResult;
    ok_button.command_id = kOkResult;
    CScreenGroup::AddChild(text_view.Element());
    CScreenGroup::AddChild(title_view.Element());
    CScreenGroup::AddChild(back_button.Element());
    CScreenGroup::AddChild(ok_button.Element());
    SetDefaultButton(&ok_button);
    SetCancelButton(&back_button);
}

S3RE_METHOD(0x00479de0, CBriefingDialog::CBriefingDialog);

}  // namespace s3re::game
