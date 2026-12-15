// CNetThread::SendStepMessages (0x0046b270, Dirk\Net.cpp; was
// Net_sub_46b270; r18-part3). thiscall (), EAX unused by the only caller
// (0x46ac39). Name provisional: it sends the step message to the players.
//
//   A local WCValSortedVector<int> (0x4376b0(10, 5), vtable 0x655a0c), a
//   local message {0x11, 0, 8, 1, dword value = 0} followed by a flag byte
//   (0) and a 0x58-byte status buffer.
//   Without the byte +0xa4: when CheckPlayersOverdue 0x46bd40: FillPingInfo
//   0x46bfe0(&buffer) and PostStatus 0x46db40(&buffer); then CNetThread::BundleNetDataClient 0x46b940
//   (0, &buffer).
//   With it (the host): value = +0x224 when that is above Net_sub_46dc60()
//   + +0x228, else Net_sub_46dc60() + +0x228 (called again); when the
//   vector +0x198 is not empty and value >= (first entry: **data[0] dword
//   +6) - 1, value = that - 1 (IndexCheck 0x428ee0 for each access). When
//   CheckPlayersOverdue: FillPingInfo(&buffer) and the flag = 1. Without the
//   byte +0x30c Net_sub_46d370(&message). With the flag PostStatus(&buffer).
//   The local vector assigned from GameSettings::SortedPlayerIdsOfType1
//   0x434cd0 (resize 0x437fe0(0), DwordVector_Assign 0x463ab0; the
//   temporary: vtable 0x6559f8, 0x414590). For each index i < length: id
//   (IndexCheck); when +0x23d[id] is set, +0x251[id] is not and id !=
//   +0x9c: CNetThread::BundleNetDataServer 0x46b5d0(id, &message, flag dword, &buffer). (Inlined
//   bounds checks with unreachable fallbacks, as in CheckPlayersOverdue.)
//   Finally the local vector destroyed inline (vtable 0x655a5c, the empty
//   hook 0x59f200 and operator delete of a block).
//
// Known difference (uninitialized stack data): the flag is passed as a
// dword whose upper three bytes are uninitialized frame bytes in the
// original (ours 0); 0x46b5d0 reads it as a bool (byte test at 0x46b61e),
// so they are never used. Masked in the test (docs/todo/known-differences.md).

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

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall WCIntVector_Construct(void* self, void*, std::uint32_t capacity,
                                               std::uint32_t b);  // game/framework/framework_small.cpp
std::uint32_t __fastcall CNetThread_CheckPlayersOverdue(std::uint32_t self,
                                                        void*);  // game/net/net_thread_overdue.cpp
std::uint32_t __fastcall CNetThread_FillPingInfo(std::uintptr_t self, void*,
                                                 std::uint32_t messageAddress);  // game/net/net_thread_step.cpp
std::uint32_t __fastcall CNetThread_PostStatus(std::uintptr_t self, void*,
                                               std::uint32_t message);  // game/net/net_small.cpp
std::uint32_t __fastcall CNetThread_BundleNetDataClient(std::uint32_t self, void*, std::uint32_t,
                                                        std::uint32_t);  // game/net/net_thread_bundle_client.cpp
std::uint32_t __fastcall CNetThread_MinActivePlayerStep(::s3re::game::net::NetThread* self,
                                                        void*);  // game/net/net_thread_min_step.cpp
std::uint32_t __fastcall CNetThread_OnNetExecuteTo(
    ::s3re::game::net::NetThread* self, void*, const std::uint8_t* message);  // game/net/net_thread_execute_to.cpp
watcom::VectorBase* __fastcall GameSettings_SortedPlayerIdsOfType1(
    ::s3re::game::GameSettings* self, void*, watcom::VectorBase* result);  // game/ui/game_settings_ids.cpp
std::uint32_t __fastcall WCIntVector_Destroy(void* self, void*);           // game/framework/framework_small.cpp
std::uint32_t __fastcall CNetThread_BundleNetDataServer(
    std::uint32_t self, void*, std::uint32_t id, const std::uint8_t* message, std::uint32_t withStatus,
    const std::uint8_t* status);  // game/net/net_thread_bundle_server.cpp
