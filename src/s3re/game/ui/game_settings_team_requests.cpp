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
#include "game/ui/game_settings_vector_access.h"
#include "game/ui/game_settings_vectors.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/except.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/vectors_*.cpp
VectorBase* __fastcall VectorConstructor_414410(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);
VectorBase* __fastcall VectorConstructor_437630(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);
std::uint32_t __fastcall VectorDestructor_4143b0(VectorBase* self, void*);
std::uint32_t __fastcall VectorDestructor_437570(VectorBase* self, void*);
// watcom/list_iterators.cpp
void __fastcall WCSkipNonTempBase_Destroy(::s3re::watcom::WCExcept* self, void*);
// watcom/ptr_vector.cpp
// watcom/vector_insert.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, const void* value);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
// framework/framework_helpers.cpp
// framework/framework_small.cpp
std::uint32_t __fastcall WCIntVector_Destroy(watcom::VectorBase* self, void*);
// framework/win32_locks.cpp
// net/protocol_lists.cpp
std::uint32_t __fastcall Lobby_DwordVector_RemoveAt_60b1e0(s3re::watcom::VectorBase* self, void*, std::uint32_t index);
// ui/game_player_setup_net_data.cpp
void __fastcall DirkPlayer_TakePlayer(DirkPlayer* self, void*, DirkPlayer* other);
// ui/game_settings.cpp
// ui/game_settings_access.cpp
// ui/game_settings_players.cpp
// ui/game_settings_vectors.cpp
std::int32_t __fastcall PlayerVector_Index(PlayerSetupVector* self, void*, std::int32_t index);
std::int32_t __fastcall TeamVector_Index(TeamVector* self, void*, std::int32_t index);
// ui/game_team_slots.cpp
// ui/game_teams.cpp
watcom::WCValSortedVector<int>* __fastcall CTeam_PlayerIds(const CTeam* self, void*,
                                                          watcom::WCValSortedVector<int>* result);

namespace {

constexpr std::uintptr_t kLockConstruct = 0x0060da00;     // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;       // Win32::CLock::~CLock
constexpr std::uintptr_t kSetupConstruct = 0x0049e8f0;    // Dirk::CPlayer::CPlayer
constexpr std::uintptr_t kSetupDestruct = 0x0049ec80;     // Dirk::CPlayer::~CPlayer
constexpr std::uintptr_t kTeamIndexCheck = 0x00437e20;    // WCValSortedVector<CTeam>::IndexCheck
constexpr std::uintptr_t kSetupIndexCheck = 0x00437950;   // WCValOrderedVector<CPlayer>::IndexCheck
constexpr std::uintptr_t kTeamPlayerIds = 0x004a07b0;     // Dirk::CTeam::PlayerIds
constexpr std::uintptr_t kRemoveAt = 0x0060b1e0;          // the int vector's removeAt
constexpr std::uintptr_t kMissingFreeSlots = 0x004a0890;  // Dirk::CTeam::MissingFreeSlots
constexpr std::uintptr_t kTakePlayer = 0x0049ff00;        // Dirk::CPlayer::TakePlayer
constexpr std::uintptr_t kAddWaitingPlayer = 0x004a0ad0;  // Dirk::CTeam::AddWaitingPlayer
constexpr std::uintptr_t kPlaceWaitingPlayers = 0x004a0af0;  // Dirk::CTeam::PlaceWaitingPlayers
S3RE_CODE_CONSTANT std::uintptr_t kTeamResize = S3RE_CODE(0x004382a0, TeamVector_ResizeClampLength);        // WCValSortedVector<CTeam>::resize_clamp_length
constexpr std::uintptr_t kRequestSlotInfos = 0x00437060;  // GameSettings::RequestSlotInfos

constexpr std::uint32_t kGrowBy = 5;
constexpr std::uint32_t kNoRequest = 0xffffffff;
constexpr std::uint32_t kOpenSlot = 0;          // a setup of type 0 (human, no player yet)
constexpr std::uint32_t kTeamBytes = 0x40;      // sizeof(Dirk::CTeam)

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t a, std::uintptr_t b);

using IdVector = watcom::WCValOrderedVector<int>;
using SortedIdVector = watcom::WCValSortedVector<int>;

// The checked operator[] (the index check, then the block re-read).
template <typename Vector>
int& At(Vector& vector, std::uint32_t index) {
    const std::uint32_t checked = vector.Plain()->Index(index);
    return vector[checked];
}
void Append(IdVector& vector, const int* value) {
    watcom::IntVectorOf(&vector)->InsertAt(vector.length, value);
}

