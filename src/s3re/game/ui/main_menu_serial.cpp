// The main menu's serial number check.

#include "game/strings.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kTextPrompt = 0x90004;   // raw-ok: a text id ("Please enter your ... serial number")
constexpr std::uint32_t kTextInvalid = 0x90017;  // raw-ok: a text id
constexpr std::uint32_t kAnyRace = 0xFFFFFFFFu;  // TextAddress's second argument
constexpr std::uint32_t kSerialLength = 15;      // the input box's maximum length
constexpr std::uint32_t kBoxOk = 1;
constexpr std::uint32_t kMessageBoxOk = 1;

game::GameConfig* Config() { return &g_config.get(); }

std::string TextOf(const CMainMenu* menu, std::uint32_t id) {
    return OrEmpty(menu->graphics->TextAddress(id, kAnyRace));
}

bool Valid(const std::string* serial) { return static_cast<std::uint8_t>(Config()->IsValidSerial(serial)) != 0; }

// The loop: asks until a valid serial number is entered (true) or the
// box is cancelled (false; an empty serial number is stored).
bool AskForSerial(const CMainMenu* menu, std::string* serial) {
    for (;;) {
        const std::string prompt = TextOf(menu, kTextPrompt);
        const bool ok = (menu->draw_thread)->ShowMessageBox3(&prompt, serial, kSerialLength) == kBoxOk;
        if (!ok) {
            const std::string empty;
            Config()->SetSerial(&empty);
            return false;
        }
        if (Valid(serial)) {
            Config()->SetSerial(serial);
            return true;
        }
        const std::string message = TextOf(menu, kTextInvalid);
        (menu->draw_thread)->ShowMessageBox(&message, kMessageBoxOk);
    }
}

bool CheckSerial(const CMainMenu* menu, std::string* serial) {
    *serial = Config()->SerialNumber();
    if (!serial->empty() && Valid(serial)) {
        return true;
    }
    return AskForSerial(menu, serial);
}

}  // namespace

// Makes sure a valid serial number is configured, asking the player for one (again and again until it is valid or
// cancelled); multiplayer and the campaigns need it.
std::uint32_t CMainMenu::CheckSerialNumber() {
    const CMainMenu* menu = this;
    std::string serial;
    bool result = false;
    result = CheckSerial(menu, &serial);
    return result ? 1 : 0;
}

S3RE_METHOD(0x00476920, CMainMenu::CheckSerialNumber);

}  // namespace s3re::game