void NoOp();                      // game/ai/ai_constant_slots.cpp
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
constexpr std::uintptr_t kResizeClamp = 0x00437fe0;         // watcom::PtrVector::resize_437fe0
constexpr std::uintptr_t kDwordVectorAssign = 0x00463ab0;   // DwordVector_Assign
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;          // watcom::PtrVector::IndexCheck
constexpr std::uintptr_t kEmptyHook = 0x0059f200;           // NoOp (the vector's empty hook)
constexpr std::uintptr_t kCheckOverdue = 0x0046bd40;        // CNetThread::CheckPlayersOverdue
constexpr std::uintptr_t kFillPingInfo = 0x0046bfe0;        // CNetThread::FillPingInfo(buffer)
constexpr std::uintptr_t kPostStatus = 0x0046db40;          // CNetThread::PostStatus(buffer)
constexpr std::uintptr_t kStepBase = 0x0046dc60;            // Net_sub_46dc60
constexpr std::uintptr_t kSendMessage46d370 = 0x0046d370;   // Net_sub_46d370(message)
constexpr std::uintptr_t kSendToPlayer = 0x0046b5d0;        // CNetThread::BundleNetDataServer(id, message, flag, buffer)
constexpr std::uintptr_t kSendClient = 0x0046b940;          // CNetThread::BundleNetDataClient(0, buffer)

constexpr std::uint32_t kLocalCapacity = 10;
constexpr std::uint32_t kLocalGrow = 5;

#pragma pack(push, 1)
struct NetThreadStepsView {
    std::uint8_t unk000[0x9c];
    std::uint32_t slot;  // +0x9c the local player's slot
    std::uint8_t unk0a0[4];
    std::uint8_t host;   // +0xa4
    std::uint8_t unk0a5[0x198 - 0xa5];
    watcom::VectorBase pending;  // +0x198 (entries: pointer -> pointer -> record, dword +6)
    std::uint8_t unk1b4[0x224 - 0x1b4];
    std::uint32_t limit;   // +0x224
    std::uint32_t ahead;   // +0x228
    std::uint8_t unk22c[0x23d - 0x22c];
    std::uint8_t active[20];   // +0x23d per player
    std::uint8_t left[20];     // +0x251 per player
    std::uint8_t unk265[0x30c - 0x265];
    std::uint8_t queue_mode;   // +0x30c
};
struct StepMessage {
    std::uint8_t header[4];  // {0x11, 0, 8, 1}
    std::uint32_t value;
    std::uint32_t flag;      // low byte only (see the known difference)
};
#pragma pack(pop)
static_assert(offsetof(NetThreadStepsView, pending) == 0x198);
static_assert(offsetof(NetThreadStepsView, left) == 0x251);
static_assert(offsetof(NetThreadStepsView, queue_mode) == 0x30c);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t At(const watcom::VectorBase& v, std::uint32_t index) {
    return reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(v.data))[index];
}
std::uint32_t Deref(std::uint32_t address) {
    return *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(address));
}

// The first pending entry's dword +6, through IndexCheck.
std::uint32_t FirstPendingValue(NetThreadStepsView* thread) {
    const std::uint32_t index = S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
        reinterpret_cast<watcom::PtrVector*>(&thread->pending), nullptr, 0);
    const std::uint32_t record = Deref(At(thread->pending, index));
    return *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(record + 6));
}

}  // namespace

using SendStepMessagesFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);

std::uint32_t __fastcall CNetThread_SendStepMessages(std::uint32_t self, void* edx);

S3RE_HOOK(0x0046b270, CNetThread_SendStepMessages, SendStepMessagesFn, Original_CNetThread_SendStepMessages,
          CNetThread_SendStepMessages);

