// CNetThread::MinActivePlayerStep (0x0046dc60; was Net_sub_46dc60;
// Dirk\Net.cpp, wip/r18-part4). thiscall () ret 0. Callers:
// CNetThread::PlayEventsFromFile, Net_sub_46b270, 0x46c8d0, 0x46d610.
//
// A local WCValVector<int> (0x4376b0(10, 5), vtable 0x655a0c) is assigned
// the game settings' player ids of type 1 (SortedPlayerIdsOfType1 0x434cd0
// into a temporary; unless it is the local itself: resize 0x429a00(0), on
// success a non-zero length set to 0, then assign 0x463ab0); the temporary
// destroyed (vtable 0x6559f8 WCVectorBase<int>, then 0x414590). Then for
// each id (operator[]'s check 0x428ee0 for the first read, inlined for the
// two others) whose player_active byte (+0x23d) is set: the smallest
// player_steps (+0x1d4) entry (unsigned; start -1). The local destroyed
// the same way. EAX: the smallest step, -1 for none.
//
// The inlined operator[] paths for an index outside 0 .. length - 1 (the
// empty vector's resize(1) 0x437fe0, the clamp) are left out: the loop
// index is always inside (length below 0x80000000).

#include "game/call.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall WCIntVector_Destroy(void* self, void*);  // game/framework/framework_small.cpp
std::uint32_t __fastcall WCIntVector_Construct(void* self, void*, std::uint32_t capacity,
                                               std::uint32_t b);  // game/framework/framework_small.cpp
watcom::VectorBase* __fastcall GameSettings_SortedPlayerIdsOfType1(
    ::s3re::game::GameSettings* self, void*, watcom::VectorBase* result);  // game/ui/game_settings_ids.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall DwordVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                            const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using net::NetThread;
using watcom::VectorBase;

constexpr std::uintptr_t kIntVectorConstruct = 0x004376b0;  // WCValVector<int>(capacity, grow) (verified)
constexpr std::uintptr_t kSortedPlayerIds = 0x00434cd0;     // GameSettings::SortedPlayerIdsOfType1(result)
constexpr std::uintptr_t kIntVectorResize = 0x00429a00;     // resize (verified)
constexpr std::uintptr_t kIntVectorAssign = 0x00463ab0;     // DwordVector_Assign (verified)
constexpr std::uintptr_t kIntVectorDestroy = 0x00414590;    // ~WCBareVectorBase<int> (verified)
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;          // operator[]'s index check (verified)
constexpr std::uint32_t kIdsCapacity = 10;
constexpr std::uint32_t kIdsGrow = 5;
constexpr std::uint32_t kNoStep = 0xFFFFFFFFu;


std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

void DestroyIds(VectorBase* ids) {
    ids->vtable = vtables::kWCVectorBase_int;
    S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy)(ids, nullptr);
}

}  // namespace

std::uint32_t __fastcall CNetThread_MinActivePlayerStep(NetThread* self, void* edx);
using MinStepFn = decltype(&CNetThread_MinActivePlayerStep);

S3RE_HOOK(0x0046dc60, CNetThread_MinActivePlayerStep, MinStepFn, Original_CNetThread_MinActivePlayerStep,
          CNetThread_MinActivePlayerStep);

// Purpose: The lowest step any active network player has reached (the
// lockstep's limit for how far the game may run).
std::uint32_t __fastcall CNetThread_MinActivePlayerStep(NetThread* self, void*) {
    VectorBase ids;
    S3RE_CALL(kIntVectorConstruct, WCIntVector_Construct)(&ids, nullptr, kIdsCapacity, kIdsGrow);
    ids.vtable = vtables::kWCValSortedVector_int;
    VectorBase fetched;  // filled by the callee
    const std::uint32_t from = Word(S3RE_CALL(kSortedPlayerIds, GameSettings_SortedPlayerIdsOfType1)(
        reinterpret_cast<GameSettings*>(
            static_cast<std::uintptr_t>(static_cast<std::uint32_t>(g_gameSettings.address()))),
        nullptr, reinterpret_cast<watcom::VectorBase*>(&fetched)));
    if (Word(&ids) != from) {
        if (S3RE_CALL(kIntVectorResize, watcom::PtrVector_Resize)(reinterpret_cast<watcom::PtrVector*>(&ids),
                                                                  nullptr, 0) != 0 &&
            ids.length != 0) {
            ids.length = 0;
        }
        S3RE_CALL(kIntVectorAssign, watcom::DwordVector_Assign)(
            reinterpret_cast<watcom::VectorBase*>(&ids), nullptr,
            reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(from)));
    }
    DestroyIds(&fetched);
    std::uint32_t lowest = kNoStep;
    for (std::uint32_t i = 0; i < ids.length; ++i) {
        const std::uint32_t at = S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
            reinterpret_cast<watcom::PtrVector*>(&ids), nullptr, i);
        const auto* const data = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(ids.data));
        if (self->player_active[data[at]] == 0) {
            continue;
        }
        if (lowest >= self->player_steps[data[i]]) {
            lowest = self->player_steps[data[i]];
        }
    }
    DestroyIds(&ids);
    return lowest;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the thread at kThis in a random
