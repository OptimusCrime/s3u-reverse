#include "game/ui/game_settings_slot_info.h"
#include "game/call.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::int32_t kNoParty = -1;

// Adds teams until `party` is a valid team index, then puts the slot into it.
void JoinTeam(GameSettings* self, std::uint32_t party, std::uint32_t slot) {
    TeamVector& teams = self->teams;
    while (party >= teams.size()) {
        teams.Insert(CTeam(static_cast<std::int32_t>(teams.size())));
    }
    teams[party].AddPlayerId(static_cast<std::int32_t>(slot));
}

}  // namespace

// Applies one player slot's settings received from the network host to the game settings (team, type, race, colour, the
// net player), probably while the multiplayer game setup is being negotiated.
void GameSettings_ApplySlotInfo(GameSettings* self, SlotInfo info, s3re::game::framework::CPlayer* netPlayer,
                                std::uint32_t isLocal) {
    DirkPlayer& setup = self->player_setups.At(info.slot);
    if (static_cast<std::int32_t>(setup.Party()) == kNoParty) {
        JoinTeam(self, info.party, info.slot);
    }
    setup.Set(info.type, 0, info.party, info.race, info.byte09, info.a, info.b, info.c, info.colour);
    setup.AttachNetPlayer(info.id, info.netId, netPlayer, isLocal);
    setup.LogSlot();
    if (static_cast<std::uint8_t>(isLocal) != 0) {
        self->local_player_id = info.id;
    }
}

S3RE_FUNCTION(0x00437080, GameSettings_ApplySlotInfo);

}  // namespace s3re::game
