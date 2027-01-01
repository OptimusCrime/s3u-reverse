// CNetSession::CreateLocalPlayer (0x00470250; was Net_sub_470250; Dirk\Net.cpp,
// netb-r17): thiscall (const std::string* name, clan, text) ret 0xc.

#include "game/net/lobby_message_classes.h"
#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kNoParty = 0xffffffffu;

}  // namespace

S3RE_METHOD(0x00470250, net::NetSession::CreateLocalPlayer);

// Purpose: creates the local player in the DirectPlay session under the
// player's name, with the player data the others
// receive; the host also sets up its own player slot.
framework::CLocalPlayer* net::NetSession::CreateLocalPlayer(const std::string* name, std::uint32_t clan,
                                                            std::string* text) {
    lobby::CLMPlayerdata playerdata(0, 0, kNoParty, kNoParty, 0, 0, clan, text);
    DebugLog(texts::kNetNames, name->c_str(), name->c_str());
    local_player = new framework::CGameLocalPlayer();
    local_player->SetSession(this);
    local_player->Create(*name, *name, {playerdata.GetData()->GetData(), playerdata.GetSize()});
    if ((g_gameSettings->IsHost() & 0xff) != 0) {
        g_gameSettings->SetupLocalPlayer(local_player, clan);
    }
    return local_player;
}

}  // namespace s3re::game
