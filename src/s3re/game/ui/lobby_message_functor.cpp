#include "game/ui/lobby_message_functor.h"
#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kMessageText = 0x90159;  // raw-ok: a text id (CGraphicsData::TextAddress)
constexpr std::int32_t kAllVariants = -1;
constexpr std::uint32_t kShowFlag = 1;  // ShowMessageBox's second argument

}  // namespace

// Probably a lobby dialog button that shows a fixed message box (text 0x90159) through the menu thread.
void Lobby_ShowMessage90159(CLogonDialog* self, ui::CScreenElement* /*sender*/) {
    auto* owner = self;
    const char* text = (owner->graphics)->TextAddress(kMessageText, static_cast<std::uint32_t>(kAllVariants));
    std::string message;
    if (text != nullptr) {
        message = text;
    }
    (owner->draw_thread)->ShowMessageBox(&message, kShowFlag);
}

S3RE_FUNCTION(0x00439f40, Lobby_ShowMessage90159);

}  // namespace s3re::game
