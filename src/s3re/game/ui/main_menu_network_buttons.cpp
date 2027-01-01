// The main menu's LAN and Internet buttons.

#include "game/strings.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kCommandLan = 7;  // PostCommand's command (the main menu's result)
constexpr std::uint32_t kCommandInternet = 8;
constexpr std::uint32_t kTextNoInternet = 0x900db;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xFFFFFFFFu;     // TextAddress's second argument
constexpr std::uint32_t kMessageBoxOk = 1;

// The text in a message box.
void ShowText(const CMainMenu* menu, std::uint32_t textId) {
    std::string message;
    if (const char* const text = menu->graphics->TextAddress(textId, kAnyRace)) {
        message = OrEmpty(text);
    }
    menu->draw_thread->ShowMessageBox(&message, kMessageBoxOk);
}

// The serial number check, then the menu's command.
std::uint32_t StartNetwork(CMainMenu* self, std::uint32_t command) {
    const std::uint32_t serial = self->CheckSerialNumber();
    if ((serial & 0xff) == 0) {
        return serial;
    }
    return self->Element()->PostCommand(command, 0);
}

bool ConfigFlag(std::uint32_t value) { return (value & 0xff) != 0; }

}  // namespace

// The main menu's LAN button: opens the network game screens when the serial number is accepted.
std::uint32_t CMainMenu::OnLanButton(ui::CScreenElement* /*sender*/) { return StartNetwork(this, kCommandLan); }

// The main menu's Internet button: as the LAN button, but only when Internet play is enabled in the configuration
// (otherwise a message).
void CMainMenu::OnInternetButton(ui::CScreenElement* /*sender*/) {
    if (!ConfigFlag(g_config.get().Byte39())) {
        ShowText(this, kTextNoInternet);
    } else {
        StartNetwork(this, kCommandInternet);
    }
}

S3RE_METHOD(0x00475e70, CMainMenu::OnLanButton);
S3RE_METHOD(0x004760b0, CMainMenu::OnInternetButton);

}  // namespace s3re::game
