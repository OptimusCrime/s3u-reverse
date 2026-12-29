// The teams of a game's setup (Dirk::CTeam, RTTI name; 0x40 bytes, in a
// WCValSortedVector<Dirk::CTeam> of the game settings) and the comparison
// operators the Watcom vectors of teams and players use (Dirk\nethelp.cpp's
// unit). All thiscall.
//
// Layout (Dirk::CTeam):
//   +0x00 id (-1 from the default constructor; the sort key)
//   +0x04 (not touched here)
//   +0x08 WCValSortedVector<int> (vtable 0x655a0c; capacity 10, grow 5)
//   +0x24 WCValOrderedVector<Dirk::CPlayer> (vtable 0x656b6c; capacity 10,
//         grow 5; elements are our DirkPlayer, 0xcc bytes)
//
// Dirk::CTeam::CTeam (0x004a0200): () -> this: id = -1, then the two
//   vectors as above (operator new(40), then operator new(2040)).
// Dirk::CTeam::CTeam_id (0x004a02d0): (id) ret 4 -> this: the same with
//   the given id.
// Dirk::CTeam::~CTeam (0x004a04d0): the player vector's destructor inlined
//   (vtable 0x655a50; if it has a block: ~DirkPlayer 0x49ec80 on each
//   filled element, operator delete; vtable WCExcept), then the int
//   vector's (vtable 0x655a5c; operator delete of its block; WCExcept).
//   EAX = the int vector's operator delete's, or 0 without a block.
// Dirk::CTeam::operator< (0x004a05a0): (other*) ret 4 -> AL = id < other's
//   id (signed). The rest of EAX is this team's id (the `mov al, cl` keeps
//   it); the one caller (0x437559, WCValSortedVector<CTeam>) masks AL.
// Dirk::CTeam::PlayerIds (0x004a07b0): (result*) ret 4 -> result: a copy of
//   the int vector at +8 (watcom::CopyVector, vtable WCValSortedVector<int>,
//   the ints copied); EAX = result. Called by the game settings
//   (0x4360e0) and the game launch dialog (PlayerIdForRow).
// Dirk::CPlayer::operator== (0x0049f100; Dirk::CPlayer): (other*) ret 4
//   -> AL = (+0x10 == other's +0x10); the rest of EAX is this +0x10. The
//   one caller (0x437539) masks AL.

#include "game/call.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_helpers.cpp

namespace {

using Team = CTeam;

constexpr std::int32_t kNoId = -1;
constexpr std::uintptr_t kDestroyPlayer = 0x0049ec80;  // Dirk::CPlayer::~CPlayer (ours)

void ConstructMembers(Team* team) {
    ::new (team->player_ids.get()) watcom::WCValSortedVector<int>();  // (10, 5)
    ::new (team->players.get()) PlayerSetupVector();                  // (10, 5)
}

// EAX of the byte-returning comparisons: the low byte replaced in `upper`.
std::uint32_t WithLowByte(std::uint32_t upper, bool value) {
    return (upper & 0xFFFFFF00u) | (value ? 1u : 0u);
}

}  // namespace

using TeamDestructorFn = std::uint32_t(__fastcall*)(Team* self, void* edx);

// Purpose: Default constructor of a team of the game setup (no id yet,
// empty player lists).
Team* __fastcall CTeam_Construct(Team* self, void*) {
    self->id = kNoId;
    ConstructMembers(self);
    return self;
}

// Purpose: Constructor of a team with the given id (the game settings
// create one per team when a game is set up or loaded).
Team* __fastcall CTeam_ConstructId(Team* self, void*, std::int32_t id) {
    self->id = id;
    ConstructMembers(self);
    return self;
}

// Purpose: Destructor of a team: destroys its player setups and frees both
// lists.
void __fastcall CTeam_Destroy(Team* self, void*) {
    watcom::DestroyInPlace(self->players.get());
    watcom::DestroyInPlace(self->player_ids.get());
}

// Purpose: Orders teams by id (the sorted vector of teams).
std::uint32_t __fastcall CTeam_Less(const Team* self, void*, const Team* other) {
    return WithLowByte(static_cast<std::uint32_t>(self->id), self->id < other->id);
}

// Purpose: Equality of two player setups (by their +0x10 value), for the
// vector of player setups' searches.
std::uint32_t __fastcall DirkPlayer_Equal(const DirkPlayer* self, void*, const DirkPlayer* other) {
    return WithLowByte(self->value10, self->value10 == other->value10);
}

// Purpose: Gives a copy of a team's list of player ids (probably; the
// game launch dialog and the settings read it).
watcom::WCValSortedVector<int>* __fastcall CTeam_PlayerIds(const Team* self, void*,
                                                          watcom::WCValSortedVector<int>* result) {
    return ::new (static_cast<void*>(result)) watcom::WCValSortedVector<int>(*self->player_ids);
}

using TeamPlayerIdsFn = decltype(&CTeam_PlayerIds);
S3RE_HOOK(0x004a07b0, CTeam_PlayerIds, TeamPlayerIdsFn, Original_CTeam_PlayerIds, CTeam_PlayerIds);
using TeamFn = decltype(&CTeam_Construct);
S3RE_HOOK(0x004a0200, CTeam_Construct, TeamFn, Original_CTeam_Construct, CTeam_Construct);
using TeamIdFn = decltype(&CTeam_ConstructId);
S3RE_HOOK(0x004a02d0, CTeam_ConstructId, TeamIdFn, Original_CTeam_ConstructId, CTeam_ConstructId);
S3RE_HOOK(0x004a04d0, CTeam_Destroy, decltype(&CTeam_Destroy), Original_CTeam_Destroy, CTeam_Destroy);
using TeamLessFn = decltype(&CTeam_Less);
S3RE_HOOK(0x004a05a0, CTeam_Less, TeamLessFn, Original_CTeam_Less, CTeam_Less);
using PlayerEqualFn = decltype(&DirkPlayer_Equal);
S3RE_HOOK(0x0049f100, DirkPlayer_Equal, PlayerEqualFn, Original_DirkPlayer_Equal, DirkPlayer_Equal);

}  // namespace s3re::game
