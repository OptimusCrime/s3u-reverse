// CTeam's slots: how many players a team is short of, whether it fits given numbers of players, and the players who
// wait for one of its slots.

#include "game/globals.h"
#include "registration.h"
#include "game/ui/game_settings_layout.h"

#include <cstdint>

namespace s3re::game {

namespace {

constexpr int kNoMaximum = -1;

// Dirk::CPlayer::type.
enum SetupType : std::uint32_t {
    kHumanSlot = 0,
    kLocalPlayer = 1,
    kComputer = 2,
};

DirkPlayer* SetupOf(int id) { return g_gameSettings.PlayerSetup(id); }

std::uint32_t TypeOf(int id) { return SetupOf(id)->Type(); }

bool InRange(int count, int least, int most) { return count >= least && (most == kNoMaximum || count <= most); }

}  // namespace

// How many players a team has too many (below 0: it has free slots): the waiting ones and the taken slots against all
// slots.
int CTeam::MissingFreeSlots() {
    std::uint32_t count = players.size();
    for (const int id : player_ids) {
        if (TypeOf(id) != kHumanSlot) {
            ++count;
        }
    }
    return static_cast<int>(count - player_ids.size());
}

// Whether a team's numbers of people and computer players are within the given ranges (the game's team layouts, for the
// ladder).
bool CTeam::FitsPlayerCounts(int minHumans, int maxHumans, int minComputers, int maxComputers) {
    int humans = 0;
    int computers = 0;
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

// Lets a player who asked for this team wait for a slot.
void CTeam::AddWaitingPlayer(const DirkPlayer* player) { players.Append(*player); }

// Puts the waiting players into the team's open slots.
void CTeam::PlaceWaitingPlayers() {
    for (DirkPlayer& waiting : players) {
        int slot = 0;
        while (slot < static_cast<int>(player_ids.size()) && TypeOf(player_ids[slot]) != kHumanSlot) {
            ++slot;
        }
        SetupOf(player_ids.At(slot))->TakePlayer(&waiting);  // (none open: the last slot)
    }
    players.Clear();
}

S3RE_METHOD(0x004a0890, CTeam::MissingFreeSlots);
S3RE_METHOD(0x004a0950, CTeam::FitsPlayerCounts);
S3RE_METHOD(0x004a0ad0, CTeam::AddWaitingPlayer);
S3RE_METHOD(0x004a0af0, CTeam::PlaceWaitingPlayers);

}  // namespace s3re::game
