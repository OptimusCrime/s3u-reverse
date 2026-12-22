// Constructors and destructors of the game settings' vectors: player setups
// (Dirk::CPlayer, our DirkPlayer) and teams (Dirk::CTeam). What they do:
// watcom/vector_lifetime.h.
//
// Destructors of vectors whose elements are destroyed by a direct call of
// their destructor (~DirkPlayer 0x49ec80, ~CTeam 0x4a04d0):
//   0x004141a0 WCValOrderedVector<Dirk::CPlayer>, 0x004a11a0 and 0x004146d0 the same body.
//   0x004a11a0 WCValOrderedVector<Dirk::CPlayer> (the same body)
//   0x004146d0 WCBareVectorBase<Dirk::CPlayer> (the same body)
//   0x00414240 WCValSortedVector<Dirk::CTeam>.
// (capacity) constructors, the bare part only; element size, T:
//   0x00437c90 64  CTeam
//   0x004377a0 204  CPlayer

#include "game/call.h"
#include "game/class_types.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_lifetime.h"
#include "watcom/vector_lifetime_test_support.h"

#include <cstdint>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
struct CTeam;
void __fastcall DirkPlayer_Destruct(s3re::game::DirkPlayer* self, void* edx);      // framework/framework_helpers.cpp
void __fastcall CTeam_Destroy(CTeam* self, void* edx);  // ui/game_teams.cpp
}  // namespace s3re::game

namespace s3re::watcom {

namespace vt = game::vtables;

namespace {

constexpr std::uintptr_t kDestroyPlayer = 0x0049ec80;  // Dirk::CPlayer::~CPlayer (ours)
constexpr std::uint32_t kPlayerSize = 0xcc;

std::uint32_t DestroyPlayerVector(VectorBase* self) {
    return DestroyVector(self, vt::kWCBareVectorBase_CPlayer, vt::kWCExcept, kPlayerSize, [](void* player) {
        static_cast<s3re::game::DirkPlayer*>(player)->Destruct();
    });
}

constexpr std::uintptr_t kDestroyTeam = 0x004a04d0;  // Dirk::CTeam::~CTeam (ours)
constexpr std::uint32_t kTeamSize = 0x40;

std::uint32_t DestroyTeamVector(VectorBase* self) {
    return DestroyVector(self, vt::kWCBareVectorBase_CTeam, vt::kWCExcept, kTeamSize, [](void* team) {
        S3RE_CALL(kDestroyTeam, game::CTeam_Destroy)(static_cast<game::CTeam*>(team), nullptr);
    });
}

}  // namespace

// Purpose: Destructors of the vectors of player setups and the game settings'
// sorted vector of teams: destroy each element, then free the block.
std::uint32_t __fastcall VectorDestructor_4141a0(VectorBase* self, void*) {
    return DestroyPlayerVector(self);
}
std::uint32_t __fastcall VectorDestructor_4a11a0(VectorBase* self, void*) {
    return DestroyPlayerVector(self);
}
std::uint32_t __fastcall VectorDestructor_4146d0(VectorBase* self, void*) {
    return DestroyPlayerVector(self);
}
std::uint32_t __fastcall VectorDestructor_414240(VectorBase* self, void*) {
    return DestroyTeamVector(self);
}

// Purpose: Constructors of the bare part of the vectors of player setups and
// teams; the derived constructors inlined around them set the rest.
VectorBase* __fastcall BareVectorConstructor_437c90(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVector(self, capacity, 64, vt::kWCBareVectorBase_CTeam);
}
VectorBase* __fastcall BareVectorConstructor_4377a0(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVector(self, capacity, 204, vt::kWCBareVectorBase_CPlayer);
}

S3RE_HOOK(0x004141a0, VectorDestructor_4141a0, decltype(&VectorDestructor_4141a0), Original_VectorDestructor_4141a0,
          VectorDestructor_4141a0);
S3RE_HOOK(0x004a11a0, VectorDestructor_4a11a0, decltype(&VectorDestructor_4a11a0), Original_VectorDestructor_4a11a0,
          VectorDestructor_4a11a0);
S3RE_HOOK(0x004146d0, VectorDestructor_4146d0, decltype(&VectorDestructor_4146d0), Original_VectorDestructor_4146d0,
          VectorDestructor_4146d0);
S3RE_HOOK(0x00414240, VectorDestructor_414240, decltype(&VectorDestructor_414240), Original_VectorDestructor_414240,
          VectorDestructor_414240);
S3RE_HOOK(0x00437c90, BareVectorConstructor_437c90, decltype(&BareVectorConstructor_437c90),
          Original_BareVectorConstructor_437c90,
          BareVectorConstructor_437c90);
S3RE_HOOK(0x004377a0, BareVectorConstructor_4377a0, decltype(&BareVectorConstructor_4377a0),
          Original_BareVectorConstructor_4377a0,
          BareVectorConstructor_4377a0);

#if S3RE_WITH_TESTS
namespace {

std::uint32_t __fastcall WrongPlayerDestructor(VectorBase* self, void*) {
    --self->filled;  // one element fewer
    const std::uint32_t result = DestroyPlayerVector(self);
    ++self->filled;
    return result;
}
VectorBase* __fastcall WrongBareConstructor(VectorBase* self, void* edx, std::uint32_t capacity) {
    BareVectorConstructor_437c90(self, edx, capacity);
    self->unk04 = 1;
    return self;
}

}  // namespace

S3RE_TEST(WatcomVectorsSettings_MatchOriginal) {
    for (const DestructorPair& pair : std::initializer_list<DestructorPair>{
             {Original_VectorDestructor_4141a0, &VectorDestructor_4141a0, 0x4141a0},
             {Original_VectorDestructor_4a11a0, &VectorDestructor_4a11a0, 0x4a11a0},
             {Original_VectorDestructor_4146d0, &VectorDestructor_4146d0, 0x4146d0},
             {Original_VectorDestructor_414240, &VectorDestructor_414240, 0x414240},
         }) {
        if (!CompareDestructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const BareConstructorPair& pair : std::initializer_list<BareConstructorPair>{
             {Original_BareVectorConstructor_437c90, &BareVectorConstructor_437c90, 0x437c90},
             {Original_BareVectorConstructor_4377a0, &BareVectorConstructor_4377a0, 0x4377a0},
         }) {
        if (!CompareBareConstructors(ctx, pair, 300)) {
            return;
        }
    }
}
S3RE_TEST(WatcomVectorsSettings_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareDestructors(probe, {Original_VectorDestructor_4141a0, &WrongPlayerDestructor, 0x4141a0}, 50);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareBareConstructors(probe, {Original_BareVectorConstructor_437c90, &WrongBareConstructor, 0x437c90}, 50);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