// Purpose: Probably the net thread's regular send: the host tells every
// other player up to which step the game may run (with ping information
// when players are overdue); a client reports to the host.
std::uint32_t __fastcall CNetThread_SendStepMessages(std::uint32_t self, void*) {
    auto* const thread = reinterpret_cast<NetThreadStepsView*>(static_cast<std::uintptr_t>(self));
    watcom::VectorBase ids{};
    S3RE_CALL(kIntVectorConstruct, WCIntVector_Construct)(&ids, nullptr, kLocalCapacity, kLocalGrow);
    ids.vtable = vtables::kWCValSortedVector_int;
    StepMessage message{{0x11, 0, 8, 1}, 0, 0};
    alignas(4) std::uint8_t status[0x58];
    std::memset(status, 0, sizeof(status));  // filled by FillPingInfo when used

    if (thread->host == 0) {
        if ((S3RE_CALL(kCheckOverdue, CNetThread_CheckPlayersOverdue)(self, nullptr) & 0xff) != 0) {
            S3RE_CALL(kFillPingInfo, CNetThread_FillPingInfo)(self, nullptr, Word(status));
            S3RE_CALL(kPostStatus, CNetThread_PostStatus)(self, nullptr, Word(status));
        }
        S3RE_CALL(kSendClient, CNetThread_BundleNetDataClient)(self, nullptr, 0, Word(status));
    } else {
        // 0x46b2db: the step the others may run to.
        const std::uint32_t limit = thread->limit;
        if (limit > S3RE_CALL(kStepBase, CNetThread_MinActivePlayerStep)(
                        reinterpret_cast<net::NetThread*>(static_cast<std::uintptr_t>(self)), nullptr) +
                        thread->ahead) {
            message.value = limit;
        } else {
            message.value = S3RE_CALL(kStepBase, CNetThread_MinActivePlayerStep)(
                                reinterpret_cast<net::NetThread*>(static_cast<std::uintptr_t>(self)), nullptr) +
                            thread->ahead;
        }
        if (thread->pending.length != 0 && message.value >= FirstPendingValue(thread) - 1) {
            message.value = FirstPendingValue(thread) - 1;
        }
        bool overdue = false;
        if ((S3RE_CALL(kCheckOverdue, CNetThread_CheckPlayersOverdue)(self, nullptr) & 0xff) != 0) {
            S3RE_CALL(kFillPingInfo, CNetThread_FillPingInfo)(self, nullptr, Word(status));
            overdue = true;
            message.flag = 1;
        }
        if (thread->queue_mode == 0) {
            S3RE_CALL(kSendMessage46d370, CNetThread_OnNetExecuteTo)(
                reinterpret_cast<net::NetThread*>(static_cast<std::uintptr_t>(self)), nullptr,
                reinterpret_cast<const std::uint8_t*>(&message));
        }
        if (overdue) {
            S3RE_CALL(kPostStatus, CNetThread_PostStatus)(self, nullptr, Word(status));
        }
        // 0x46b393: the players.
        watcom::VectorBase found;
        const std::uint32_t result = Word(S3RE_CALL(kSortedIds, GameSettings_SortedPlayerIdsOfType1)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(g_gameSettings.address())), nullptr,
            reinterpret_cast<watcom::VectorBase*>(&found)));
        if (result != Word(&ids)) {
            S3RE_CALL(kResizeClamp, watcom::PtrVector_ResizeClampLength)(
                reinterpret_cast<watcom::PtrVector*>(&ids), nullptr, 0);
            S3RE_CALL(kDwordVectorAssign, watcom::DwordVector_Assign)(
                reinterpret_cast<watcom::VectorBase*>(&ids), nullptr,
                reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(result)));
        }
        found.vtable = vtables::kWCVectorBase_int;
        S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy)(&found, nullptr);
        const std::uint32_t flag = message.flag;
        for (std::uint32_t i = 0; i < ids.length; ++i) {
            const std::uint32_t id = At(ids, S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
                                                 reinterpret_cast<watcom::PtrVector*>(&ids), nullptr, i));
            if (thread->active[id] == 0) {
                continue;
            }
            if (thread->left[At(ids, S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
                                         reinterpret_cast<watcom::PtrVector*>(&ids), nullptr, i))] != 0) {
                continue;
            }
            if (At(ids, i) == thread->slot) {
                continue;
            }
            S3RE_CALL(kSendToPlayer, CNetThread_BundleNetDataServer)(
                self, nullptr, At(ids, i), reinterpret_cast<const std::uint8_t*>(&message), flag,
                reinterpret_cast<const std::uint8_t*>(status));
        }
    }
    // 0x46b586: the local vector's inlined destructor.
    ids.vtable = vtables::kWCBareVectorBase_int;
    if (ids.data == 0) {
        return 0;
    }
    S3RE_CALL_AS(kEmptyHook, NoOp, Member0)(Word(&ids), nullptr);
    return msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(ids.data)));
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kIdSource = 0x3200;  // count byte, then up to 12 id bytes for the stub
constexpr std::size_t kPendingData = 0x3300;
constexpr std::size_t kPendingCell = 0x3310;
constexpr std::size_t kPendingRecord = 0x3320;