// buffer; the ids fetched (a block of 0..12 ids below 20 in the buffer),
// resize's result, operator new (a block in the buffer) chosen per case;
// assign a stub that copies the source's block and length.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kIdBlock = 0x0100;
constexpr std::size_t kNewBlock = 0x0200;

struct Choices {
    std::uint32_t resize;
    VectorBase list;
};
Choices g_choices;

std::uint32_t __fastcall AssignStub(std::uint32_t self, void*, std::uint32_t source) {
    auto* const to = reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(self));
    const auto* const from = reinterpret_cast<const VectorBase*>(static_cast<std::uintptr_t>(source));
    to->data = from->data;
    to->length = from->length;
    const std::uint32_t args[2] = {from->data, from->length};
    return kit::Record(kIntVectorAssign, self, args, 2, false);
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    switch (call.callee) {
    case msvc6::kOperatorNew:
        return static_cast<std::uint32_t>(kit::Current().base + kNewBlock);
    case kIntVectorResize:
        return g_choices.resize;
    case kIndexCheck:
        return raw[0];
    case kSortedPlayerIds:
        std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(raw[0])), &g_choices.list, sizeof(VectorBase));
        return raw[0];
    default:
        return call.callee ^ call.self;
    }
}

void Setup(test::Rng& r, std::uint8_t* b) {
    const std::uint32_t count = r.Chance(1, 6) ? 0 : r.Below(13);
    for (std::uint32_t i = 0; i < count; ++i) {
        kit::Put(b, kIdBlock + 4 * i, r.Below(static_cast<std::uint32_t>(net::kNetPlayers)));
    }
    for (std::uint32_t p = 0; p < static_cast<std::uint32_t>(net::kNetPlayers); ++p) {
        b[kThis + offsetof(NetThread, player_active) + p] = r.Chance(1, 3) ? 0 : static_cast<std::uint8_t>(1 + r.Below(255));
        if (r.Chance(1, 4)) {  // ties and the -1 start
            kit::Put(b, kThis + offsetof(NetThread, player_steps) + 4 * p, r.Chance(1, 2) ? kNoStep : 7);
        }
    }
    r.Fill(&g_choices.list, sizeof(VectorBase));
    g_choices.list.data = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(b) + kIdBlock);
    g_choices.list.length = count;
    g_choices.resize = r.Chance(1, 4) ? 0 : 1;
}

void CompareAll(test::Context& ctx, MinStepFn ours, int cases) {
    kit::Stubs stubs;
    stubs.ThisOut<kSortedPlayerIds, 1>()
        .This<kIntVectorResize, 1>()
        .This<kIntVectorDestroy, 0>()
        .This<kIndexCheck, 1>()
        .Cdecl<msvc6::kOperatorNew, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    test::ScopedJump assign(kIntVectorAssign, reinterpret_cast<const void*>(&AssignStub));
    kit::Compare(
        ctx, "CNetThread::MinActivePlayerStep", cases, Setup,
        [](std::uintptr_t base, test::Rng&) {
            return Original_CNetThread_MinActivePlayerStep(reinterpret_cast<NetThread*>(base + kThis), nullptr);
        },
        [&](std::uintptr_t base, test::Rng&) { return ours(reinterpret_cast<NetThread*>(base + kThis), nullptr); },
        0xffffffffu, Effect);
}

// Wrong: inactive players counted too.
std::uint32_t __fastcall WrongMinStep(NetThread* self, void* edx) {
    std::uint8_t saved[net::kNetPlayers];
    std::memcpy(saved, self->player_active, sizeof(saved));
    std::memset(self->player_active, 1, sizeof(saved));
    const std::uint32_t result = CNetThread_MinActivePlayerStep(self, edx);
    std::memcpy(self->player_active, saved, sizeof(saved));
    return result;
}

}  // namespace

S3RE_TEST(NetThreadMinStep_MatchOriginal) {
    CompareAll(ctx, &CNetThread_MinActivePlayerStep, 400);
}

S3RE_TEST(NetThreadMinStep_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, &WrongMinStep, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
