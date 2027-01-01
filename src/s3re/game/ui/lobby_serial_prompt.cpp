// The serial number the lobby's log-on asks for.

#include "game/strings.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kPromptText = 0x90004;   // raw-ok: a text id (CGraphicsData::TextAddress)
constexpr std::uint32_t kInvalidText = 0x90017;  // raw-ok: a text id
constexpr std::int32_t kAllVariants = -1;
constexpr std::uint32_t kAll = 0xffffffffu;  // the literal -1 the original pushes as n
constexpr std::uint32_t kInputFlags = 15;    // AskInMessageBox's third argument
constexpr std::uint32_t kInputOk = 1;        // AskInMessageBox's result for OK
constexpr std::uint32_t kShowFlag = 1;       // ShowMessageBox's second argument
constexpr std::uint32_t kCancelCommand = 1;  // PostCommand(1, 0)

GameConfig* Config() { return &g_config.get(); }

// The text `id` (none: empty).
std::string TextOf(const CLogonDialog* owner, std::uint32_t id) {
    return OrEmpty(owner->graphics->TextAddress(id, kAllVariants));
}

// Asks for the serial until a valid one is entered (stored) or the prompt
// is cancelled (the stored serial cleared, the answer "").
std::string PromptForSerial(CLogonDialog* owner) {
    std::string serial;
    GameConfig* const config = Config();
    menus::CDrawThread* const drawThread = owner->draw_thread;
    for (;;) {
        const std::string prompt = TextOf(owner, kPromptText);
        const bool ok = drawThread->AskInMessageBox(prompt, serial, kInputFlags) == kInputOk;
        if (!ok) {
            break;
        }
        if (static_cast<std::uint8_t>(config->IsValidSerial(&serial)) != 0) {
            config->SetSerial(&serial);
            return serial;
        }
        const std::string message = TextOf(owner, kInvalidText);
        drawThread->ShowMessageBox(message, kShowFlag);
    }
    owner->Element()->PostCommand(kCancelCommand, 0u);
    const std::string cleared;
    config->SetSerial(&cleared);
    return cleared;
}

}  // namespace

// Returns the CD-key serial for logging on to the lobby: the stored one, or one the player is asked for (an invalid
// entry is refused and asked again; cancelling closes the dialog and leaves it empty).
std::string CLogonDialog::AskSerial() {
    std::string serial = Config()->SerialNumber();
    if (serial.empty()) {
        serial = PromptForSerial(this);
    }
    return serial;
}

namespace {

constexpr std::uint32_t kCloseCommand = 1;  // PostCommand(1, 0)

}  // namespace

// Probably closes the lobby log-on dialog and forgets the stored lobby login (name and password set to empty).
void CLogonDialog::ForgetLogin(bool close) {
    if (!close) {
        return;
    }
    Element()->PostCommand(kCloseCommand, 0u);
    const std::string none;
    Config()->SetLobbyLogin(0u, &none, &none, 0u);
}

S3RE_METHOD(0x00439540, CLogonDialog::AskSerial);
S3RE_METHOD(0x004399d0, CLogonDialog::ForgetLogin);

}  // namespace s3re::game
