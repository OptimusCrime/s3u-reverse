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

#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/game_settings_vector_access.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uintptr_t kLockConstruct = 0x0060da00;     // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;       // Win32::CLock::~CLock
constexpr std::uintptr_t kOrderedIntVector = 0x00437630;  // WCOrderedVectorBase<int>(capacity, grow)
constexpr std::uintptr_t kSortedIntVector = 0x00414410;   // WCSortedVectorBase<int>(capacity, grow)
constexpr std::uintptr_t kSetupConstruct = 0x0049e8f0;    // Dirk::CPlayer::CPlayer
constexpr std::uintptr_t kSetupDestruct = 0x0049ec80;     // Dirk::CPlayer::~CPlayer
constexpr std::uintptr_t kTeamIndexCheck = 0x00437e20;    // WCValSortedVector<CTeam>::IndexCheck
constexpr std::uintptr_t kSetupIndexCheck = 0x00437950;   // WCValOrderedVector<CPlayer>::IndexCheck
constexpr std::uintptr_t kIntIndexCheck = 0x00428ee0;     // watcom::PtrVector::IndexCheck
constexpr std::uintptr_t kTeamPlayerIds = 0x004a07b0;     // Dirk::CTeam::PlayerIds
constexpr std::uintptr_t kDestroyIdsSorted = 0x004145f0;  // ~WCBareVectorBase<int> (after WCSortedVectorBase)
constexpr std::uintptr_t kDestroyIds = 0x00414590;        // ~WCBareVectorBase<int> (after WCVectorBase)
constexpr std::uintptr_t kRequestedParty = 0x0049dec0;    // GetMemberDword70
constexpr std::uintptr_t kParty = 0x0049f590;             // GetMemberDword14
constexpr std::uintptr_t kRequestStamp = 0x00412300;      // folded getter of +0x74
constexpr std::uintptr_t kSetupType = 0x0049f350;         // GetMemberDword5C
constexpr std::uintptr_t kInsertAt = 0x00428d10;          // watcom::PtrVector::insertAt
constexpr std::uintptr_t kRemoveAt = 0x0060b1e0;          // the int vector's removeAt
constexpr std::uintptr_t kResize = 0x00429a00;            // watcom::PtrVector::resize
constexpr std::uintptr_t kMissingFreeSlots = 0x004a0890;  // Dirk::CTeam::MissingFreeSlots
constexpr std::uintptr_t kTakePlayer = 0x0049ff00;        // Dirk::CPlayer::TakePlayer
constexpr std::uintptr_t kAddWaitingPlayer = 0x004a0ad0;  // Dirk::CTeam::AddWaitingPlayer
constexpr std::uintptr_t kPlaceWaitingPlayers = 0x004a0af0;  // Dirk::CTeam::PlaceWaitingPlayers
constexpr std::uintptr_t kTeamResize = 0x004382a0;        // WCValSortedVector<CTeam>::resize_clamp_length
constexpr std::uintptr_t kRequestSlotInfos = 0x00437060;  // GameSettings::RequestSlotInfos
constexpr std::uintptr_t kOrderedIntDestroy = 0x00437570;  // ~WCValOrderedVector<int> (unwinding)
constexpr std::uintptr_t kSortedIntDestroy = 0x004143b0;   // ~WCValSortedVector<int> (unwinding)
constexpr std::uintptr_t kVectorBaseDestroy = 0x00423a10;  // the vectors' empty base destructor (unwinding)

constexpr std::uint32_t kInitialCapacity = 10;
constexpr std::uint32_t kGrowBy = 5;
constexpr std::uint32_t kNoRequest = 0xffffffff;
constexpr std::uint32_t kOpenSlot = 0;          // a setup of type 0 (human, no player yet)
constexpr std::uint32_t kFindSlot = 3;          // the sorted vector's find(value*, mode, index*)
constexpr std::uint32_t kFindInsertPosition = 3;  // its mode argument here (probably "where to insert")
constexpr std::uint32_t kTeamBytes = 0x40;      // sizeof(Dirk::CTeam)

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t a, std::uintptr_t b);
using FindFn = std::uint32_t(__fastcall*)(watcom::VectorBase* self, void* edx, const std::uint32_t* value,
                                          std::uint32_t mode, std::int32_t* index);

std::uintptr_t Word(const void* p) {
    return reinterpret_cast<std::uintptr_t>(p);
}