// A copy of a team's player ids, for a scope.
class PlayerIdsOf : public watcom::ReturnedVector<SortedIdVector> {
public:
    explicit PlayerIdsOf(const CTeam* team)
        : ReturnedVector([&](SortedIdVector* result) {
              return S3RE_CALL(kTeamPlayerIds, CTeam_PlayerIds)(team, nullptr, result);
          }) {}
};

class Resolver {
public:
    explicit Resolver(GameSettings* self) : self_(self) {}

    void Run();

private:
    TeamVector* Teams() { return self_->teams.get(); }
    PlayerSetupVector* Setups() { return self_->player_setups.get(); }

    // The setup / team at a checked index (the block read after the check).
    DirkPlayer* Setup(std::uint32_t index) {
        const std::uint32_t checked = static_cast<std::uint32_t>(S3RE_CALL(kSetupIndexCheck, PlayerVector_Index)(Setups(), nullptr, static_cast<std::int32_t>(index)));
        return Setups()->Elements() + checked;
    }
    CTeam* Team(std::uint32_t index) {
        const std::uint32_t checked = static_cast<std::uint32_t>(S3RE_CALL(kTeamIndexCheck, TeamVector_Index)(Teams(), nullptr, static_cast<std::int32_t>(index)));
        return Teams()->Elements() + checked;
    }

    // Whether index < the number of ids of `team` (a copy of them each time).
    static bool HasIdAt(const CTeam* team, std::uint32_t index) { return index < PlayerIdsOf(team)->length; }

    void WalkTeamIds();             // step 1
    void CollectRequests();         // step 2
    void SortByStamp();             // step 3
    void MovePlayers();             // step 4
    bool MovePlayer(std::uint32_t player, std::uint32_t party, std::uint32_t request);
    void PlaceWaitingPlayers();     // step 5

    GameSettings* self_;
    IdVector players_;       // A
    SortedIdVector stamps_;  // B
    IdVector counts_;        // C
    std::uint32_t changes_ = 0;
};

// Step 1 (0x43617b..0x4361f3): an empty loop over each team's ids.
void Resolver::WalkTeamIds() {
    for (std::uint32_t i = 0; i < self_->teams->length; ++i) {
        for (std::uint32_t j = 0; HasIdAt(Team(i), j); ++j) {
        }
    }
}

// Step 2 (0x4361f5..0x43635b): the players whose request differs from
// their party, with their stamps.
void Resolver::CollectRequests() {
    for (std::uint32_t i = 0; i < self_->player_setups->length; ++i) {
        if (Setup(i)->RequestedParty() == kNoRequest) {
            continue;
        }
        DirkPlayer* const first = Setup(i);
        DirkPlayer* const second = Setup(i);
        const std::uint32_t request = second->RequestedParty();
        if (first->Party() == request) {
            continue;
        }
        const int player = static_cast<int>(i);
        Append(players_, &player);
        const int stamp = static_cast<int>(Setup(i)->GetRequestStamp());
        std::int32_t position = 0;
        if (stamps_.length != 0) {
            stamps_.Find(&stamp, watcom::FindMode::AfterLast, &position);
        }
        watcom::IntVectorOf(&stamps_)->InsertAt(position, &stamp);
        DirkPlayer* const logged = Setup(i);
        DirkPlayer* const loggedParty = Setup(i);
        const std::uint32_t requested = logged->RequestedParty();
        const std::uint32_t party = loggedParty->Party();
        GameDebugLog(texts::kNetPlayerRequest, i, party, requested);
    }
}

// Step 3 (0x436361..0x43642d): for each stamp in order, its player moved to
// the end of A.
void Resolver::SortByStamp() {
    for (std::uint32_t i = 0; i < stamps_.length; ++i) {
        for (std::uint32_t k = 0; k < players_.length; ++k) {
            const int player = At(players_, k);
            DirkPlayer* const setup = Setup(player);
            const int& stamp = At(stamps_, i);
            if (setup->GetRequestStamp() != static_cast<std::uint32_t>(stamp)) {
                continue;
            }
            if (players_.length != 0) {  // (always: k is below it)
                S3RE_CALL(kRemoveAt, Lobby_DwordVector_RemoveAt_60b1e0)(players_.Plain(), nullptr,
                                                                        players_.Plain()->Index(k));
            }
            Append(players_, &player);
            break;
        }
    }
}