std::uint32_t Hash(std::uint32_t address, std::uint32_t bytes) {
    std::uint32_t hash = 2166136261u;
    for (std::uint32_t i = 0; i < bytes; ++i) {
        hash = (hash ^ reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(address))[i]) * 16777619u;
    }
    return hash;
}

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

// Net_sub_46d370(message): the message's 8 bytes and the flag's low byte.
std::uint32_t __fastcall MessageStub(std::uint32_t self, void*, std::uint32_t message) {
    const std::uint32_t args[3] = {Hash(message, 8),
                                   *reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(message + 8)), 0};
    return kit::Record(static_cast<std::uint32_t>(kSendMessage46d370), self, args, 2, false);
}
// CNetThread::BundleNetDataServer(id, message, flag, buffer): the flag's low byte only.
std::uint32_t __fastcall SendToPlayerStub(std::uint32_t self, void*, std::uint32_t id, std::uint32_t message,
                                          std::uint32_t flag, std::uint32_t buffer) {
    const std::uint32_t args[5] = {id, Hash(message, 8), flag & 0xff, kit::Normalize(buffer), 0};
    return kit::Record(static_cast<std::uint32_t>(kSendToPlayer), self, args, 4, false);
}

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::Put(b, kThis + 0x224, r.Below(400));
    kit::Put(b, kThis + 0x228, r.Below(200));
    kit::Put(b, kThis + 0x9c, r.Below(20));
    kit::Put(b, kThis + 0x198 + 0x14, r.Chance(1, 2) ? 0 : 1 + r.Below(3));
    kit::Put(b, kThis + 0x198 + 0x10, 4);
    kit::Put(b, kThis + 0x198 + 0xc, 4);
    kit::Link(b, kThis + 0x198 + 8, kPendingData);
    kit::Link(b, kPendingData, kPendingCell);
    kit::Link(b, kPendingCell, kPendingRecord);
    kit::Put(b, kPendingRecord + 6, r.Below(500));
    for (std::uint32_t i = 0; i < 20; ++i) {
        if (r.Chance(1, 3)) {
            b[kThis + 0x23d + i] = 0;
        }
        if (r.Chance(2, 3)) {
            b[kThis + 0x251 + i] = 0;
        }
    }
    for (const std::size_t flag : {kThis + 0xa4, kThis + 0x30c}) {
        if (r.Chance(1, 2)) {
            b[flag] = 0;
        }
    }
}

int CompareAll(test::Context& ctx, SendStepMessagesFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kCheckOverdue, 0>()
        .This<kStepBase, 0>()
        .ThisOut<kFillPingInfo, 1>()
        .ThisOut<kPostStatus, 1>()
        .ThisOut<kSendClient, 2>();
    test::ScopedJump ids(kSortedIds, reinterpret_cast<const void*>(&SortedIdsStub));
    test::ScopedJump message(kSendMessage46d370, reinterpret_cast<const void*>(&MessageStub));
    test::ScopedJump send(kSendToPlayer, reinterpret_cast<const void*>(&SendToPlayerStub));
    kit::Compare(
        ctx, "SendStepMessages", cases, Setup,
        [&](std::uintptr_t base, test::Rng&) {
            return Original_CNetThread_SendStepMessages(static_cast<std::uint32_t>(base + kThis), nullptr);
        },
        [&](std::uintptr_t base, test::Rng&) { return ours(static_cast<std::uint32_t>(base + kThis), nullptr); },
        /*eaxMask=*/0);
    return ctx.failures() - before;
}

// Wrong: the pending clamp is off by one.
std::uint32_t __fastcall WrongClamp(std::uint32_t self, void* edx) {
    auto* const thread = reinterpret_cast<NetThreadStepsView*>(static_cast<std::uintptr_t>(self));
    if (thread->pending.length != 0) {
        auto* const record = reinterpret_cast<std::uint8_t*>(
            static_cast<std::uintptr_t>(Deref(At(thread->pending, 0))));
        std::uint32_t value = 0;
        std::memcpy(&value, record + 6, 4);
        ++value;
        std::memcpy(record + 6, &value, 4);
        const std::uint32_t result = CNetThread_SendStepMessages(self, edx);
        --value;
        std::memcpy(record + 6, &value, 4);
        return result;
    }
    return CNetThread_SendStepMessages(self, edx);
}

}  // namespace

S3RE_TEST(NetSendStepMessages_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, &CNetThread_SendStepMessages, 3000), 0);
}

S3RE_TEST(NetSendStepMessages_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAll(probe, &WrongClamp, 3000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