std::uint32_t Call0(std::uintptr_t function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}
std::uint32_t Call1(std::uintptr_t function, std::uintptr_t self, std::uintptr_t a) {
    return reinterpret_cast<Member1>(function)(self, nullptr, a);
}
std::uint32_t Call2(std::uintptr_t function, std::uintptr_t self, std::uintptr_t a, std::uintptr_t b) {
    return reinterpret_cast<Member2>(function)(self, nullptr, a, b);
}

// One of the three int vectors on the original's stack.
struct IntVector {
    watcom::VectorBase v;

    std::uint32_t Length() const { return v.length; }
    std::uint32_t* Data() const { return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(v.data)); }
    // The checked operator[] (the PtrVector index check, the block re-read).
    std::uint32_t& At(std::uint32_t index) {
        const std::uint32_t checked = Call1(kIntIndexCheck, Word(&v), index);
        return Data()[checked];
    }
    void Append(const std::uint32_t* value) { Call2(kInsertAt, Word(&v), v.length, Word(value)); }
    void Free() const {
        if (v.data != 0) {
            msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(v.data)));
        }
    }
};

class Resolver {
public:
    explicit Resolver(GameSettings* self) : self_(self) {}

    std::uint32_t Run();

private:
    watcom::VectorBase* Teams() { return &self_->teams; }
    watcom::VectorBase* Setups() { return reinterpret_cast<watcom::VectorBase*>(&self_->player_setups); }

    // The setup / team at a checked index (the block read after the check).
    std::uintptr_t Setup(std::uint32_t index) {
        const std::uint32_t checked = Call1(kSetupIndexCheck, Word(Setups()), index);
        return Setups()->data + checked * sizeof(DirkPlayer);
    }
    std::uintptr_t Team(std::uint32_t index) {
        const std::uint32_t checked = Call1(kTeamIndexCheck, Word(Teams()), index);
        return Teams()->data + checked * kTeamBytes;
    }

    // The number of ids of `team` (a copy through CTeam::PlayerIds, freed
    // by `destroy`), compared with `index`: index < that number.
    bool HasIdAt(std::uintptr_t team, std::uint32_t index, std::uintptr_t destroy) {
        watcom::VectorBase ids;
        const auto* copy = reinterpret_cast<const watcom::VectorBase*>(
            static_cast<std::uintptr_t>(Call1(kTeamPlayerIds, team, Word(&ids))));
        const bool below = index < copy->length;
        Call0(destroy, Word(&ids));
        return below;
    }

    void WalkTeamIds();             // step 1
    void CollectRequests();         // step 2
    void SortByStamp();             // step 3
    void MovePlayers();             // step 4
    bool MovePlayer(std::uint32_t player, std::uint32_t party, std::uint32_t request);
    void PlaceWaitingPlayers();     // step 5
    void RunWithSetup();            // steps 1 to 6

    GameSettings* self_;
    IntVector players_{};   // A
    IntVector stamps_{};    // B
    IntVector counts_{};    // C
    std::uint32_t changes_ = 0;
};

// Step 1 (0x43617b..0x4361f3): an empty loop over each team's ids.
void Resolver::WalkTeamIds() {
    for (std::uint32_t i = 0; i < self_->teams.length; ++i) {
        for (std::uint32_t j = 0; HasIdAt(Team(i), j, kDestroyIdsSorted); ++j) {
        }
    }
}

// Step 2 (0x4361f5..0x43635b): the players whose request differs from
// their party, with their stamps.
void Resolver::CollectRequests() {
    for (std::uint32_t i = 0; i < self_->player_setups.length; ++i) {
        if (Call0(kRequestedParty, Setup(i)) == kNoRequest) {
            continue;
        }
        const std::uintptr_t first = Setup(i);
        const std::uintptr_t second = Setup(i);
        const std::uint32_t request = Call0(kRequestedParty, second);
        if (Call0(kParty, first) == request) {
            continue;
        }
        players_.Append(&i);
        std::uint32_t stamp = Call0(kRequestStamp, Setup(i));
        std::int32_t position = 0;
        if (stamps_.Length() != 0) {
            const auto* vtable = reinterpret_cast<const FindFn*>(static_cast<std::uintptr_t>(stamps_.v.vtable));
            vtable[kFindSlot](&stamps_.v, nullptr, &stamp, kFindInsertPosition, &position);
        }
        Call2(kInsertAt, Word(&stamps_.v), static_cast<std::uint32_t>(position), Word(&stamp));
        const std::uintptr_t logged = Setup(i);
        const std::uintptr_t loggedParty = Setup(i);
        const std::uint32_t requested = Call0(kRequestedParty, logged);
        const std::uint32_t party = Call0(kParty, loggedParty);
        GameDebugLog(texts::kNetPlayerRequest, i, party, requested);
    }
}

