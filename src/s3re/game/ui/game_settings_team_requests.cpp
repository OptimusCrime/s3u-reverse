// Players of the game setup can ask to change their team: a setup holds the team asked for and the request's stamp. The
// host moves them, the oldest request first, as far as the teams' slots allow.

#include "containers/vector.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/strings.h"
#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <algorithm>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uint32_t kNoRequest = 0xffffffff;
constexpr std::uint32_t kOpenSlot = 0;  // a setup of type 0 (human, no player yet)

using IdVector = containers::Vector<int>;
using SortedIdVector = containers::SortedVector<int>;

// One run of ResolveTeamRequests.
class Resolver {
public:
    explicit Resolver(GameSettings* self) : self_(self) {}

    void Run();

private:
    DirkPlayer& Setup(std::uint32_t index) { return self_->player_setups.At(static_cast<std::int32_t>(index)); }
    CTeam& Team(std::uint32_t index) { return self_->teams.At(static_cast<std::int32_t>(index)); }

    void CollectRequests();
    void SortByStamp();
    void MovePlayers();
    void MovePlayer(std::uint32_t player, std::uint32_t party, std::uint32_t request);

    GameSettings* self_;
    IdVector players_;       // the players who asked for another team
    SortedIdVector stamps_;  // their requests' stamps
    bool changed_ = false;
};

// 0x4361c4: the players who asked for another team than their own.
void Resolver::CollectRequests() {
    for (std::uint32_t i = 0; i < self_->player_setups.size(); ++i) {
        const DirkPlayer& setup = self_->player_setups[i];
        const std::uint32_t request = setup.RequestedParty();
        if (request == kNoRequest || request == setup.Party()) {
            continue;
        }
        players_.Append(static_cast<int>(i));
        stamps_.Insert(static_cast<int>(setup.GetRequestStamp()));
        DebugLog(texts::kNetPlayerRequest, i, setup.Party(), request);
    }
}

// The players in the order of their requests.
void Resolver::SortByStamp() {
    for (const int stamp : stamps_) {
        for (std::uint32_t k = 0; k < players_.size(); ++k) {
            const int player = players_[k];
            if (Setup(player).GetRequestStamp() == static_cast<std::uint32_t>(stamp)) {
                players_.RemoveAt(static_cast<std::int32_t>(k));
                players_.Append(player);
                break;
            }
        }
    }
}

// 0x436595..0x436754: the player goes to team `request`.
void Resolver::MovePlayer(std::uint32_t player, std::uint32_t party, std::uint32_t request) {
    DebugLog(texts::kNetPlayerSwitches, player, party, request);
    CTeam& team = Team(request);
    if (team.MissingFreeSlots() < 0) {
        // The team has free slots: the player takes its first open setup.
        for (const int id : team.player_ids) {
            if (Setup(id).Type() == kOpenSlot) {
                Setup(id).TakePlayer(&Setup(player));
                break;
            }
        }
    } else {
        // No free slot: the player waits in the team.
        DirkPlayer waiting;
        waiting.TakePlayer(&Setup(player));
        team.AddWaitingPlayer(&waiting);
    }
    changed_ = true;
}

// 0x436433..0x4367eb: moves players as long as the moves asked for so far,
// taken together, leave no team with too many.
void Resolver::MovePlayers() {
    while (!players_.empty()) {
        IdVector missing;
        for (CTeam& team : self_->teams) {
            missing.Append(team.MissingFreeSlots());
        }
        std::uint32_t i = 0;
        for (; i < players_.size(); ++i) {
            const std::uint32_t player = players_[i];
            const std::uint32_t party = Setup(player).Party();
            const std::uint32_t request = Setup(player).RequestedParty();
            missing.At(static_cast<std::int32_t>(party)) -= 1;
            missing.At(static_cast<std::int32_t>(request)) += 1;
            if (std::none_of(missing.begin(), missing.end(), [](int count) { return count > 0; })) {
                MovePlayer(player, party, request);
                break;
            }
        }
        // The moved player is done; when none could move, the first is dropped.
        players_.RemoveAt(i < players_.size() ? static_cast<std::int32_t>(i) : 0);
    }
}

void Resolver::Run() {
    CollectRequests();
    SortByStamp();
    MovePlayers();
    for (CTeam& team : self_->teams) {
        team.PlaceWaitingPlayers();
    }
    if (changed_) {
        self_->RequestSlotInfos();
    }
}

}  // namespace

S3RE_METHOD(0x004360e0, GameSettings::ResolveTeamRequests);

// On the host, moves the players who asked for another team (party) there, oldest request first, as far as the teams'
// free slots allow; players without a free slot wait in the team. Then the waiting players get the slots that became
// free, and the clients are told.
void GameSettings::ResolveTeamRequests() {
    GameLock lock(&this->lock);
    Resolver resolver(this);
    resolver.Run();
}

}  // namespace s3re::game
