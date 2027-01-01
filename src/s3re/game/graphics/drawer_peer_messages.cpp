// The text screens shown at the end of the drawer's set-up while a network game starts.

#include "game/graphics/drawer_init_surfaces.h"
#include "game/call.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "system/threads.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {
struct DirkPlayer;
}  // namespace s3re::game

namespace s3re::game {

namespace {

// Text ids: group << 16 | entry (CGraphicsData's text table).
constexpr std::uint32_t TextId(std::uint32_t group, std::uint32_t entry) { return group << 16 | entry; }
constexpr std::uint32_t kTextInitiating = TextId(9, 314);  // 0x9013a "Initiating player2player communication"
constexpr std::uint32_t kTextLobbyReady = TextId(9, 315);  // 0x9013b, shown with Option2A
constexpr std::uint32_t kTextLobbyOther = TextId(9, 325);  // 0x90145, shown without it
constexpr std::int32_t kAnyVariant = -1;                   // TextAddress's second argument
constexpr std::uint32_t kPlayerPause = 250;                // ms between the player names
constexpr std::uint32_t kLobbyPause = 1000;

GameSettings* Settings() { return &g_gameSettings; }

const char* Text(gfx::CGraphicsData* graphics, std::uint32_t id) { return graphics->TextAddress(id, kAnyVariant); }

// A screen: a copy of the message (string(message, 0, -1) with `make`),
// shown and destroyed by ShowTextScreen.
void Show(CDrawer* self, void* surface, const std::string& copy) {
    CDrawer_ShowTextScreen(self, static_cast<s3re::game::framework::CSurface*>(surface), copy);
}

void ShowCopy(CDrawer* self, void* surface, const std::string* message) {
    std::string copy = *message;
    Show(self, surface, copy);
}

// (Fetches the ids again for each use, as the original's loop condition and
// body do.)
bool HasPlayer(std::uint32_t index) { return index < Settings()->SortedPlayerIdsOfType1().size(); }

// 0x42e04d..0x42e119: message += the name of player `index` + "\n".
void AppendPlayerName(std::string* message, std::uint32_t index) {
    const auto id =
        static_cast<std::uint32_t>(Settings()->SortedPlayerIdsOfType1().At(static_cast<std::int32_t>(index)));
    const DirkPlayer* const setup = Settings()->PlayerSetupById(id);
    std::string name = setup->Name();
    std::string line = name + texts::kNewline.c_str();
    *message += line;
}

}  // namespace

S3RE_METHOD(0x0042de80, CDrawer::ShowPeerConnectionMessages);

// While a network game starts, shows the connection progress on the screen: "initiating player-to-player
// communication", then the name of each player as it is listed, and in the lobby a closing message.
void CDrawer::ShowPeerConnectionMessages(void* surface, gfx::CGraphicsData* graphics) {
    std::string message;
    if ((Settings()->IsMultiplayer() & 0xff) != 0) {
        // 1. The heading, then one line per player.
        message = OrEmpty(Text(graphics, kTextInitiating)) + std::string(texts::kNewline.c_str());
        ShowCopy(this, surface, &message);
        for (std::uint32_t i = 0; HasPlayer(i); ++i) {
            AppendPlayerName(&message, i);
            ShowCopy(this, surface, &message);
            PauseThread(kPlayerPause);
        }
    }
    if (lobby != 0) {
        // 2. The lobby's closing message.
        if ((g_gameSettings->Option2A() & 0xff) != 0) {
            PauseThread(kLobbyPause);
            const char* text = Text(graphics, kTextLobbyReady);
            message += std::string(texts::kNewline.c_str()) + OrEmpty(text) + texts::kNewline.c_str();
            ShowCopy(this, surface, &message);
        } else {
            PauseThread(kLobbyPause);
            const char* text = Text(graphics, kTextLobbyOther);
            message += std::string(texts::kNewline.c_str()) + OrEmpty(text) + texts::kNewline.c_str();
            std::string copy = message;
            Show(this, surface, copy);
        }
    }
}

}  // namespace s3re::game