// Step 3 (0x436361..0x43642d): for each stamp in order, its player moved to
// the end of A.
void Resolver::SortByStamp() {
    for (std::uint32_t i = 0; i < stamps_.Length(); ++i) {
        for (std::uint32_t k = 0; k < players_.Length(); ++k) {
            std::uint32_t player = players_.At(k);
            const std::uintptr_t setup = Setup(player);
            const std::uint32_t& stamp = stamps_.At(i);
            if (Call0(kRequestStamp, setup) != stamp) {
                continue;
            }
            if (players_.Length() != 0) {  // (always: k is below it)
                Call1(kRemoveAt, Word(&players_.v), Call1(kIntIndexCheck, Word(&players_.v), k));
            }
            players_.Append(&player);
            break;
        }
    }
}

// Step 4's move (0x436595..0x436754): the player p goes to team `request`.
bool Resolver::MovePlayer(std::uint32_t player, std::uint32_t party, std::uint32_t request) {
    GameDebugLog(texts::kNetPlayerSwitches, player, party, request);
    if (static_cast<std::int32_t>(Call0(kMissingFreeSlots, Team(request))) < 0) {
        // The team has free slots: the player takes its first open setup.
        for (std::uint32_t m = 0; HasIdAt(Team(request), m, kDestroyIds); ++m) {
            watcom::VectorBase ids;
            auto* copy = reinterpret_cast<watcom::VectorBase*>(
                static_cast<std::uintptr_t>(Call1(kTeamPlayerIds, Team(request), Word(&ids))));
            std::uint32_t id = 0;
            framework::UndoOnUnwind(  // state 5
                [&] {
                    const std::uint32_t checked = Call1(kIntIndexCheck, Word(copy), m);
                    id = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(copy->data))[checked];
                },
                [&] { Call0(kSortedIntDestroy, Word(&ids)); });
            Call0(kDestroyIds, Word(&ids));
            if (Call0(kSetupType, Setup(id)) != kOpenSlot) {
                continue;
            }
            const std::uintptr_t from = Setup(player);
            Call1(kTakePlayer, Setup(id), from);
            break;
        }
    } else {
        // No free slot: the player waits in the team.
        alignas(4) std::uint8_t waiting[sizeof(DirkPlayer)];
        Call0(kSetupConstruct, Word(waiting));
        framework::UndoOnUnwind(  // state 6
            [&] {
                Call1(kTakePlayer, Word(waiting), Setup(player));
                Call1(kAddWaitingPlayer, Team(request), Word(waiting));
            },
            [&] { Call0(kSetupDestruct, Word(waiting)); });
        Call0(kSetupDestruct, Word(waiting));
    }
    ++changes_;
    return true;
}

// Step 4 (0x436433..0x4367eb).
void Resolver::MovePlayers() {
    while (players_.Length() != 0) {
        Call1(kResize, Word(&counts_.v), 0);
        counts_.v.length = 0;
        for (std::uint32_t i = 0; i < self_->teams.length; ++i) {
            std::uint32_t missing = Call0(kMissingFreeSlots, Team(i));
            counts_.Append(&missing);
        }
        std::uint32_t i = 0;
        for (; i < players_.Length(); ++i) {
            const std::uint32_t player = players_.At(i);
            const std::uint32_t party = Call0(kParty, Setup(player));
            const std::uint32_t request = Call0(kRequestedParty, Setup(player));
            counts_.At(party) -= 1;
            counts_.At(request) += 1;
            bool fits = true;
            for (std::uint32_t k = 0; k < counts_.Length(); ++k) {
                if (static_cast<std::int32_t>(counts_.At(k)) > 0) {
                    fits = false;
                }
            }
            if (fits) {
                MovePlayer(player, party, request);
                break;
            }
        }
        if (i == players_.Length()) {
            // No player could move: the first one is dropped (index 0
            // through the inlined clamp; never negative in practice).
            if (players_.Length() != 0) {
                const auto last = static_cast<std::int32_t>(players_.Length() - 1);
                Call1(kRemoveAt, Word(&players_.v), static_cast<std::uint32_t>(last < 0 ? last : 0));
            }
        } else if (players_.Length() != 0) {
            // The moved player removed (the inlined removeAt).
            const auto index = static_cast<std::int32_t>(Call1(kIntIndexCheck, Word(&players_.v), i));
            for (std::int32_t j = index; j < static_cast<std::int32_t>(players_.Length() - 1); ++j) {
                players_.Data()[j] = players_.Data()[j + 1];
            }
            players_.v.length -= 1;
            players_.v.filled -= 1;
        }
    }
}

