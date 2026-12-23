// A team's player slots in the game setup (Dirk::CTeam, Dirk\nethelp.cpp's
// unit; layout in game_teams.cpp / game_settings_layout.h: the ids of the
// team's player setups at +0x08, a WCValSortedVector<int>, and the players
// waiting for a slot at +0x24, a WCValOrderedVector<Dirk::CPlayer> of
// 0xcc-byte DirkPlayer elements). wip/dialog-r12. All thiscall. A
// setup's type (+0x5c, the folded getter 0x49f350): 0 human (a free slot
// for a waiting player), 1 the local player, 2 computer. The setups are
// looked up with GameSettings::PlayerSetup 0x4351e0 on the game settings
// (0x7a7a18).
//
// The id vector is read through inlined variants of the Watcom checked
// operator[] (list_view_access.h): "bare" (resize 0x429a00, length clamped
// to 1), "ordered" (no clamp; the id vector's resize 0x437fe0, the player
// vector's 0x438070) and the one that grows an empty vector inline
// (InlineIndexNewBlock).
//
// Dirk::CTeam::MissingFreeSlots (0x004a0890, our name): () -> the waiting
//   players (+0x38) plus the setups whose type is not 0, minus the ids
//   (length re-read at the end; 32-bit). Index check "bare".
// Dirk::CTeam::FitsPlayerCounts (0x004a0950, our name): (minHumans,
//   maxHumans, minComputers, maxComputers) ret 0x10: counts the setups of
//   type 0 or 1 (humans) and 2 (computers) (index check with the inline
//   growth); false when humans < minHumans, or maxHumans is not -1 and
//   humans > it, or computers < minComputers, or maxComputers is not -1
//   and computers > it (all signed). AL = the answer; EAX's upper bytes are
//   maxComputers's (the register the original reused).
//   GameSettings::TeamLayoutKind 0x436b90 classifies the teams with it.
// Dirk::CTeam::AddWaitingPlayer (0x004a0ad0, our name): (const CPlayer&)
//   ret 4: the player vector's insertAt 0x4379e0(length, player). EAX =
//   its.
// Dirk::CTeam::PlaceWaitingPlayers (0x004a0af0, our name): () for each
//   waiting player (index j, the length re-read through the team): the
//   first id whose setup has type 0 (index check "ordered", resize
//   0x437fe0; none: the id count), then that setup takes the player
//   (0x49ff00(player j (ordered, 0x438070), the setup of id (bare))); then
//   the player vector resize(0) 0x437820 and length 0. EAX = resize's.

