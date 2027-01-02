#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "registration.h"
#include "msvc6/virtual_class.h"
#include "system/clock.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

constexpr int kBackground = 0x20010;
constexpr int kStatusText = 0x9005f;  // raw-ok: text id
constexpr std::uint32_t kTextFlags = 0x24;
constexpr int kCancelText = 0x90060;  // raw-ok: text id
constexpr int kButtonGfx = 0x20001;
constexpr int kTextFormat = 0x10;
constexpr int kConnectingText = 0x90061;  // raw-ok: text id
constexpr int kStateStart = 0;
constexpr int kStateConnecting = 1;

}  // namespace

// Builds the dialog shown while the game logs on to the internet lobby (a status text and Cancel) and starts the
// connection with the player's name.
CLogonStatusDialog::CLogonStatusDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                       MenuSharedData* sharedData, const std::string& nameText,
                                       const std::string& passwordText, int newPlayer, int rememberLogin)
    : CDialog(Scaled(50, 40, 150, 90), graphicsData->GuiImagePointer(kBackground)),
      shared(sharedData),
      graphics(graphicsData),
      draw_thread(drawThread),
      state(kStateStart),
      state_time(Milliseconds()),
      new_player(static_cast<std::uint8_t>(newPlayer)),
      remember(static_cast<std::uint8_t>(rememberLogin)),
      name(nameText),
      password(passwordText),
      status_text(Scaled(55, 45, 145, 75), kStatusText, kTextFlags),
      cancel_button(Scaled(120, 79, 145, 85), kCancelText, 0, kButtonGfx),
      poll_functor(this, ui::On<&CLogonStatusDialog::OnPoll>),
      cancel_functor(this, ui::On<&CLogonStatusDialog::OnCancel>) {
    cancel_button.click_functor = &cancel_functor;
    cancel_button.timer_functor = &poll_functor;
    status_text.SetFormat(kTextFormat);
    CScreenGroup::AddChild(&status_text);
    CScreenGroup::AddChild(cancel_button.Element());

    // 0x43a828: the log-on name, the connection, state 1 with its time.
    WithSharedLock(shared, [this] {
        shared->player_name = name;
        shared->ConnectToLobby();
        state = kStateConnecting;
        state_time = Milliseconds();
    });
    status_text.SetText(graphics->Text(kConnectingText));
}

}  // namespace s3re::game

namespace s3re::game {
using namespace ui;

S3RE_METHOD(0x0043a5a0, CLogonStatusDialog::CLogonStatusDialog);

}  // namespace s3re::game
