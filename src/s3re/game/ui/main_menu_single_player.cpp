#include "game/call.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uint32_t kCommandSinglePlayer = 6;  // probably the dialog result "single player"

}  // namespace

// Opens the single player menu from the main menu once the serial number has been checked.
std::uint32_t CMainMenu::OnSinglePlayerButton(ui::CScreenElement* /*sender*/) {
    const std::uint32_t serial = CheckSerialNumber();
    if (static_cast<std::uint8_t>(serial) == 0) {
        return serial;
    }
    return Element()->PostCommand(kCommandSinglePlayer, 0);
}

S3RE_METHOD(0x00475e40, CMainMenu::OnSinglePlayerButton);

}  // namespace s3re::game
