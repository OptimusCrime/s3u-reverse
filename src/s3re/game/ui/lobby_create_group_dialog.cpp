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

constexpr std::uint32_t kNameText = 0x90024;         // raw-ok: text id
constexpr std::uint32_t kDescriptionText = 0x90025;  // raw-ok: text id
constexpr std::uint32_t kPasswordText = 0x90026;     // raw-ok: text id
constexpr std::uint32_t kOkText = 0x90021;           // raw-ok: text id
constexpr std::uint32_t kCancelText = 0x90022;       // raw-ok: text id
constexpr std::uint32_t kThirdText = 0x90023;        // raw-ok: text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kBackground = 0x2001a;
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kButtonGfx = 0x20001;
constexpr std::uint32_t kNameLength = 20;
constexpr std::uint32_t kDescriptionLength = 50;
constexpr std::uint32_t kPasswordLength = 30;
constexpr std::uint32_t kCancelResult = 1;

void LimitLength(ui::CEditControl& edit, std::uint32_t length) {
    edit.SetMaxLength(length);
    edit.Element()->SetFlag1F(1);
}

}  // namespace

// Builds the lobby's "create group" dialog: input lines for the group's name and description (and its password on the
// larger view) and three buttons: OK, Cancel and the one that switches to the larger view.
CCreateGroupDialog::CCreateGroupDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread)
    : CScreenElement(),
      CDialog(Scaled(50, 40, 150, 90), ui::build::GuiImage(graphicsData, kBackground)),
      owner(drawThread),
      graphics(graphicsData),
      name_edit(Scaled(87, 45, 145, 51), &kNoCaption),
      description_edit(Scaled(87, 53, 145, 59), &kNoCaption),
      password_edit(Scaled(87, 61, 145, 67), &kNoCaption),
      name_caption(Place{Scaled(55, 45, 85, 51)}, TextCopy(graphics->TextAddress(kNameText, kAnyVariant)).get(),
                   kTextFlags),
      description_caption(Place{Scaled(55, 53, 85, 59)},
                          TextCopy(graphics->TextAddress(kDescriptionText, kAnyVariant)).get(), kTextFlags),
      password_caption(Place{Scaled(55, 61, 85, 67)}, TextCopy(graphics->TextAddress(kPasswordText, kAnyVariant)).get(),
                       kTextFlags),
      ok_button(Place{Scaled(120, 79, 145, 85)}, kOkText, 0, kButtonGfx),
      cancel_button(Place{Scaled(90, 79, 115, 85)}, kCancelText, 0, kButtonGfx),
      third_button(Place{Scaled(55, 79, 80, 85)}, kThirdText, 0, kButtonGfx),
      ok_functor(this, ui::On<&CCreateGroupDialog::OnConfirm>),
      third_functor(this, ui::On<&CCreateGroupDialog::OnThirdButton>) {
    third_button.click_functor = &third_functor;
    ok_button.click_functor = &ok_functor;
    cancel_button.command_id = kCancelResult;
    name_edit.ascii_only = 1;
    LimitLength(name_edit, kNameLength);
    LimitLength(description_edit, kDescriptionLength);
    LimitLength(password_edit, kPasswordLength);

    // 0x43e1c7: the children (the password's edit and caption are not among
    // them, as in the original).
    CScreenGroup::AddChild(name_edit.Element());
    CScreenGroup::AddChild(description_edit.Element());
    CScreenGroup::AddChild(&name_caption);
    CScreenGroup::AddChild(&description_caption);
    CScreenGroup::AddChild(ok_button.Element());
    CScreenGroup::AddChild(cancel_button.Element());
    CScreenGroup::AddChild(third_button.Element());
    SetDefaultButton(&ok_button);
    SetCancelButton(&cancel_button);
}

}  // namespace s3re::game

namespace s3re::game {
using namespace ui;

S3RE_METHOD(0x0043d9a0, CCreateGroupDialog::CCreateGroupDialog);

}  // namespace s3re::game
