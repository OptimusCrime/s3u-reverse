// Dirk::CTeam's slots (Dirk\GameParams.cpp): how many players a team is
// short of, whether it fits given numbers of players, and the players who
// wait for one of its slots.

#include "game/globals.h"
#include "registration.h"
#include "game/ui/game_settings_layout.h"

#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::int32_t kNoMaximum = -1;

// Dirk::CPlayer::type.
enum SetupType : std::uint32_t {
    kHumanSlot = 0,
    kLocalPlayer = 1,
    kComputer = 2,
};

DirkPlayer* SetupOf(std::int32_t id) {
    return g_gameSettings.get().PlayerSetup(id);
}

std::uint32_t TypeOf(std::int32_t id) {
    return SetupOf(id)->Type();
}

bool InRange(std::int32_t count, std::int32_t least, std::int32_t most) {
    return count >= least && (most == kNoMaximum || count <= most);
}

}  // namespace

// Purpose: How many players a team has too many (below 0: it has free
// slots): the waiting ones and the taken slots against all slots.
std::int32_t CTeam::MissingFreeSlots() {
    std::uint32_t count = players.length;
    for (const int id : player_ids) {
        if (TypeOf(id) != kHumanSlot) {
            ++count;
        }
    }
    return static_cast<std::int32_t>(count - player_ids.length);
}

// Purpose: Whether a team's numbers of people and computer players are
// within the given ranges (the game's team layouts, for the ladder).
bool CTeam::FitsPlayerCounts(std::int32_t minHumans, std::int32_t maxHumans, std::int32_t minComputers,
                             std::int32_t maxComputers) {
    std::int32_t humans = 0;
    std::int32_t computers = 0;
    for (const int id : player_ids) {
        const std::uint32_t type = TypeOf(id);
        if (type == kLocalPlayer || type == kHumanSlot) {
            ++humans;
        } else if (type == kComputer) {
            ++computers;
        }
    }
    return InRange(humans, minHumans, maxHumans) && InRange(computers, minComputers, maxComputers);
}

// Purpose: Lets a player who asked for this team wait for a slot.
void CTeam::AddWaitingPlayer(const DirkPlayer* player) {
    players.Append(*player);
}

// Purpose: Puts the waiting players into the team's open slots.
void CTeam::PlaceWaitingPlayers() {
    for (DirkPlayer& waiting : players) {
        std::int32_t slot = 0;
        while (slot < static_cast<std::int32_t>(player_ids.length) && TypeOf(player_ids[slot]) != kHumanSlot) {
            ++slot;
        }
        SetupOf(player_ids.Checked(slot))->TakePlayer(&waiting);  // (none open: the last slot)
    }
    players.Clear();
}

S3RE_METHOD(0x004a0890, CTeam::MissingFreeSlots);
S3RE_METHOD(0x004a0950, CTeam::FitsPlayerCounts);
S3RE_METHOD(0x004a0ad0, CTeam::AddWaitingPlayer);
S3RE_METHOD(0x004a0af0, CTeam::PlaceWaitingPlayers);

}  // namespace s3re::game