#include "game/call.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/ui/list_view_access.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "test/difftest.h"
#include "game/ui/game_settings_layout.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// The functions called here.
namespace s3re::game {
std::uint32_t __fastcall PlayerVector_Resize(PlayerSetupVector* self, void*, std::uint32_t n);  // 0x437820
std::uint32_t __fastcall PlayerVector_ResizeClampLength(PlayerSetupVector* self, void*, std::uint32_t n);  // 0x438070
}  // namespace s3re::game
namespace s3re::watcom {
struct VectorBase;
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberDword5C(void* self, void*);
// ui/game_settings_vectors.cpp
std::uint32_t __fastcall PlayerVector_InsertAt(PlayerSetupVector* self, void*, std::int32_t index, const DirkPlayer* value);

namespace {

using namespace ui::list_view;  // NOLINT: Field, CallAt, InlineIndex, InlineIndexNewBlock, the vector offsets

S3RE_CODE_CONSTANT std::uintptr_t kPlayerSetup = S3RE_CODE(0x004351e0, GameSettings_PlayerSetup);        // GameSettings::PlayerSetup (ours)
constexpr std::uintptr_t kSetupType = 0x0049f350;          // DirkPlayer's type getter (folded, ours)
S3RE_CODE_CONSTANT std::uintptr_t kIdVectorResize = S3RE_CODE(0x00429a00, PtrVector_Resize);     // watcom::PtrVector::resize (ours)
S3RE_CODE_CONSTANT std::uintptr_t kIdVectorResize2 = S3RE_CODE(0x00437fe0, PtrVector_ResizeClampLength);    // watcom::PtrVector::resize_437fe0 (ours)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerVectorResizeClamp = S3RE_CODE(0x00438070, PlayerVector_ResizeClampLength);  // WCValOrderedVector<CPlayer>::resize_clamp_length (ours)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerVectorResize = S3RE_CODE(0x00437820, PlayerVector_Resize);  // WCValOrderedVector<CPlayer>::resize (ours)
constexpr std::uintptr_t kPlayerVectorInsertAt = 0x004379e0;  // WCValOrderedVector<CPlayer>::insertAt (ours)
S3RE_CODE_CONSTANT std::uintptr_t kSetupTakePlayer = S3RE_CODE(0x0049ff00, DirkPlayer_TakePlayer);    // Dirk::CPlayer::TakePlayer (r18-part5)

constexpr std::int32_t kNoMaximum = -1;

enum SetupType : std::uint32_t {
    kHumanSlot = 0,
    kLocalPlayer = 1,
    kComputer = 2,
};

// The id at `index` of a team's player ids.
std::int32_t IdAt(const watcom::VectorBase& ids, std::uint32_t index) {
    return static_cast<const std::int32_t*>(ids.data)[index];
}

DirkPlayer* SetupOf(std::int32_t id) {
    return g_gameSettings.get().PlayerSetup(id);
}

std::uint32_t TypeOf(std::int32_t id) {
    return SetupOf(id)->Type();
}

}  // namespace

using AddFn = std::uint32_t(__fastcall*)(s3re::game::CTeam* self, void* edx, std::uint32_t player);
using PlaceFn = std::uint32_t(__fastcall*)(s3re::game::CTeam* self, void* edx);

// Purpose: How many of a team's waiting players find no free (human) slot
// in the team (negative: slots left over); probably used when players
// switch teams in the game setup.
std::int32_t __fastcall CTeam_MissingFreeSlots(CTeam* self, void*) {
    watcom::VectorBase& ids = *self->player_ids->Plain();
    std::uint32_t count = self->players->length;
    for (std::uint32_t i = 0; i < ids.length; ++i) {
        const std::uint32_t index = InlineIndex(ids, static_cast<std::int32_t>(i),
                                                S3RE_CALL(kIdVectorResize, watcom::PtrVector_Resize), Resize::kBare);
        if (TypeOf(IdAt(ids, index)) != kHumanSlot) {
            ++count;
        }
    }
    return static_cast<std::int32_t>(count - ids.length);
}

// Purpose: Whether a team's humans and computers are within the given
// bounds (the team layouts of the game setup).
std::uint32_t __fastcall CTeam_FitsPlayerCounts(CTeam* self, void*, std::int32_t minHumans,
                                                std::int32_t maxHumans, std::int32_t minComputers,
                                                std::int32_t maxComputers) {
    watcom::VectorBase& ids = *self->player_ids->Plain();
    std::int32_t humans = 0;
    std::int32_t computers = 0;
    for (std::uint32_t i = 0; i < ids.length; ++i) {
        const std::uint32_t index = InlineIndexNewBlock(ids, static_cast<std::int32_t>(i));
        const std::uint32_t type = TypeOf(IdAt(ids, index));
        if (type == kLocalPlayer || type == kHumanSlot) {
            ++humans;
        } else if (type == kComputer) {
            ++computers;
        }
    }
    bool fits = true;
    if (humans < minHumans) {
        fits = false;
    }
    if (maxHumans != kNoMaximum && humans > maxHumans) {
        fits = false;
    }
    if (computers < minComputers) {
        fits = false;
    }
    if (maxComputers != kNoMaximum && computers > maxComputers) {
        fits = false;
    }
    return (static_cast<std::uint32_t>(maxComputers) & 0xffffff00u) | (fits ? 1u : 0u);
}

// Purpose: Puts a player on a team's waiting list (team changes in the
// game setup).
void __fastcall CTeam_AddWaitingPlayer(CTeam* self, void*, const DirkPlayer* player) {
    PlayerSetupVector& players = *self->players;
    S3RE_CALL(kPlayerVectorInsertAt, PlayerVector_InsertAt)(&players,
                                                                   nullptr, players.length,
                                                                   player);
}

// Purpose: Moves a team's waiting players into its free (human) slots,
// then empties the waiting list.
void __fastcall CTeam_PlaceWaitingPlayers(CTeam* self, void*) {
    watcom::VectorBase& ids = *self->player_ids->Plain();
    PlayerSetupVector& players = *self->players;
    for (std::uint32_t j = 0; j < players.length; ++j) {
        std::uint32_t slot = 0;
        for (; slot < ids.length; ++slot) {
            const std::uint32_t index =
                InlineIndex(ids, static_cast<std::int32_t>(slot),
                            S3RE_CALL(kIdVectorResize2, watcom::PtrVector_ResizeClampLength), Resize::kOrdered);
            if (TypeOf(IdAt(ids, index)) == kHumanSlot) {
                break;
            }
        }
        const std::uint32_t player =
            InlineIndex(players, static_cast<std::int32_t>(j),
                        S3RE_CALL(kPlayerVectorResizeClamp, PlayerVector_ResizeClampLength), Resize::kOrdered);
        const std::uint32_t id = InlineIndex(ids, static_cast<std::int32_t>(slot),
                                             S3RE_CALL(kIdVectorResize, watcom::PtrVector_Resize), Resize::kBare);
        DirkPlayer* const waiting = players.Elements() + player;
        SetupOf(IdAt(ids, id))->TakePlayer(waiting);
    }
    S3RE_CALL(kPlayerVectorResize, PlayerVector_Resize)(&players, nullptr, 0);
    players.length = 0;
}

using CountFn = decltype(&CTeam_MissingFreeSlots);
S3RE_HOOK(0x004a0890, CTeam_MissingFreeSlots, CountFn, Original_CTeam_MissingFreeSlots, CTeam_MissingFreeSlots);
using FitsFn = decltype(&CTeam_FitsPlayerCounts);
S3RE_HOOK(0x004a0950, CTeam_FitsPlayerCounts, FitsFn, Original_CTeam_FitsPlayerCounts, CTeam_FitsPlayerCounts);
S3RE_HOOK(0x004a0ad0, CTeam_AddWaitingPlayer, decltype(&CTeam_AddWaitingPlayer), Original_CTeam_AddWaitingPlayer, CTeam_AddWaitingPlayer);
S3RE_HOOK(0x004a0af0, CTeam_PlaceWaitingPlayers, decltype(&CTeam_PlaceWaitingPlayers), Original_CTeam_PlaceWaitingPlayers,
          CTeam_PlaceWaitingPlayers);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the team at kThis, both vectors with
// the fake vtable (slot 1 recorded), data in the buffer, lengths small or
// empty, capacity 0 sometimes; every
// callee a recording stub: PlayerSetup returns an address in the buffer by
// the id, the type getter a type by its hash, resizes succeed or fail by
// hash, operator new a block in the buffer or null.
// ---------------------------------------------------------------------------

namespace {

namespace team {
constexpr std::int32_t kIds = 0x08;
constexpr std::int32_t kPlayers = 0x24;
}  // namespace team

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kIdData = 0x2000;
constexpr std::size_t kPlayerData = 0x2100;
constexpr std::size_t kSetups = 0x2800;
constexpr std::size_t kNewBlock = 0x2f00;
constexpr std::uint32_t kOperatorNew = 0x0061efb9;
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    std::uint32_t hash = call.callee * 2654435761u ^ call.self;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    const std::uintptr_t base = kit::Current().base;
    if (call.callee == kPlayerSetup) {
        return static_cast<std::uint32_t>(base + kSetups + 0x10 * (raw[0] % 16));
    }
    if (call.callee == kSetupType) {
        static const std::uint32_t kTypes[] = {0, 0, 1, 2, 2, 3};
        return kTypes[(hash >> 7) % 6];
    }
    if (call.callee == kIdVectorResize || call.callee == kIdVectorResize2 || call.callee == kPlayerVectorResizeClamp) {
        return (hash >> 5) % 3 == 0 ? 0 : 1;
    }
    if (call.callee == kOperatorNew) {
        return (hash >> 9) % 4 == 0 ? 0 : static_cast<std::uint32_t>(base + kNewBlock);
    }
    return hash ^ (hash >> 11);
}

std::uint32_t Count(test::Rng& r) {
    return r.Chance(1, 5) ? 0 : r.Below(6);  // the loops count from 0: no negative indices
}

void Vector(test::Rng& r, std::uint8_t* b, std::size_t at, std::size_t data) {
    kit::FakeObject(b, at);
    kit::Link(b, at + off::kVectorData, data);
    kit::Put(b, at + off::kVectorCapacity, r.Chance(1, 2) ? 0 : r.Below(8));
    kit::Put(b, at + off::kVectorFilled, r.Chance(1, 6) ? r.Next32() : r.Below(4));
    kit::Put(b, at + off::kVectorLength, Count(r));
}

void SetUp(test::Rng& r, std::uint8_t* b) {
    Vector(r, b, kThis + team::kIds, kIdData);
    Vector(r, b, kThis + team::kPlayers, kPlayerData);
    for (std::size_t k = 0; k < 8; ++k) {
        kit::Put(b, kIdData + 4 * k, r.Below(40));
    }
}

std::int32_t Bound(test::Rng& r) {
    return r.Chance(1, 4) ? kNoMaximum : static_cast<std::int32_t>(r.Range(-1, 5));
}

struct Members {
    CountFn missing = &CTeam_MissingFreeSlots;
    FitsFn fits = &CTeam_FitsPlayerCounts;
    AddFn add = test::AnyFunction(&CTeam_AddWaitingPlayer);
    PlaceFn place = test::AnyFunction(&CTeam_PlaceWaitingPlayers);
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kPlayerSetup, 1>()
        .This<kSetupType, 0>()
        .This<kIdVectorResize, 1>()
        .This<kIdVectorResize2, 1>()
        .This<kPlayerVectorResizeClamp, 1>()
        .This<kPlayerVectorResize, 1>()
        .This<kPlayerVectorInsertAt, 2>()
        .This<kSetupTakePlayer, 1>()
        .Cdecl<kOperatorNew, 1>()
        .Cdecl<kOperatorDelete, 1>();
    kit::Compare(
        ctx, "MissingFreeSlots", cases, SetUp,
        [](std::uintptr_t base, test::Rng&) {
            return static_cast<std::uint32_t>(Original_CTeam_MissingFreeSlots(reinterpret_cast<s3re::game::CTeam*>(base + kThis), nullptr));
        },
        [&](std::uintptr_t base, test::Rng&) { return static_cast<std::uint32_t>(ours.missing(reinterpret_cast<s3re::game::CTeam*>(base + kThis), nullptr)); },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "FitsPlayerCounts", cases, SetUp,
        [](std::uintptr_t base, test::Rng& r) {
            const std::int32_t a = Bound(r), b = Bound(r), c = Bound(r), d = Bound(r);
            return Original_CTeam_FitsPlayerCounts(reinterpret_cast<s3re::game::CTeam*>(base + kThis), nullptr, a, b, c, d);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::int32_t a = Bound(r), b = Bound(r), c = Bound(r), d = Bound(r);
            return ours.fits(reinterpret_cast<s3re::game::CTeam*>(base + kThis), nullptr, a, b, c, d);
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "AddWaitingPlayer", cases, SetUp,
        [](std::uintptr_t base, test::Rng&) {
            return Original_CTeam_AddWaitingPlayer(reinterpret_cast<s3re::game::CTeam*>(base + kThis), nullptr, reinterpret_cast<const DirkPlayer*>(base + 0x3000));
        },
        [&](std::uintptr_t base, test::Rng&) {
            return ours.add(reinterpret_cast<s3re::game::CTeam*>(base + kThis), nullptr, static_cast<std::uint32_t>(base + 0x3000));
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "PlaceWaitingPlayers", cases, SetUp,
        [](std::uintptr_t base, test::Rng&) { return Original_CTeam_PlaceWaitingPlayers(reinterpret_cast<s3re::game::CTeam*>(base + kThis), nullptr); },
        [&](std::uintptr_t base, test::Rng&) { return ours.place(reinterpret_cast<s3re::game::CTeam*>(base + kThis), nullptr); }, 0xffffffffu, &Effect);
}

std::int32_t __fastcall WrongMissing(CTeam* self, void* edx) { return CTeam_MissingFreeSlots(self, edx) + 1; }
std::uint32_t __fastcall WrongFits(CTeam* self, void* edx, std::int32_t a, std::int32_t b, std::int32_t c,
                                   std::int32_t /*d*/) {
    return CTeam_FitsPlayerCounts(self, edx, a, b, c, kNoMaximum);  // no computer maximum
}
std::uint32_t __fastcall WrongAdd(std::uintptr_t self, void* edx, std::uint32_t player) {
    const std::uintptr_t players = self + team::kPlayers;
    (void)edx;
    return CallAt<Thiscall2>(kPlayerVectorInsertAt)(players, nullptr, 0, player);  // at the front
}
std::uint32_t __fastcall WrongPlace(CTeam* self, void* edx) {
    CTeam_PlaceWaitingPlayers(self, edx);
    const std::uint32_t eax = 0;
    Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self) + team::kPlayers, off::kVectorLength) = 1;
    return eax;
}

}  // namespace

S3RE_TEST(GameTeamSlots_MatchOriginal) { CompareAll(ctx, Members{}, 1500); }

S3RE_TEST(GameTeamSlots_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 4; ++k) {
        Members wrong;
        switch (k) {
        case 0: wrong.missing = test::AnyFunction(reinterpret_cast<CTeam*>(&WrongMissing)); break;
        case 1: wrong.fits = &WrongFits; break;
        case 2: wrong.add = test::AnyFunction(&WrongAdd); break;
        default: wrong.place = &WrongPlace; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 300);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong member %d not caught", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