// Step 5 (0x4367f1..0x436962).
void Resolver::PlaceWaitingPlayers() {
    for (std::uint32_t i = 0; i < self_->teams.length; ++i) {
        auto team = [this, i] {
            return InlinedVectorAtResize<kTeamBytes, kTeamResize, false>(Teams(), static_cast<std::int32_t>(i));
        };
        Call0(kPlaceWaitingPlayers, team());
        for (std::uint32_t m = 0;; ++m) {
            IntVector ids;
            const auto* copy = reinterpret_cast<const watcom::VectorBase*>(
                static_cast<std::uintptr_t>(Call1(kTeamPlayerIds, team(), Word(&ids.v))));
            const bool below = m < copy->length;
            framework::UndoOnUnwind([&] { ids.Free(); },  // state 7
                                    [&] { Call0(kVectorBaseDestroy, Word(&ids.v)); });
            if (!below) {
                break;
            }
        }
    }
}

std::uint32_t Resolver::Run() {
    std::uint32_t lock = 0;  // Win32::CLock (one dword)
    Call1(kLockConstruct, Word(&lock), Word(self_));
    framework::UndoOnUnwind(  // state 0
        [&] {
            Call2(kOrderedIntVector, Word(&players_.v), kInitialCapacity, kGrowBy);
            players_.v.vtable = vtables::kWCValOrderedVector_int;
            framework::UndoOnUnwind(  // state 1
                [&] {
                    Call2(kSortedIntVector, Word(&stamps_.v), kInitialCapacity, kGrowBy);
                    stamps_.v.vtable = vtables::kWCValSortedVector_int;
                    framework::UndoOnUnwind(  // state 2
                        [&] {
                            Call2(kOrderedIntVector, Word(&counts_.v), kInitialCapacity, kGrowBy);
                            counts_.v.vtable = vtables::kWCValOrderedVector_int;
                            framework::UndoOnUnwind(  // state 3
                                [&] { RunWithSetup(); },
                                [&] { Call0(kOrderedIntDestroy, Word(&counts_.v)); });
                            framework::UndoOnUnwind([&] { counts_.Free(); },  // state 8
                                                    [&] { Call0(kVectorBaseDestroy, Word(&counts_.v)); });
                        },
                        [&] { Call0(kSortedIntDestroy, Word(&stamps_.v)); });
                    framework::UndoOnUnwind([&] { stamps_.Free(); },  // state 9
                                            [&] { Call0(kVectorBaseDestroy, Word(&stamps_.v)); });
                },
                [&] { Call0(kOrderedIntDestroy, Word(&players_.v)); });
            framework::UndoOnUnwind([&] { players_.Free(); },  // state 10
                                    [&] { Call0(kVectorBaseDestroy, Word(&players_.v)); });
        },
        [&] { Call0(kLockDestroy, Word(&lock)); });
    return Call0(kLockDestroy, Word(&lock));
}

// Steps 1 to 6 with the unused setup (states 3 and 4).
void Resolver::RunWithSetup() {
    alignas(4) std::uint8_t unused[sizeof(DirkPlayer)];  // made and destroyed, never used
    Call0(kSetupConstruct, Word(unused));
    framework::UndoOnUnwind(  // state 4
        [&] {
            WalkTeamIds();
            CollectRequests();
            SortByStamp();
            MovePlayers();
            PlaceWaitingPlayers();
            if (changes_ != 0) {
                Call0(kRequestSlotInfos, Word(self_));
            }
        },
        [&] { Call0(kSetupDestruct, Word(unused)); });
    Call0(kSetupDestruct, Word(unused));
}

}  // namespace