// Step 4's move (0x436595..0x436754): the player p goes to team `request`.
bool Resolver::MovePlayer(std::uint32_t player, std::uint32_t party, std::uint32_t request) {
    GameDebugLog(texts::kNetPlayerSwitches, player, party, request);
    if (static_cast<std::int32_t>(static_cast<std::uint32_t>(Team(request)->MissingFreeSlots())) < 0) {
        // The team has free slots: the player takes its first open setup.
        for (std::uint32_t m = 0; HasIdAt(Team(request), m); ++m) {
            std::uint32_t id;
            {
                const PlayerIdsOf ids(Team(request));
                id = static_cast<std::uint32_t>(At(*ids.get(), m));
            }
            if (Setup(id)->Type() != kOpenSlot) {
                continue;
            }
            DirkPlayer* const from = Setup(player);
            Setup(id)->TakePlayer(from);
            break;
        }
    } else {
        // No free slot: the player waits in the team.
        alignas(void*) DirkPlayer waiting;
        waiting.Construct();
        framework::UndoOnUnwind(  // state 6
            [&] {
                waiting.TakePlayer(Setup(player));
                Team(request)->AddWaitingPlayer(&waiting);
            },
            [&] { waiting.Destruct(); });
        waiting.Destruct();
    }
    ++changes_;
    return true;
}

// Step 4 (0x436433..0x4367eb).
void Resolver::MovePlayers() {
    while (players_.length != 0) {
        counts_.Plain()->Resize(0);
        counts_.length = 0;
        for (std::uint32_t i = 0; i < self_->teams->length; ++i) {
            const int missing = Team(i)->MissingFreeSlots();
            Append(counts_, &missing);
        }
        std::uint32_t i = 0;
        for (; i < players_.length; ++i) {
            const std::uint32_t player = At(players_, i);
            const std::uint32_t party = Setup(player)->Party();
            const std::uint32_t request = Setup(player)->RequestedParty();
            At(counts_, party) -= 1;
            At(counts_, request) += 1;
            bool fits = true;
            for (std::uint32_t k = 0; k < counts_.length; ++k) {
                if (At(counts_, k) > 0) {
                    fits = false;
                }
            }
            if (fits) {
                MovePlayer(player, party, request);
                break;
            }
        }
        if (i == players_.length) {
            // No player could move: the first one is dropped (index 0
            // through the inlined clamp; never negative in practice).
            if (players_.length != 0) {
                const auto last = static_cast<std::int32_t>(players_.length - 1);
                S3RE_CALL(kRemoveAt, Lobby_DwordVector_RemoveAt_60b1e0)(players_.Plain(), nullptr, static_cast<std::uint32_t>(last < 0 ? last : 0));
            }
        } else if (players_.length != 0) {
            // The moved player removed (the inlined removeAt).
            const auto index = static_cast<std::int32_t>(
                players_.Plain()->Index(i));
            for (std::int32_t j = index; j < static_cast<std::int32_t>(players_.length - 1); ++j) {
                players_[j] = players_[j + 1];
            }
            players_.length -= 1;
            players_.filled -= 1;
        }
    }
}

// Step 5 (0x4367f1..0x436962).
void Resolver::PlaceWaitingPlayers() {
    for (std::uint32_t i = 0; i < self_->teams->length; ++i) {
        auto team = [this, i] {
            return InlinedVectorAtResize<false>(Teams(), static_cast<std::int32_t>(i), S3RE_CALL(kTeamResize, TeamVector_ResizeClampLength));
        };
        team()->PlaceWaitingPlayers();
        for (std::uint32_t m = 0; HasIdAt(team(), m); ++m) {
        }
    }
}

// Steps 1 to 6, with a setup that is made and destroyed but never used.
void Resolver::Run() {
    alignas(void*) DirkPlayer unused;
    unused.Construct();
    framework::UndoOnUnwind(  // state 4
        [&] {
            WalkTeamIds();
            CollectRequests();
            SortByStamp();
            MovePlayers();
            PlaceWaitingPlayers();
            if (changes_ != 0) {
                self_->RequestSlotInfos();
            }
        },
        [&] { unused.Destruct(); });
    unused.Destruct();
}

}  // namespace

void __fastcall GameSettings_ResolveTeamRequests(GameSettings* self, void* edx);
using ResolveFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx);
S3RE_HOOK(0x004360e0, GameSettings_ResolveTeamRequests, decltype(&GameSettings_ResolveTeamRequests), Original_GameSettings_ResolveTeamRequests,
          GameSettings_ResolveTeamRequests);

// Purpose: On the host, moves the players who asked for another team
// (party) there, oldest request first, as far as the teams' free slots
// allow; players without a free slot wait in the team. Then the waiting
// players get the slots that became free, and the clients are told.
void __fastcall GameSettings_ResolveTeamRequests(GameSettings* self, void*) {
    GameLock lock(&self->lock);
    Resolver resolver(self);
    resolver.Run();
}

}  // namespace s3re::game
