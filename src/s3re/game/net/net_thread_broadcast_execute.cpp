// CNetThread::BroadcastCorrectExecuteTo (0x0046f250; was Net_sub_46f250;
// Dirk\Net.cpp, wip/r18-part4). thiscall () ret 0. Callers:
// CNetThread::OnMaxExecuteTo 0x46d7c0 (net message 0x17) and 0x46e290.
//
// A CorrectExecuteTo message {0x18, 0, 8, 0; step 0} on the stack; a local
// WCValVector<int> (0x4376b0(10, 5), vtable 0x655a0c) assigned the game
// settings' player ids of type 1 (0x434cd0 into a temporary; unless it is
// the local itself: resize 0x429a00(0), on success a non-zero length set
// to 0; assign 0x463ab0), the temporary destroyed (vtable 0x6559f8,
// 0x414590). For each id (operator[]'s check 0x428ee0 for the first read,
// inlined for the others; the length re-read): a player without
// max_execute_received (+0x364) clears the "all reported" flag, which ends
// the walk at the next step; otherwise step = the largest max_execute_to
// (+0x314, unsigned). When all reported (also with no ids):
// CorrectExecuteTo(&message) 0x46d820 with step, then the message (as it
// is after that call) behind its CRC (0x46dbd0 over 2 dwords) sent through
// the local player (+0x98) slot 4 (to 0, flags 1, packet, 12). The local
// destroyed the same way. EAX: its destructor's (0x414590).
//
// The inlined operator[] paths for an index outside 0 .. length - 1 (the
// empty vector's resize(1) 0x437fe0, the clamp) are left out: the loop
// index is always inside.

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
std::uint32_t __fastcall CNetThread_CorrectExecuteTo(
    std::uint32_t self, void* edx, const net::ExecuteToMessage* message);  // game/net/net_thread_correct_execute.cpp
std::uint32_t __fastcall WCIntVector_Construct(void* self, void*, std::uint32_t capacity,
                                               std::uint32_t b);  // game/framework/framework_small.cpp
watcom::VectorBase* __fastcall GameSettings_SortedPlayerIdsOfType1(
    ::s3re::game::GameSettings* self, void*, watcom::VectorBase* result);  // game/ui/game_settings_ids.cpp
std::uint32_t __fastcall WCIntVector_Destroy(void* self, void*);           // game/framework/framework_small.cpp
std::uint32_t __fastcall CNetThread_Crc32(std::uintptr_t self, void*, std::uint32_t data,
                                          std::int32_t dwords);  // game/net/net_small.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall DwordVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                            const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using net::NetThread;
using watcom::VectorBase;

constexpr std::uintptr_t kIntVectorConstruct = 0x004376b0;  // WCValVector<int>(capacity, grow)
constexpr std::uintptr_t kSortedPlayerIds = 0x00434cd0;     // GameSettings::SortedPlayerIdsOfType1(result)
constexpr std::uintptr_t kIntVectorResize = 0x00429a00;
constexpr std::uintptr_t kIntVectorAssign = 0x00463ab0;
constexpr std::uintptr_t kIntVectorDestroy = 0x00414590;    // ~WCBareVectorBase<int>
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;          // operator[]'s index check
constexpr std::uintptr_t kCorrectExecuteTo = 0x0046d820;    // CNetThread::CorrectExecuteTo(message)
constexpr std::uintptr_t kCrc32 = 0x0046dbd0;               // CNetThread's packet CRC(data, dwords)
constexpr std::uint32_t kIdsCapacity = 10;
constexpr std::uint32_t kIdsGrow = 5;
constexpr std::uint8_t kMessageCorrectExecuteTo = 0x18;
constexpr std::uint8_t kMessageBytes = 8;
constexpr std::uint32_t kMessageDwords = 2;
constexpr std::uint32_t kPacketBytes = 12;  // CRC + the message
constexpr std::uint32_t kSendSlot = 4;      // DirectX::CLocalPlayer: send
constexpr std::uint32_t kSendToAll = 0;
constexpr std::uint32_t kSendGuaranteed = 1;

using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using SendFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t to, std::uint32_t flags,
                                          std::uint32_t data, std::uint32_t size);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

}  // namespace

std::uint32_t __fastcall CNetThread_BroadcastCorrectExecuteTo(NetThread* self, void* edx);
using BroadcastFn = decltype(&CNetThread_BroadcastCorrectExecuteTo);

S3RE_HOOK(0x0046f250, CNetThread_BroadcastCorrectExecuteTo, BroadcastFn, Original_CNetThread_BroadcastCorrectExecuteTo,
          CNetThread_BroadcastCorrectExecuteTo);

// Purpose: Once every network player has reported how far it may execute,
// fixes the step all may run to (the largest reported) and announces it
// to everyone.
std::uint32_t __fastcall CNetThread_BroadcastCorrectExecuteTo(NetThread* self, void*) {
    bool allReported = true;
    std::uint32_t message[kMessageDwords] = {};
    auto* const header = reinterpret_cast<std::uint8_t*>(message);
    header[0] = kMessageCorrectExecuteTo;
    header[2] = kMessageBytes;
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
    fetched.vtable = vtables::kWCVectorBase_int;
    S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy)(&fetched, nullptr);
    std::uint32_t step = 0;
    for (std::uint32_t i = 0; i < ids.length && allReported; ++i) {
        const std::uint32_t at = S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
            reinterpret_cast<watcom::PtrVector*>(&ids), nullptr, i);
        const auto* const data = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(ids.data));
        if (self->max_execute_received[data[at]] == 0) {
            allReported = false;
            continue;
        }
        if (step <= self->max_execute_to[data[i]]) {
            step = self->max_execute_to[data[i]];
        }
    }
    if (allReported) {
        message[1] = step;
        S3RE_CALL_AS(kCorrectExecuteTo, CNetThread_CorrectExecuteTo, Member1)(Word(self), nullptr, Word(message));
        std::uint32_t packet[1 + kMessageDwords] = {0, message[0], message[1]};
        packet[0] = S3RE_CALL(kCrc32, CNetThread_Crc32)(Word(self), nullptr, Word(&packet[1]), kMessageDwords);
        const std::uint32_t player = self->local_player;
        const std::uint32_t vtable = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(player));
        const std::uint32_t send = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(vtable))[kSendSlot];
        reinterpret_cast<SendFn>(send)(player, nullptr, kSendToAll, kSendGuaranteed, Word(packet), kPacketBytes);
    }
    ids.vtable = vtables::kWCVectorBase_int;
    return S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy)(&ids, nullptr);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the thread at kThis in a random