std::uint32_t __fastcall GameSettings_ResolveTeamRequests(GameSettings* self, void* edx);
using ResolveFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx);
S3RE_HOOK(0x004360e0, GameSettings_ResolveTeamRequests, ResolveFn, Original_GameSettings_ResolveTeamRequests,
          GameSettings_ResolveTeamRequests);

// Purpose: On the host, moves the players who asked for another team
// (party) there, oldest request first, as far as the teams' free slots
// allow; players without a free slot wait in the team. Then the waiting
// players get the slots that became free, and the clients are told.
std::uint32_t __fastcall GameSettings_ResolveTeamRequests(GameSettings* self, void*) {
    Resolver resolver(self);
    return resolver.Run();
}

// ---------------------------------------------------------------------------
// Test (scene kit, test/scene.h): the settings at kSettings in the scene,
// 1..4 teams (CTeam records, their id vectors with up to 4 ids in the
// scene) and 0..6 player setups with random parties, requests (-1 often),
// stamps (a small set, so some repeat) and types. The Watcom vector code,
// the getters and the index checks are the real (verified) ones on the
// fake heap; CLock, DirkPlayer's constructor and destructor,
// MissingFreeSlots (a chosen result per call), TakePlayer,
// AddWaitingPlayer, PlaceWaitingPlayers and RequestSlotInfos are recording
// stubs. Compared: EAX, the heap and its calls, the stubs' calls, the
// DebugLog calls, the scene.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kSettings = 0x100;
constexpr std::size_t kTeams = 0x400;      // 4 teams (0x40 each)
constexpr std::size_t kTeamIds = 0x600;    // 4 id blocks (0x20 each)
constexpr std::size_t kSetups = 0x800;     // 6 setups (0xcc each)

std::uint32_t g_missingSeed = 0;
int g_covered[4] = {};  // cases with: an open slot taken, a waiting player added, slot infos requested, a throw

std::uint32_t MissingResult(std::uint32_t self) {
    std::uint32_t h = (g_missingSeed ^ self) * 0x9e3779b1u;
    g_missingSeed = h ^ (h >> 13);
    return static_cast<std::uint32_t>(static_cast<std::int32_t>(g_missingSeed % 5) - 2);
}

void PutVector(std::size_t at, std::uint32_t vtable, std::size_t data, std::uint32_t capacity, std::uint32_t filled,
               std::uint32_t length) {
    scene::Put32(at, vtable);
    scene::Put32(at + 4, 0);
    scene::Put32(at + 8, data == 0 ? 0 : scene::SceneAt(data));
    scene::Put32(at + 0xc, capacity);
    scene::Put32(at + 0x10, filled);
    scene::Put32(at + 0x14, length);
    scene::Put32(at + 0x18, kGrowBy);
}

void Prepare(test::Rng& r) {
    std::uint8_t* s = scene::Current().scene;
    r.Fill(s, scene::kSceneBytes);
    const std::uint32_t teams = 1 + r.Below(4);
    PutVector(kSettings + offsetof(GameSettings, teams), r.Next32(), kTeams, teams, teams, teams);
    for (std::uint32_t t = 0; t < teams; ++t) {
        const std::size_t team = kTeams + kTeamBytes * t;
        const std::uint32_t ids = r.Below(5);
        if (r.Chance(1, 8)) {  // no block
            PutVector(team + offsetof(CTeam, player_ids), vtables::kWCValSortedVector_int, 0, 0, 0, ids);
        } else {
            PutVector(team + offsetof(CTeam, player_ids), vtables::kWCValSortedVector_int, kTeamIds + 0x20 * t, 8,
                      ids, r.Chance(1, 8) ? ids + 1 : ids);
        }
        for (std::uint32_t k = 0; k < 8; ++k) {
            scene::Put32(kTeamIds + 0x20 * t + 4 * k, r.Below(7));
        }
    }
    const std::uint32_t setups = r.Chance(1, 8) ? 0 : 1 + r.Below(6);
    PutVector(kSettings + offsetof(GameSettings, player_setups), r.Next32(), kSetups, 6, 6, setups);
    for (std::uint32_t i = 0; i < 6; ++i) {
        const std::size_t setup = kSetups + sizeof(DirkPlayer) * i;
        const std::uint32_t party = r.Chance(1, 10) ? r.Below(8) : r.Below(teams);
        scene::Put32(setup + offsetof(DirkPlayer, party), party);
        const std::uint32_t request =
            r.Chance(1, 3) ? kNoRequest : (r.Chance(1, 10) ? r.Below(8) : r.Below(teams));
        scene::Put32(setup + offsetof(DirkPlayer, party70), request);
        scene::Put32(setup + offsetof(DirkPlayer, request74), r.Below(5));
        scene::Put32(setup + offsetof(DirkPlayer, type), r.Below(3));
    }
}

