// The text screens shown at the end of the drawer's set-up while a network game starts.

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
constexpr std::uint32_t kPlayerPause = 250;                // ms between the player names
constexpr std::uint32_t kLobbyPause = 1000;

// (The players are asked for again each time, as in the original.)
bool HasPlayer(std::uint32_t index) { return index < g_gameSettings->SortedPlayerIdsOfType1().size(); }

// The name of the index-th human player.
std::string HumanPlayerName(std::uint32_t index) {
    const auto id =
        static_cast<std::uint32_t>(g_gameSettings->SortedPlayerIdsOfType1().At(static_cast<std::int32_t>(index)));
    const DirkPlayer* const setup = g_gameSettings->PlayerSetupById(id);
    return setup->Name();
}

}  // namespace

S3RE_METHOD(0x0042de80, CDrawer::ShowPeerConnectionMessages);

// While a network game starts, shows the connection progress on the screen: "initiating player-to-player
// communication", then the name of each player as it is listed, and in the lobby a closing message.
void CDrawer::ShowPeerConnectionMessages(framework::CSurface* surface, gfx::CGraphicsData* graphics) {
    std::string message;
    if (g_gameSettings->IsMultiplayer()) {
        // 1. The heading, then one line per player.
        message = graphics->Text(kTextInitiating) + std::string(texts::kNewline.c_str());
        ShowTextScreen(surface, message);
        for (std::uint32_t i = 0; HasPlayer(i); ++i) {
            message += HumanPlayerName(i) + texts::kNewline.c_str();
            ShowTextScreen(surface, message);
            PauseThread(kPlayerPause);
        }
    }
    if (lobby != 0) {
        // 2. The lobby's closing message.
        if (g_gameSettings->Option2A()) {
            PauseThread(kLobbyPause);
            const char* text = graphics->TextAddress(kTextLobbyReady);
            message += std::string(texts::kNewline.c_str()) + OrEmpty(text) + texts::kNewline.c_str();
            ShowTextScreen(surface, message);
        } else {
            PauseThread(kLobbyPause);
            const char* text = graphics->TextAddress(kTextLobbyOther);
            message += std::string(texts::kNewline.c_str()) + OrEmpty(text) + texts::kNewline.c_str();
            ShowTextScreen(surface, message);
        }
    }
}

}  // namespace s3re::game
