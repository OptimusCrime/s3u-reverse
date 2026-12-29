// Dirk::CTeam (Dirk\GameParams.cpp): a team of the game setup, the numbers
// of its player setups and the players waiting for one of its slots.

#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

// Purpose: Adds a player setup's number to a team's sorted list (the game
// settings when they build the teams).
void CTeam::AddPlayerId(std::int32_t player) {
    player_ids.Insert(player);
}

S3RE_METHOD(0x004a0200, CTeam::CTeam);
S3RE_METHOD(0x004a02d0, CTeam::CTeam);
S3RE_METHOD(0x004a03a0, CTeam::CTeam);  // the copy
S3RE_METHOD(0x004a04d0, CTeam::~CTeam);
S3RE_METHOD(0x004a05c0, CTeam::operator=);
S3RE_METHOD(0x004a06d0, CTeam::AddPlayerId);

}  // namespace s3re::game
