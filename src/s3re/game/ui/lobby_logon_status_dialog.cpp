#include "game/call.h"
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

constexpr std::uint32_t kBackground = 0x20010;
constexpr std::uint32_t kStatusText = 0x9005f;  // raw-ok: text id
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kCancelText = 0x90060;  // raw-ok: text id
constexpr std::uint32_t kButtonGfx = 0x20001;
constexpr std::uint32_t kTextFormat = 0x10;
constexpr std::uint32_t kConnectingText = 0x90061;  // raw-ok: text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kStateStart = 0;
constexpr std::uint32_t kStateConnecting = 1;

std::uint32_t Now() { return Milliseconds(); }

}  // namespace

// Builds the dialog shown while the game logs on to the internet lobby (a status text and Cancel) and starts the
// connection with the player's name.
CLogonStatusDialog::CLogonStatusDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                       MenuSharedData* sharedData, const std::string* nameText,
                                       const std::string* passwordText, std::uint32_t newPlayer,
                                       std::uint32_t rememberLogin)
    : CDialog(Scaled(50, 40, 150, 90), ui::build::GuiImage(graphicsData, kBackground)),
      shared(sharedData),
      graphics(graphicsData),
      draw_thread(drawThread),
      state(kStateStart),
      state_time(Now()),
      new_player(static_cast<std::uint8_t>(newPlayer)),
      remember(static_cast<std::uint8_t>(rememberLogin)),
      name(*nameText),
      password(*passwordText),
      status_text(Place{Scaled(55, 45, 145, 75)}, kStatusText, kTextFlags),
      cancel_button(Place{Scaled(120, 79, 145, 85)}, kCancelText, 0, kButtonGfx),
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
        state_time = Now();
    });
    SetLabel(status_text, graphics->TextAddress(kConnectingText, kAnyVariant));
}

}  // namespace s3re::game

namespace s3re::game {
using namespace ui;

S3RE_METHOD(0x0043a5a0, CLogonStatusDialog::CLogonStatusDialog);

}  // namespace s3re::game
