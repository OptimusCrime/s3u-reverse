// CNetThread::CheckPlayersOverdue (0x0046bd40, Dirk\Net.cpp; was
// Net_sub_46bd40; r18-part3). thiscall () -> bool (AL); called twice by
// CNetThread::SendStepMessages 0x46b270. Name provisional.
//
//   A local WCValSortedVector<int> (0x4376b0(10, 5), vtable 0x655a0c).
//   With the byte +0xa4: the local assigned from
//   GameSettings::SortedPlayerIdsOfType1 0x434cd0 (a temporary; the inlined
//   operator=: resize(0) 0x429a00 and on success a positive length set to 0,
//   DwordVector_Assign 0x463ab0; the temporary destroyed: vtable 0x6559f8,
//   ~WCBareVectorBase<int> 0x414590). For each index i < length
//   (IndexCheck 0x428ee0): id = data[i]; when the byte +0x23d[id] is set
//   and id != +0x9c and now (+0x378) - +0x268[id] >= 5000 (unsigned): the
//   result is set. (The ids are read again through an inlined bounds check
//   whose out-of-range paths cannot run: i < length.) Then (int)(now -
//   +0xe70 - 30000) >= 0 sets it too.
//   Without +0xa4: with the byte +0x30c, (int)(now - +0x310) >= 5000; else
//   now - +0x268[+0xa8] >= 5000 (unsigned) sets the result.
//   Finally: (int)(now - +0xe70) <= 5000 clears it; else a set result
//   stores now in +0xe70. The local destroyed (vtable 0x6559f8, 0x414590).
//   EAX: the result in AL, the upper bytes from 0x414590 (compared as AL).

#include "game/call.h"
#include "game/globals.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall WCIntVector_Construct(void* self, void*, std::uint32_t capacity,
                                               std::uint32_t b);  // game/framework/framework_small.cpp
watcom::VectorBase* __fastcall GameSettings_SortedPlayerIdsOfType1(
    ::s3re::game::GameSettings* self, void*, watcom::VectorBase* result);  // game/ui/game_settings_ids.cpp
std::uint32_t __fastcall WCIntVector_Destroy(void* self, void*);           // game/framework/framework_small.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall DwordVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                            const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uintptr_t kIntVectorConstruct = 0x004376b0;  // WCValVector<int>(capacity, grow)
constexpr std::uintptr_t kIntVectorDestroy = 0x00414590;    // ~WCBareVectorBase<int>
constexpr std::uintptr_t kSortedIds = 0x00434cd0;           // GameSettings::SortedPlayerIdsOfType1(result)
constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;     // watcom::PtrVector::resize
constexpr std::uintptr_t kDwordVectorAssign = 0x00463ab0;   // DwordVector_Assign
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;          // watcom::PtrVector::IndexCheck

constexpr std::uint32_t kLocalCapacity = 10;
constexpr std::uint32_t kLocalGrow = 5;
constexpr std::uint32_t kSilenceMs = 5000;   // a player silent this long is overdue
constexpr std::uint32_t kRepeatMs = 30000;   // the check's own repeat interval

#pragma pack(push, 1)
struct NetThreadOverdueView {
    std::uint8_t unk000[0x9c];
    std::uint32_t slot;  // +0x9c the local player's slot
    std::uint8_t unk0a0[4];
    std::uint8_t host;   // +0xa4
    std::uint8_t unk0a5[3];
    std::uint32_t host_slot;  // +0xa8
    std::uint8_t unk0ac[0x23d - 0xac];
    std::uint8_t active[20];  // +0x23d per player
    std::uint8_t unk251[0x268 - 0x251];
    std::uint32_t last_heard[20];  // +0x268 per player (ms)
    std::uint8_t unk2b8[0x30c - 0x2b8];
    std::uint8_t queue_mode;  // +0x30c
    std::uint8_t unk30d[3];
    std::uint32_t queue_time;  // +0x310
    std::uint8_t unk314[0x378 - 0x314];
    std::uint32_t now;  // +0x378
    std::uint8_t unk37c[0xe70 - 0x37c];
    std::uint32_t last_overdue;  // +0xe70
};
#pragma pack(pop)
static_assert(offsetof(NetThreadOverdueView, active) == 0x23d);
static_assert(offsetof(NetThreadOverdueView, last_heard) == 0x268);
static_assert(offsetof(NetThreadOverdueView, last_overdue) == 0xe70);

