#include "game/call.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kNameText = 0x9006d;      // raw-ok: text id
constexpr std::uint32_t kPasswordText = 0x9006e;  // raw-ok: text id
constexpr std::uint32_t kRepeatText = 0x9006f;    // raw-ok: text id
constexpr std::uint32_t kOkText = 0x9006b;        // raw-ok: text id
constexpr std::uint32_t kCancelText = 0x9006c;    // raw-ok: text id
constexpr std::uint32_t kBackground = 0x2001b;
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kButtonGfx = 0x20001;
constexpr std::uint32_t kMaxLength = 32;
constexpr std::uint32_t kCancelResult = 1;

}  // namespace

// Builds the lobby's "create player" dialog: three labelled input lines (name, password and its repetition), OK (runs
// OnConfirm) and Cancel.
CCreatePlayerDialog::CCreatePlayerDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread)
    : CDialog(Scaled(50, 40, 150, 90), ui::build::GuiImage(graphicsData, kBackground)),
      owner(drawThread),
      graphics(graphicsData),
      name_edit(Scaled(87, 45, 145, 51), &kNoCaption),
      password_edit(Scaled(87, 53, 145, 59), &kNoCaption),
      repeat_edit(Scaled(87, 61, 145, 67), &kNoCaption),
      name_caption(Place{Scaled(55, 45, 85, 51)}, kNameText, kTextFlags),
      password_caption(Place{Scaled(55, 53, 85, 59)}, kPasswordText, kTextFlags),
      repeat_caption(Place{Scaled(55, 61, 85, 67)}, kRepeatText, kTextFlags),
      ok_button(Place{Scaled(120, 79, 145, 85)}, kOkText, 0, kButtonGfx),
      cancel_button(Place{Scaled(90, 79, 115, 85)}, kCancelText, 0, kButtonGfx),
      ok_functor(this, ui::On<&CCreatePlayerDialog::OnConfirm>) {
    ok_button.click_functor = &ok_functor;
    cancel_button.command_id = kCancelResult;
    password_edit.password = 1;
    repeat_edit.password = 1;
    for (ui::CEditControl* const edit : {&name_edit, &password_edit, &repeat_edit}) {
        edit->ascii_only = 1;
        edit->SetMaxLength(kMaxLength);
        edit->Element()->SetFlag1F(1);
    }

    // 0x43c336: the children.
    CScreenGroup::AddChild(name_edit.Element());
    CScreenGroup::AddChild(password_edit.Element());
    CScreenGroup::AddChild(repeat_edit.Element());
    CScreenGroup::AddChild(&name_caption);
    CScreenGroup::AddChild(&password_caption);
    CScreenGroup::AddChild(&repeat_caption);
    CScreenGroup::AddChild(ok_button.Element());
    CScreenGroup::AddChild(cancel_button.Element());
    SetDefaultButton(&ok_button);
    SetCancelButton(&cancel_button);
}

}  // namespace s3re::game

namespace s3re::game {
using namespace ui;

S3RE_METHOD(0x0043bf90, CCreatePlayerDialog::CCreatePlayerDialog);

}  // namespace s3re::game