int Compare(test::Context& ctx, ResolveFn ours, int cases) {
    const int before = ctx.failures();
    test::CalleeStubs stubs;
    stubs.Install<1, kLockConstruct>();
    stubs.Install<0, kLockDestroy>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x10c4u; });
    stubs.Install<0, kSetupConstruct>();
    stubs.Install<0, kSetupDestruct>();
    stubs.Install<0, kMissingFreeSlots>(
        [](CGameData*, std::uint32_t self, const std::uint32_t*) { return MissingResult(self); });
    stubs.Install<1, kTakePlayer>();
    stubs.Install<1, kAddWaitingPlayer>();
    stubs.Install<0, kPlaceWaitingPlayers>();
    stubs.Install<0, kRequestSlotInfos>();
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        Prepare(fill);
        std::memcpy(initial, scene::Current().scene, sizeof(initial));
        const std::uint32_t seed = fill.Next32();
        scene::RunOptions options;
        options.failAllocation = fill.Chance(1, 10) ? static_cast<int>(fill.Below(12)) : -1;
        auto* const settings = reinterpret_cast<GameSettings*>(scene::ScenePtr(kSettings));
        const scene::Result a = scene::Run(
            initial, options,
            [&] {
                g_missingSeed = seed;
                return Original_GameSettings_ResolveTeamRequests(settings, nullptr);
            },
            &stubs);
        const scene::Result b = scene::Run(
            initial, options,
            [&] {
                g_missingSeed = seed;
                return ours(settings, nullptr);
            },
            &stubs);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "GameSettings::ResolveTeamRequests", i)) {
            break;
        }
        bool seen[3] = {};
        for (const test::StubCall& call : a.stubs) {
            seen[0] |= call.callee == kTakePlayer && call.self >> 24 != 0x57;  // an open slot taken; noqa-style: an address byte
            seen[1] |= call.callee == kAddWaitingPlayer;
            seen[2] |= call.callee == kRequestSlotInfos;
        }
        for (int k = 0; k < 3; ++k) {
            g_covered[k] += seen[k] ? 1 : 0;
        }
        g_covered[3] += a.caught.threw ? 1 : 0;
    }
    return ctx.failures() - before;
}

// Wrong: the newest request first (the stamps' order reversed).
std::uint32_t __fastcall WrongResolve(GameSettings* self, void* edx) {
    auto* setups = reinterpret_cast<DirkPlayer*>(static_cast<std::uintptr_t>(
        reinterpret_cast<watcom::VectorBase*>(&self->player_setups)->data));
    std::uint32_t saved[6];
    for (std::uint32_t i = 0; i < 6; ++i) {
        saved[i] = setups[i].request74;
        setups[i].request74 = 10 - setups[i].request74;
    }
    const std::uint32_t result = GameSettings_ResolveTeamRequests(self, edx);
    for (std::uint32_t i = 0; i < 6; ++i) {
        setups[i].request74 = saved[i];
    }
    return result;
}

}  // namespace

S3RE_TEST(GameSettingsTeamRequests_MatchOriginal) {
    std::memset(g_covered, 0, sizeof(g_covered));
    S3RE_EXPECT_EQ(Compare(ctx, &GameSettings_ResolveTeamRequests, 3000), 0);
    // Every kind of move happens in some cases, and nothing throws.
    if (!S3RE_EXPECT(g_covered[0] > 100 && g_covered[1] > 100 && g_covered[2] > 100)) {
        ctx.Fail(__FILE__, __LINE__, "  covered: open slot %d, waiting %d, slot infos %d", g_covered[0], g_covered[1],
                 g_covered[2]);
    }
    S3RE_EXPECT_EQ(g_covered[3], 0);
}

S3RE_TEST(GameSettingsTeamRequests_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongResolve, 3000) > 0);
}

}  // namespace s3re::game
