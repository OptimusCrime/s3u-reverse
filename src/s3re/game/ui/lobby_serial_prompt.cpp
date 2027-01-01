// The lobby log-on's serial number prompt (between Dirk\GameParams.cpp and
// Dirk\LobbyDialogs.cpp; r18-part1).
//
// Lobby_AskSerial (0x00439540, was Lobby_sub_439540): (String* result)
//   ret 4 -> result, thiscall on a lobby dialog (vbptr +4, CGraphicsData
//   +0xc4, the menu thread +0xc8); called by 0x43a130.
//   The serial = g_config's (GameConfig::SerialNumber 0x411a90 into a
//   temporary, assign(x, 0, npos) 0x401d60, the temporary destroyed with
//   erase(0, npos) 0x407b10 and _Tidy(true) 0x402170). When it is empty
//   (compare("") 0x40a0e0), a loop: the prompt text 0x90004 (TextAddress
//   0x5faaa0, all variants; copied through string(const char*, alloc)
//   0x407a50 and string(x, 0, -1, alloc) 0x4078a0 into a local emptied by
//   _Tidy(false); no text: empty) is shown with an input field for the
//   serial (Menus::CDrawThread::ShowMessageBox3 0x496f20 (&text, &serial,
//   15)) and destroyed (erase, _Tidy(true)).
//   - Result 1 and a valid serial (GameConfig::IsValidSerial 0x411d10):
//     GameConfig::SetSerial 0x411bc0 stores it; done.
//   - Result 1, invalid: the message 0x90017 (built the same way) is shown
//     (ShowMessageBox 0x496d50 (&text, 1)), destroyed; ask again.
//   - Another result: PostCommand(1, 0) 0x416140 to the virtual base
//     (this + 4 + vbtable[1]); then the stored serial is cleared
//     (SetSerial with a local made by string(alloc) 0x407880 and assigned
//     a copy of "" through two constructed temporaries; erase, _Tidy) and
//     the serial set to "" (a temporary string(""), assign(x, 0, npos),
//     _Tidy(true)).
//   Finally the result is constructed as a copy (string(x, 0, -1) 0x408cc0)
//   and the serial destroyed (~string 0x401b60).
//
// Lobby_ForgetLogin (0x004399d0, was Lobby_sub_4399d0): (bool close) ret 4,
//   thiscall on the same dialog; called with 0 by 0x4394fb and with 1 by
//   the stub 0x439f30 (which returns its EAX). Nothing when `close` is 0.
//   Otherwise PostCommand(1, 0) to the virtual base, then two empty
//   strings, each a copy of "" through two temporaries (assign(s, n)
//   0x4021c0, assign(x, 0, -1) 0x401d60, the local assign(x, 0, npos); the
//   temporaries freed with _Tidy(true)), the second built first, are
//   stored as the lobby login (GameConfig::SetLobbyLogin 0x412380 (0,
//   &first, &second, 0)). The first is destroyed with erase(0, npos)
//   0x407b10 and the inlined release, the second with erase and _Tidy(true)
//   (its EAX is the function's). EAX with `close` 0: the upper bytes of
//   the SEH chain pointer with the low byte 0 (ours 0; the only such caller
//   ignores it).

#include "game/ui/lobby_serial_prompt.h"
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
constexpr std::uint32_t kInputFlags = 15;    // ShowMessageBox3's third argument
constexpr std::uint32_t kInputOk = 1;        // ShowMessageBox3's result for OK
constexpr std::uint32_t kShowFlag = 1;       // ShowMessageBox's second argument
constexpr std::uint32_t kCancelCommand = 1;  // PostCommand(1, 0)

GameConfig* Config() { return &g_config.get(); }

// The text `id` (none: empty).
std::string TextOf(const CLogonDialog* owner, std::uint32_t id) {
    return OrEmpty(owner->graphics->TextAddress(id, kAllVariants));
}

// Asks for the serial until a valid one is entered (stored) or the prompt
// is cancelled (the stored serial cleared, `serial` set to "").
void PromptForSerial(CLogonDialog* owner, std::string* serial) {
    GameConfig* const config = Config();
    menus::CDrawThread* const drawThread = owner->draw_thread;
    for (;;) {
        const std::string prompt = TextOf(owner, kPromptText);
        const bool ok = drawThread->ShowMessageBox3(&prompt, serial, kInputFlags) == kInputOk;
        if (!ok) {
            break;
        }
        if (static_cast<std::uint8_t>(config->IsValidSerial(serial)) != 0) {
            config->SetSerial(serial);
            return;
        }
        const std::string message = TextOf(owner, kInvalidText);
        drawThread->ShowMessageBox(&message, kShowFlag);
    }
    owner->Element()->PostCommand(kCancelCommand, 0u);
    const std::string cleared;
    config->SetSerial(&cleared);
    serial->clear();
}

}  // namespace

// Purpose: Returns the CD-key serial for logging on to the lobby: the
// stored one, or one the player is asked for (an invalid entry is refused
// and asked again; cancelling closes the dialog and leaves it empty).
std::string Lobby_AskSerial(CLogonDialog* self) {
    std::string serial = Config()->SerialNumber();
    if (serial.empty()) {
        PromptForSerial(self, &serial);
    }
    return serial;
}

namespace {

constexpr std::uint32_t kCloseCommand = 1;  // PostCommand(1, 0)

}  // namespace

// Purpose: Probably closes the lobby log-on dialog and forgets the stored
// lobby login (name and password set to empty).
void Lobby_ForgetLogin(CLogonDialog* self, std::uint32_t close) {
    if (static_cast<std::uint8_t>(close) == 0) {
        return;  // the original: the SEH chain pointer's upper bytes (unused)
    }
    self->Element()->PostCommand(kCloseCommand, 0u);
    const std::string none;
    Config()->SetLobbyLogin(0u, &none, &none, 0u);
}

S3RE_FUNCTION(0x00439540, Lobby_AskSerial);
S3RE_FUNCTION(0x004399d0, Lobby_ForgetLogin);

}  // namespace s3re::game