using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t IdAt(const watcom::VectorBase& v, std::uint32_t index) {
    return reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(v.data))[index];
}

}  // namespace

using CheckPlayersOverdueFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);

std::uint32_t __fastcall CNetThread_CheckPlayersOverdue(std::uint32_t self, void* edx);

S3RE_HOOK(0x0046bd40, CNetThread_CheckPlayersOverdue, CheckPlayersOverdueFn, Original_CNetThread_CheckPlayersOverdue,
          CNetThread_CheckPlayersOverdue);

// Purpose: Probably decides whether some player has not been heard from
// for five seconds (at most once every five seconds), so the net thread can
// react to a stalled game.
std::uint32_t __fastcall CNetThread_CheckPlayersOverdue(std::uint32_t self, void*) {
    auto* const thread = reinterpret_cast<NetThreadOverdueView*>(static_cast<std::uintptr_t>(self));
    watcom::VectorBase ids{};
    S3RE_CALL(kIntVectorConstruct, WCIntVector_Construct)(&ids, nullptr, kLocalCapacity, kLocalGrow);
    ids.vtable = vtables::kWCValSortedVector_int;
    bool overdue = false;
    const std::uint32_t now = thread->now;
    if (thread->host != 0) {
        watcom::VectorBase found;
        const std::uint32_t result = Word(S3RE_CALL(kSortedIds, GameSettings_SortedPlayerIdsOfType1)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(g_gameSettings.address())), nullptr,
            reinterpret_cast<watcom::VectorBase*>(&found)));
        if (result != Word(&ids)) {
            if (S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(reinterpret_cast<watcom::PtrVector*>(&ids),
                                                                      nullptr, 0) != 0 &&
                ids.length > 0) {
                ids.length = 0;
            }
            S3RE_CALL(kDwordVectorAssign, watcom::DwordVector_Assign)(
                reinterpret_cast<watcom::VectorBase*>(&ids), nullptr,
                reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(result)));
        }
        found.vtable = vtables::kWCVectorBase_int;
        S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy)(&found, nullptr);
        for (std::uint32_t i = 0; i < ids.length; ++i) {
            const std::uint32_t id = IdAt(ids, S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
                                                   reinterpret_cast<watcom::PtrVector*>(&ids), nullptr, i));
            if (thread->active[id] == 0) {
                continue;
            }
            if (IdAt(ids, i) == thread->slot) {
                continue;
            }
            if (thread->now - thread->last_heard[IdAt(ids, i)] >= kSilenceMs) {
                overdue = true;
            }
        }
        if (static_cast<std::int32_t>(thread->now - thread->last_overdue - kRepeatMs) >= 0) {
            overdue = true;
        }
    } else if (thread->queue_mode != 0) {
        if (static_cast<std::int32_t>(now - thread->queue_time) >= static_cast<std::int32_t>(kSilenceMs)) {
            overdue = true;
        }
    } else if (now - thread->last_heard[thread->host_slot] >= kSilenceMs) {
        overdue = true;
    }
    const std::uint32_t at = thread->now;
    if (static_cast<std::int32_t>(at - thread->last_overdue) <= static_cast<std::int32_t>(kSilenceMs)) {
        overdue = false;
    } else if (overdue) {
        thread->last_overdue = at;
    }
    ids.vtable = vtables::kWCVectorBase_int;
    const std::uint32_t eax = S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy)(&ids, nullptr);
    return (eax & 0xffffff00u) | (overdue ? 1u : 0u);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kIdSource = 0x3200;  // count byte, then up to 12 id bytes for the stub

