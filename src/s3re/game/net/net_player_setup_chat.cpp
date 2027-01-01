// The chat line a player types in the game launch dialog, and the message with a player's setup (Dirk\nethelp.cpp).

#include "containers/vector.h"
#include "game/net/net_session_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/framework/framework_layout.h"
#include "game/sound/sound_layout.h"
#include "game/tables.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

constexpr char16_t kKeyClear = 0;
constexpr char16_t kKeyBackspace = 8;
constexpr std::uint32_t kMaxChatChars = 100;

}  // namespace

S3RE_METHOD(0x0049f620, DirkPlayer::ChatLine);
S3RE_METHOD(0x0049f750, DirkPlayer::TypeChatKey);
S3RE_METHOD(0x0049f9d0, DirkPlayer::TakeTypedKeys);
S3RE_METHOD(0x0049fdf0, DirkPlayer::SendSetup);

// A copy of the chat line the player is typing (the game launch dialog shows it in the player list and the chat cell).
std::u16string DirkPlayer::ChatLine() { return wtext28; }

// A key typed into the chat line of the game launch dialog: clear, backspace or a character; an attached player also
// collects the keys to send them to the others. The line keeps its last 100 characters.
void DirkPlayer::TypeChatKey(std::uint32_t ch) {
    const auto key = static_cast<char16_t>(ch);
    if (key == kKeyClear) {
        wtext28 = &g_setupWideText.get()[0];
        if (IsLocal() != 0) {
            keys.Clear();
        }
    } else if (key == kKeyBackspace) {
        if (!wtext28.empty()) {
            wtext28.pop_back();
        }
    } else {
        wtext28 += static_cast<char16_t>(key);
    }
    if (IsLocal() != 0) {
        keys.Append(key);
    }
    if (wtext28.size() > kMaxChatChars) {  // only the last characters are kept
        wtext28 = wtext28.substr(wtext28.size() - kMaxChatChars);
    }
}

// Hands over the keys typed since the last call (to send them to the other players) and empties the setup's list.
containers::Vector<unsigned short> DirkPlayer::TakeTypedKeys() {
    containers::Vector<unsigned short> taken(keys);
    keys.Clear();
    return taken;
}

// Sends the player's setup (race, party, team request, clan and name) to the others as the network player's data.
void DirkPlayer::SendSetup() {
    DirkPlayer* const setup = this;
    if (setup->net_player == nullptr) {
        return;
    }
    if (setup->is_local == 0) {
        return;
    }
    const std::uint32_t flag = (setup->party70 & 0xffffff00u) | setup->flag54;  // (see the header)
    lobby::CLMPlayerdata message(flag, setup->value58, setup->race6c, setup->party70, setup->request74,
                                 net::kPlayerDataVersion, setup->clan, &setup->textBC);
    setup->net_player->SetPlayerData({message.GetData()->GetData(), message.GetSize()});
}

}  // namespace s3re::game
