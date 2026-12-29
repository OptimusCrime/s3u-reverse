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
#include "hooks.h"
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

}  // namespace s3re::game