// GameSettings::SortedPlayerIdsOfType1: a sorted vector of the ids listed at
// kIdSource (0..19), in a heap block.
std::uint32_t __fastcall SortedIdsStub(std::uint32_t self, void*, std::uint32_t resultAddress) {
    const std::uint32_t args[2] = {resultAddress, 0};
    kit::Record(static_cast<std::uint32_t>(kSortedIds), self, args, 1, false);
    const auto* const source = reinterpret_cast<const std::uint8_t*>(kit::Current().base + kIdSource);
    auto& v = *reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(resultAddress));
    const std::uint32_t count = source[0] % 13;
    int values[12] = {};
    for (std::uint32_t i = 0; i < count; ++i) {
        values[i] = source[1 + i] % 20;
    }
    std::sort(values, values + count);
    v.vtable = vtables::kWCValSortedVector_int;
    v.unk04 = 0;
    v.capacity = 12;
    v.filled = static_cast<std::int32_t>(count);
    v.length = count;
    v.grow = 5;
    v.data = Word(msvc6::GameOperatorNew(12 * 4));
    std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(v.data)), values, sizeof(values));
    return resultAddress;
}

void Setup(test::Rng& r, std::uint8_t* b) {
    const std::uint32_t now = r.Next32();
    kit::Put(b, kThis + 0x378, now);
    const auto recent = [&](void) { return now - r.Below(12000) + (r.Chance(1, 8) ? 0x80000000u : 0); };
    kit::Put(b, kThis + 0xe70, r.Chance(1, 2) ? now - r.Below(40000) : recent());
    kit::Put(b, kThis + 0x310, recent());
    kit::Put(b, kThis + 0x9c, r.Below(20));
    kit::Put(b, kThis + 0xa8, r.Below(20));
    for (std::uint32_t i = 0; i < 20; ++i) {
        kit::Put(b, kThis + 0x268 + 4 * i, recent());
        if (r.Chance(1, 3)) {
            b[kThis + 0x23d + i] = 0;
        }
    }
    for (const std::size_t flag : {kThis + 0xa4, kThis + 0x30c}) {
        if (r.Chance(1, 2)) {
            b[flag] = 0;
        }
    }
}

int CompareAll(test::Context& ctx, CheckPlayersOverdueFn ours, int cases) {
    const int before = ctx.failures();
    test::ScopedJump ids(kSortedIds, reinterpret_cast<const void*>(&SortedIdsStub));
    kit::Compare(
        ctx, "CheckPlayersOverdue", cases, Setup,
        [&](std::uintptr_t base, test::Rng&) {
            return Original_CNetThread_CheckPlayersOverdue(static_cast<std::uint32_t>(base + kThis), nullptr);
        },
        [&](std::uintptr_t base, test::Rng&) { return ours(static_cast<std::uint32_t>(base + kThis), nullptr); },
        /*eaxMask=*/0xff);
    return ctx.failures() - before;
}

// Wrong: the local player counts too.
std::uint32_t __fastcall WrongSelf(std::uint32_t self, void* edx) {
    auto* const thread = reinterpret_cast<NetThreadOverdueView*>(static_cast<std::uintptr_t>(self));
    const std::uint32_t slot = thread->slot;
    thread->slot = 0xffffffffu;
    const std::uint32_t result = CNetThread_CheckPlayersOverdue(self, edx);
    thread->slot = slot;
    return result;
}

}  // namespace

S3RE_TEST(NetCheckPlayersOverdue_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, &CNetThread_CheckPlayersOverdue, 5000), 0);
}

S3RE_TEST(NetCheckPlayersOverdue_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAll(probe, &WrongSelf, 5000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
