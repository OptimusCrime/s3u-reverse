#include "game/ui/lobby_message_functor.h"
#include "game/ui/lobby_serial_prompt.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr PixelRect kScreen{0, 0, 800, 600};
constexpr std::uint32_t kBackground = 0x20013;
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kButtonGfx = 0x20001;
constexpr std::uint32_t kMaxLength = 32;
constexpr std::uint32_t kRememberTooltip = 0x9013d;  // raw-ok: text id
constexpr std::uint32_t kTitleFormat = 0x25;
constexpr std::uint32_t kTitleFont = 7;

// The user name of the last log-on.
const std::string* StoredLoginName() { return g_config.get().String14(); }

}  // namespace

// Builds the internet lobby's log-on dialog (name, password, "remember me", log-on and two other buttons), filled in
// from the configuration or, when asked to, from the caller's name and password.
CLogonDialog::CLogonDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread, MenuSharedData* sharedData,
                           std::uint32_t unknown, std::uint32_t fillIn, const std::string* nameText,
                           const std::string* passwordText, std::uint32_t remember)
    : CDialog(kScreen, ui::build::GuiImage(graphicsData, kBackground)),
      shared(sharedData),
      graphics(graphicsData),
      draw_thread(drawThread),
      unk_cc(static_cast<std::uint8_t>(unknown)),
      prefill(static_cast<std::uint8_t>(fillIn)),
      name(),
      password(),
      title(Place{PixelRect{220, 150, 580, 200}}, 0x900a5, kTextFlags),
      name_caption(Place{PixelRect{220, 200, 340, 224}}, 0x900a3, kTextFlags),
      password_caption(Place{PixelRect{220, 234, 340, 258}}, 0x900a4, kTextFlags),
      name_edit(PixelRect{348, 200, 472, 224}, StoredLoginName()),
      password_edit(PixelRect{348, 234, 580, 258}, &kNoCaption),
      log_on_button(Place{PixelRect{220, 270, 320, 294}}, 0x900a0, 0, kButtonGfx),
      button370(Place{PixelRect{480, 270, 580, 294}}, 0x900a1, 0, kButtonGfx),
      cancel_button(Place{PixelRect{372, 270, 472, 294}}, 0x900a2, 0, kButtonGfx),
      remember_box(Place{PixelRect{480, 200, 580, 224}}, 0x9013c, 1, kButtonGfx),
      log_on_functor(this, ui::On<&CLogonDialog::LogOn>),
      cancel_functor(this, ui::On<&CLogonDialog::OnCancel>),
      edit_functor(this, ui::On<&Lobby_ShowMessage90159>),
      poll_functor(this, ui::On<&CLogonDialog::OnPoll>) {
    for (ui::CEditControl* const edit : {&name_edit, &password_edit}) {
        edit->ascii_only = 1;
        edit->SetMaxLength(kMaxLength);
        edit->Element()->SetFlag1F(1);
    }
    password_edit.password = 1;

    // 0x4391e9: the check box; the caller's texts.
    remember_box.SetTooltipTextId(kRememberTooltip);
    remember_box.SetChecked(g_config.get().Byte24());
    if (prefill != 0) {
        name_edit.SetText(nameText);
        password_edit.SetText(passwordText);
        remember_box.SetChecked(remember);
    }
    title.SetFormat(kTitleFormat);
    title.SetFontType(kTitleFont);

    // 0x439261: the actions.
    log_on_button.click_functor = &log_on_functor;
    button370.click_functor = &log_on_functor;
    button370.timer_functor = &poll_functor;
    cancel_button.click_functor = &cancel_functor;
    name_edit.reject_functor = &edit_functor;
    password_edit.reject_functor = &edit_functor;

    // 0x43927f: the children.
    CScreenGroup::AddChild(&title);
    CScreenGroup::AddChild(&name_caption);
    CScreenGroup::AddChild(name_edit.Element());
    CScreenGroup::AddChild(&password_caption);
    CScreenGroup::AddChild(password_edit.Element());
    CScreenGroup::AddChild(button370.Element());
    CScreenGroup::AddChild(log_on_button.Element());
    CScreenGroup::AddChild(cancel_button.Element());
    CScreenGroup::AddChild(remember_box.Element());
    name_edit.Element()->SetFocus(nullptr);
    SetDefaultButton(&button370);
    SetCancelButton(&cancel_button);

    Lobby_AskSerial(this);  // 0x4393b8: a serial asked for and dropped at once
    Lobby_ForgetLogin(this, 0);
}

}  // namespace s3re::game

namespace s3re::game {
using namespace ui;

S3RE_METHOD(0x00438d70, CLogonDialog::CLogonDialog);

}  // namespace s3re::game