// buffer; the ids fetched (0..12 ids below 20 in the buffer), resize's
// result chosen per case; assign a stub that copies the source's block
// and length; CorrectExecuteTo, the CRC and the send recording stubs that
// read the message bytes (CorrectExecuteTo also changes its step, so the
// packet must be built after it).
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kIdBlock = 0x0100;
constexpr std::size_t kNewBlock = 0x0200;
constexpr std::size_t kPlayer = 0x2c00;
constexpr std::size_t kSendVtable = 0x3b00;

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
std::uint32_t __fastcall CorrectStub(std::uint32_t self, void*, std::uint32_t message) {
    auto* const words = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(message));
    const std::uint32_t args[2] = {words[0], words[1]};
    words[1] ^= 0x5500aa;
    return kit::Record(kCorrectExecuteTo, self, args, 2, false);
}
std::uint32_t __fastcall CrcStub(std::uint32_t self, void*, std::uint32_t data, std::uint32_t dwords) {
    const auto* const words = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(data));
    const std::uint32_t args[3] = {words[0], words[1], dwords};
    return kit::Record(kCrc32, self, args, 3, false);
}
std::uint32_t __fastcall SendStub(std::uint32_t self, void*, std::uint32_t to, std::uint32_t flags,
                                  std::uint32_t data, std::uint32_t size) {
    const auto* const words = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(data));
    const std::uint32_t args[6] = {to, flags, words[0], words[1], words[2], size};
    return kit::Record(0xf1000010u, self, args, 6, false);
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
    const bool allSet = r.Chance(1, 2);
    for (std::uint32_t p = 0; p < static_cast<std::uint32_t>(net::kNetPlayers); ++p) {
        b[kThis + offsetof(NetThread, max_execute_received) + p] =
            allSet || !r.Chance(1, 6) ? static_cast<std::uint8_t>(1 + r.Below(255)) : 0;
        if (r.Chance(1, 3)) {  // ties, 0 and the top
            static const std::uint32_t kSteps[] = {0, 5, 5, 0xffffffffu};
            kit::Put(b, kThis + offsetof(NetThread, max_execute_to) + 4 * p, kSteps[r.Below(4)]);
        }
    }
    r.Fill(&g_choices.list, sizeof(VectorBase));
    g_choices.list.data = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(b) + kIdBlock);
    g_choices.list.length = count;
    g_choices.resize = r.Chance(1, 4) ? 0 : 1;
    kit::Link(b, kThis + offsetof(NetThread, local_player), kPlayer);
    kit::Link(b, kPlayer, kSendVtable);
    kit::Put(b, kSendVtable + 4 * kSendSlot, Word(reinterpret_cast<const void*>(&SendStub)));
}

void CompareAll(test::Context& ctx, BroadcastFn ours, int cases) {
    kit::Stubs stubs;
    stubs.ThisOut<kSortedPlayerIds, 1>()
        .This<kIntVectorResize, 1>()
        .This<kIntVectorDestroy, 0>()
        .This<kIndexCheck, 1>()
        .Cdecl<msvc6::kOperatorNew, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    test::ScopedJump assign(kIntVectorAssign, reinterpret_cast<const void*>(&AssignStub));
    test::ScopedJump correct(kCorrectExecuteTo, reinterpret_cast<const void*>(&CorrectStub));
    test::ScopedJump crc(kCrc32, reinterpret_cast<const void*>(&CrcStub));
    kit::Compare(
        ctx, "CNetThread::BroadcastCorrectExecuteTo", cases, Setup,
        [](std::uintptr_t base, test::Rng&) {
            return Original_CNetThread_BroadcastCorrectExecuteTo(reinterpret_cast<NetThread*>(base + kThis), nullptr);
        },
        [&](std::uintptr_t base, test::Rng&) { return ours(reinterpret_cast<NetThread*>(base + kThis), nullptr); },
        0xffffffffu, Effect);
}

// Wrong: unreported players ignored instead of stopping the broadcast.
std::uint32_t __fastcall WrongBroadcast(NetThread* self, void* edx) {
    std::uint8_t saved[net::kNetPlayers];
    std::memcpy(saved, self->max_execute_received, sizeof(saved));
    std::memset(self->max_execute_received, 1, sizeof(saved));
    const std::uint32_t result = CNetThread_BroadcastCorrectExecuteTo(self, edx);
    std::memcpy(self->max_execute_received, saved, sizeof(saved));
    return result;
}

}  // namespace

S3RE_TEST(NetThreadBroadcastExecute_MatchOriginal) {
    CompareAll(ctx, &CNetThread_BroadcastCorrectExecuteTo, 400);
}

S3RE_TEST(NetThreadBroadcastExecute_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, &WrongBroadcast, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
