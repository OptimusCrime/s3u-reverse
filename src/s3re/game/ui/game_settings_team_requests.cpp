// GameSettings::ResolveTeamRequests (0x004360e0; Dirk\GameParams.cpp;
// r20-part1): () no arguments, thiscall, on the host. Players of the game
// setup can ask to change their team (party): a setup's requested party is
// +0x70 (getter 0x49dec0, -1: none), its current one +0x14 (getter
// 0x49f590), the request's stamp +0x74 (folded getter 0x412300). This
// moves the players with an open request, oldest request first, as long
// as the teams' slot counts allow it.
//
// Under the settings' lock (Win32::CLock 0x60da00 / 0x60da20):
//   locals: A = WCValOrderedVector<int>(10, 5) (0x437630, vtable 0x656b58),
//   the players with a request; B = WCValSortedVector<int>(10, 5) (0x414410,
//   vtable 0x655a0c), their stamps; C = WCValOrderedVector<int>(10, 5), the
//   teams' counts; a DirkPlayer (default constructor 0x49e8f0) that is
//   only destroyed at the end.
//   1. For each team (index check 0x437e20): a loop over its player ids
//      (CTeam::PlayerIds 0x4a07b0, the copy destroyed by 0x4145f0) with an
//      empty body.
//   2. For each setup i (index check 0x437950): with a request (not -1)
//      that differs from its party: i appended to A (insertAt 0x428d10),
//      its stamp inserted into B where B's slot 3 (find(&stamp, 3, &pos),
//      only when B is not empty; pos 0 otherwise) puts it, and
//      "NET: Player %i Request from %i to %i" (i, party, request) logged.
//   3. A sorted by the stamps: for each stamp of B (PtrVector index check
//      0x428ee0), the first player of A with that stamp is moved to A's
//      end (removeAt 0x60b1e0, insertAt).
//   4. While A is not empty: C emptied (resize(0) 0x429a00, length 0) and
//      filled with every team's CTeam::MissingFreeSlots (0x4a0890). Then
//      for each player p of A (in order): C[party] - 1, C[request] + 1
//      (kept for the next players); when no team count is above 0 the
//      player is moved: "NET: Player %i Switches from %i to %i", and if
//      the requested team's MissingFreeSlots is negative, the player takes
//      the first setup of that team whose type (0x49f350) is 0 (an open
//      slot; Dirk::CPlayer::TakePlayer 0x49ff00 on the open setup with
//      the player's), else a local DirkPlayer takes the player and is
//      added to the team's waiting players (CTeam::AddWaitingPlayer
//      0x4a0ad0, the local destroyed by 0x49ec80); the player is removed
//      from A (removal inlined), a change counted. When no player could be
//      moved, A's first player is dropped (removeAt 0x60b1e0).
//   5. For each team (the inlined operator[] growing through 0x4382a0):
//      CTeam::PlaceWaitingPlayers (0x4a0af0), then again an empty loop over
//      its player ids (the copy freed inline).
//   6. After a change: GameSettings::RequestSlotInfos (0x437060).
//   Then the local setup is destroyed (0x49ec80), C, B and A freed
//   (inlined destructors: operator delete of the block, if any) and the
//   lock released. EAX: ~CLock's.
//
// Left out: the library's empty error hook 0x59f200 (called on impossible
// paths: removing from an empty A) and the inlined vtable stores into the
// locals (they are freed right after).
// Unwinding (EH map 0x66f448, handler 0x633c79, 11 states): the lock (0),
// A (1), B (2), C (3), the unused setup (4), a team's id copy in step 4
// (5), the waiting player's local setup (6), the base parts of step 5's id
// copy (7) and of C, B, A while they are freed (8, 9, 10); ours:
// framework::UndoOnUnwind per state, nested as the map chains them (c5).

#include "game/call.h"
#include "watcom/ptr_vector.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "watcom/except.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <algorithm>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here.
// framework/folded_getters.cpp
// framework/framework_helpers.cpp
// framework/framework_small.cpp
// framework/win32_locks.cpp
// net/protocol_lists.cpp
// ui/game_player_setup_net_data.cpp
// ui/game_settings.cpp
// ui/game_settings_access.cpp
// ui/game_settings_players.cpp
// ui/game_settings_vectors.cpp
// ui/game_team_slots.cpp
// ui/game_teams.cpp

namespace {

constexpr std::uint32_t kNoRequest = 0xffffffff;
constexpr std::uint32_t kOpenSlot = 0;  // a setup of type 0 (human, no player yet)

using IdVector = watcom::WCValOrderedVector<int>;
using SortedIdVector = watcom::WCValSortedVector<int>;

// One run of ResolveTeamRequests.
class Resolver {
public:
    explicit Resolver(GameSettings* self) : self_(self) {}

    void Run();

private:
    DirkPlayer& Setup(std::uint32_t index) { return self_->player_setups.Checked(static_cast<std::int32_t>(index)); }
    CTeam& Team(std::uint32_t index) { return self_->teams.Checked(static_cast<std::int32_t>(index)); }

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
    for (std::uint32_t i = 0; i < self_->player_setups.length; ++i) {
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
        for (std::uint32_t k = 0; k < players_.length; ++k) {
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
    while (players_.length != 0) {
        IdVector missing;
        for (CTeam& team : self_->teams) {
            missing.Append(team.MissingFreeSlots());
        }
        std::uint32_t i = 0;
        for (; i < players_.length; ++i) {
            const std::uint32_t player = players_[i];
            const std::uint32_t party = Setup(player).Party();
            const std::uint32_t request = Setup(player).RequestedParty();
            missing.Checked(static_cast<std::int32_t>(party)) -= 1;
            missing.Checked(static_cast<std::int32_t>(request)) += 1;
            if (std::none_of(missing.begin(), missing.end(), [](int count) { return count > 0; })) {
                MovePlayer(player, party, request);
                break;
            }
        }
        // The moved player is done; when none could move, the first is dropped.
        players_.RemoveAt(i < players_.length ? static_cast<std::int32_t>(i) : 0);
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

// Purpose: On the host, moves the players who asked for another team
// (party) there, oldest request first, as far as the teams' free slots
// allow; players without a free slot wait in the team. Then the waiting
// players get the slots that became free, and the clients are told.
void GameSettings::ResolveTeamRequests() {
    GameLock lock(&this->lock);
    Resolver resolver(this);
    resolver.Run();
}

}  // namespace s3re::game
