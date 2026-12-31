// The main menu's serial number check (Dirk\netdialogs.cpp; r19-part4).
//
// Menus::priv::CMainMenu::CheckSerialNumber (0x00476920): thiscall, no
//   arguments, returns AL (true: a valid serial number is stored). A local
//   string `serial` = the configured serial number (GameConfig 0x411a90 on
//   g_config into a temporary; assign(x, 0, npos) 0x401d60; the temporary
//   erased 0x407b10 and _Tidy(true) 0x402170). Not empty (compare(0, len,
//   "", 0) 0x40a140) and valid (GameConfig 0x411d10, which also rejects the
//   serial numbers listed at 0x697108): true. Otherwise a loop:
//   - result = false; the prompt text 0x90004 (CGraphicsData::TextAddress
//     0x5faaa0 on [this+0xc4]) into a string (string(text) 0x407a50, a copy
//     substr(0, -1) 0x4078a0, assign, both temporaries _Tidy(true));
//     Menus::CDrawThread input box 0x496f20 ([this+0xc0]; (&prompt, &serial,
//     15)); the prompt erased and freed;
//   - the box returned 1 (OK): serial valid -> stored (GameConfig 0x411bc0),
//     result = true, end; not valid -> text 0x90017 the same way into a
//     message, ShowMessageBox 0x496d50 (&message, 1), erased and freed, loop;
//   - otherwise (cancel): an empty serial number stored (a default string
//     0x407880 assigned from string("") through a copy, 0x411bc0, erased and
//     freed); end with false.
//   End: serial erased and _Tidy(true); EAX: that _Tidy's EAX with AL the
//   result.
// Unwinding: none of the string callees throws (S3.EXE's operator new
// returns null); an exception from the stubbed UI or config callees would
// leave the live strings to the original's unwinding (~string), ours too
// (__finally around the outer string; the temporaries of a step are not
// destroyed by ours: known difference, unreachable in the game).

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

// Purpose: Makes sure a valid serial number is configured, asking the player
// for one (again and again until it is valid or cancelled); multiplayer and
// the campaigns need it.
std::uint32_t CMainMenu::CheckSerialNumber() {
    const CMainMenu* menu = this;
    std::string serial;
    bool result = false;
    result = CheckSerial(menu, &serial);
    return result ? 1 : 0;
}

S3RE_METHOD(0x00476920, CMainMenu::CheckSerialNumber);

}  // namespace s3re::game
