#include "game/framework/critical_section.h"
#include "game/ui/inline_message_kit.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "system/program.h"
#include "system/threads.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr std::uint32_t kNoGame = 0xffffffffu;
constexpr std::uint32_t kTextBusy = 0x900b3;  // raw-ok: a text id

}  // namespace

S3RE_METHOD(0x0047ecc0, CConnectionDialog::OnGameSelected);

// A game was clicked in the connection dialog's list of network games: remembers it as the game to join (or none) in
// the shared menu data and wakes the network thread; while the network side is busy only a message is shown.
std::uint32_t CConnectionDialog::OnGameSelected(ui::CScreenElement*, std::uint32_t index) {
    if (shared->busy != 0) {
        ui::message::ShowTextMessage(graphics, draw_thread, kTextBusy);
        return 0;
    }
    const GameLock locked(shared->GetLock());
    if (index != kNoGame) {
        shared->session = sessions.ValueAt(static_cast<std::int32_t>(index));
        shared->requested_state = static_cast<std::int32_t>(MenuNetState::kSessionSelected);
    } else if (shared->requested_state == static_cast<std::int32_t>(MenuNetState::kSessionSelected)) {
        shared->requested_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
    }
    shared->net_to_event->Pulse();
    return 0;
}

}  // namespace s3re::game
