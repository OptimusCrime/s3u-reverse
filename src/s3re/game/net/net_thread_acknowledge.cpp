// CNetThread::OnNetAcknowledge (0x0046d190; was Net_sub_46d190; Dirk\Net.cpp,
// wip/r18-part4). thiscall (message, player) ret 8: the handler of net
// message 0x13 (CNetThread::Step 0x46b9b0 ignores EAX).
//
//   ttp_refused (+0x30c) set: with debug logging DebugLog "NET: Acknowledge
//     due to TTP not accepted"; nothing else.
//   Otherwise: with debug logging DebugLog "NET: OnNetAcknowledge %i %i %i"
//     (player, message bytes +4, +5); acknowledges (+0x70) + 1. The pending
//     packets (+0x198, a vector of NetPendingPacket pointers; the length
//     re-read) are searched for the first whose data (its +0) has the
//     message's bytes +4 and +5 at +4 and +5 (the inlined operator[]'s
//     out-of-range paths are unreachable). None: unmatched (+0x7c) + 1.
//     Found: unless IsAcknowledged(player) (0x49d8c0, AL), the ping
//     0x46ec90(player, now (+0x378) - its send time (0x49d8f0)); then
//     Acknowledge(player) (0x49d890, AL): false: done; true (all players
//     acknowledged): the packet removed from the vector (find, slot 3 with
//     mode 1, on a non-empty vector; found: the later pointers moved down
//     (signed compare with length - 1), length and filled - 1), its data
//     freed (0x49d870) and the packet deleted (operator delete).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall NetPendingPacket_IsAcknowledged(std::uintptr_t self, void*,
                                                         std::uint32_t player);  // game/net/net_help_types.cpp
std::uint32_t __fastcall GetMemberDword2C(std::uintptr_t self, void*);           // game/net/net_help_types.cpp
std::uint32_t __fastcall CNetThread_OnPingTimeReceived(::s3re::game::net::NetThread* self, void*,
                                                       std::uint32_t player,
                                                       std::uint32_t ping);  // game/net/net_thread_ping.cpp
std::uint32_t __fastcall NetPendingPacket_Acknowledge(std::uintptr_t self, void*,
                                                      std::uint32_t player);     // game/net/net_help_types.cpp
std::uint32_t __fastcall NetPendingPacket_FreeData(std::uintptr_t self, void*);  // game/net/net_help_types.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using net::NetThread;
using watcom::VectorBase;

constexpr std::uintptr_t kIsAcknowledged = 0x0049d8c0;  // NetPendingPacket::IsAcknowledged(player)
constexpr std::uintptr_t kSendTime = 0x0049d8f0;        // GetMemberDword2C: the packet's send time
constexpr std::uintptr_t kAcknowledge = 0x0049d890;     // NetPendingPacket::Acknowledge(player)
constexpr std::uintptr_t kFreeData = 0x0049d870;        // NetPendingPacket::FreeData
constexpr std::uintptr_t kPingReceived = 0x0046ec90;    // CNetThread::OnPingTimeReceived(player, ping ms) (ours)
constexpr std::uint32_t kFindSlot = 3;
constexpr std::uint32_t kFindExact = 1;

#pragma pack(push, 1)
// The members of CNetThread used here besides net_thread_layout.h's.
struct AckView {
    std::uint8_t unk000[0x70];
    std::uint32_t acknowledges;  // +0x70 OnNetAcknowledge calls (not refused)
    std::uint8_t unk074[0x7c - 0x74];
    std::uint32_t unmatched;     // +0x7c acknowledges without a pending packet
    std::uint8_t unk080[0x198 - 0x80];
    VectorBase pending;          // +0x198 WCValOrderedVector<NetPendingPacket*>
};
#pragma pack(pop)
static_assert(offsetof(AckView, acknowledges) == 0x70);
static_assert(offsetof(AckView, unmatched) == 0x7c);
static_assert(offsetof(AckView, pending) == 0x198);

using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t* Words(std::uint32_t address) { return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(address)); }

// 0x46d2ce..0x46d32b: the inlined removal of `packet` from the vector.
void RemovePending(VectorBase* pending, std::uint32_t packet) {
    std::int32_t pos = 0;
    if (pending->length == 0) {
        return;
    }
    std::uint32_t value = packet;
    const std::uint32_t find = Words(Words(Word(pending))[0])[kFindSlot];
    if (reinterpret_cast<Member3>(find)(Word(pending), nullptr, Word(&value), kFindExact, Word(&pos)) == 0) {
        return;
    }
    for (; pos < static_cast<std::int32_t>(pending->length - 1); ++pos) {
        Words(pending->data)[pos] = Words(pending->data)[pos + 1];
    }
    --pending->length;
    --pending->filled;
}

}  // namespace

std::uint32_t __fastcall CNetThread_OnNetAcknowledge(NetThread* self, void* edx, const std::uint8_t* message,
                                                     std::uint32_t player);
using OnNetAcknowledgeFn = decltype(&CNetThread_OnNetAcknowledge);

S3RE_HOOK(0x0046d190, CNetThread_OnNetAcknowledge, OnNetAcknowledgeFn, Original_CNetThread_OnNetAcknowledge,
          CNetThread_OnNetAcknowledge);

// Purpose: A player acknowledged one of our guaranteed packets: records its
// ping and, once every player has acknowledged it, drops the packet from
// the resend list.
std::uint32_t __fastcall CNetThread_OnNetAcknowledge(NetThread* self, void*, const std::uint8_t* message,
                                                     std::uint32_t player) {
    auto* const view = reinterpret_cast<AckView*>(self);
    if (self->ttp_refused != 0) {
        if (self->debug_log != 0) {
            GameDebugLog(texts::kNetAcknowledgeRefused);
        }
        return 0;
    }
    if (self->debug_log != 0) {
        GameDebugLog(texts::kNetOnNetAcknowledge, player, static_cast<std::uint32_t>(message[4]),
                     static_cast<std::uint32_t>(message[5]));
    }
    ++view->acknowledges;
    std::uint32_t packet = 0;
    for (std::uint32_t i = 0; i < view->pending.length && packet == 0; ++i) {
        packet = Words(view->pending.data)[i];
        const auto* const data = reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(Words(packet)[0]));
        if (data[4] != message[4] || data[5] != message[5]) {
            packet = 0;
        }
    }
    if (packet == 0) {
        return ++view->unmatched;
    }
    if ((S3RE_CALL(kIsAcknowledged, NetPendingPacket_IsAcknowledged)(packet, nullptr, player) & 0xff) == 0) {
        const std::uint32_t sent = S3RE_CALL(kSendTime, GetMemberDword2C)(packet, nullptr);
        S3RE_CALL(kPingReceived, CNetThread_OnPingTimeReceived)(reinterpret_cast<net::NetThread*>(self), nullptr,
                                                                player, self->now - sent);
    }
    if ((S3RE_CALL(kAcknowledge, NetPendingPacket_Acknowledge)(packet, nullptr, player) & 0xff) == 0) {
        return 0;
    }
    RemovePending(&view->pending, packet);
    S3RE_CALL(kFreeData, NetPendingPacket_FreeData)(packet, nullptr);
    return msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(packet)));
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the thread at kThis in a random
// buffer; 0..6 pending packets (objects in the buffer whose data share the
// message's bytes now and then); the packet calls, the ping and
// operator delete recording stubs (the two predicates per case); the
// vector's find a stub that looks the pointer up (or fails); DebugLog a
// stub recording its format and, for the 4-argument one, the values.
// EAX not compared (the dispatcher ignores it).
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uintptr_t kDebugLog = 0x00428720;
constexpr std::size_t kMessage = 0x0100;
constexpr std::size_t kPendingBlock = 0x0200;  // up to 8 pointers
constexpr std::size_t kPackets = 0x0300;       // packet objects (0x10 bytes each)
constexpr std::size_t kPacketData = 0x0400;    // their data (0x10 bytes each)
constexpr std::size_t kVectorVtable = 0x3b00;

struct Plan {
    std::uint32_t acknowledged, allDone;
    bool findFails;
};
Plan g_plan;

std::uint32_t __cdecl DebugLogStub(std::uint32_t format, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    const bool four = format == texts::kNetOnNetAcknowledge.address();
    const std::uint32_t args[4] = {format, four ? a : 0, four ? b : 0, four ? c : 0};
    return kit::Record(kDebugLog, 0, args, 4, false);
}

std::uint32_t __fastcall FindStub(std::uint32_t self, void*, std::uint32_t value, std::uint32_t mode,
                                  std::uint32_t pos) {
    const auto* const vector = reinterpret_cast<const VectorBase*>(static_cast<std::uintptr_t>(self));
    const std::uint32_t wanted = Words(value)[0];
    std::uint32_t found = 0;
    if (!g_plan.findFails) {
        for (std::uint32_t i = 0; i < vector->length; ++i) {
            if (Words(vector->data)[i] == wanted) {
                Words(pos)[0] = i;
                found = 1;
                break;
            }
        }
    }
    const std::uint32_t args[3] = {wanted, mode, Words(pos)[0]};
    kit::Record(0xf3000000u, self, args, 3, false);
    return found;
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    switch (call.callee) {
    case kIsAcknowledged:
        return g_plan.acknowledged ^ 0x1234500;
    case kAcknowledge:
        return g_plan.allDone ^ 0x6543200;
    default:
        return call.callee ^ call.self;
    }
}

void Setup(test::Rng& r, std::uint8_t* b) {
    const auto base = reinterpret_cast<std::uintptr_t>(b);
    auto* const view = reinterpret_cast<AckView*>(b + kThis);
    b[kThis + offsetof(NetThread, ttp_refused)] = r.Chance(1, 5) ? 1 : 0;
    b[kThis + offsetof(NetThread, debug_log)] = r.Chance(1, 2) ? static_cast<std::uint8_t>(1 + r.Below(255)) : 0;
    const std::uint32_t count = r.Chance(1, 6) ? 0 : r.Below(7);
    view->pending.vtable = static_cast<std::uint32_t>(base + kVectorVtable);
    kit::Put(b, kVectorVtable + 4 * kFindSlot, Word(reinterpret_cast<const void*>(&FindStub)));
    view->pending.data = static_cast<std::uint32_t>(base + kPendingBlock);
    view->pending.length = count;
    view->pending.filled = static_cast<std::int32_t>(count + r.Below(3));
    for (std::uint32_t i = 0; i < 8; ++i) {
        kit::Link(b, kPendingBlock + 4 * i, kPackets + 0x10 * i);
        kit::Link(b, kPackets + 0x10 * i, kPacketData + 0x10 * i);
        b[kPacketData + 0x10 * i + 4] = static_cast<std::uint8_t>(r.Below(3));
        b[kPacketData + 0x10 * i + 5] = static_cast<std::uint8_t>(r.Below(3));
    }
    b[kMessage + 4] = static_cast<std::uint8_t>(r.Below(3));
    b[kMessage + 5] = static_cast<std::uint8_t>(r.Below(3));
    g_plan.acknowledged = r.Chance(1, 2) ? 0 : 1 + r.Below(255);
    g_plan.allDone = r.Chance(1, 3) ? 0 : 1 + r.Below(255);
    g_plan.findFails = r.Chance(1, 8);
}

void CompareAll(test::Context& ctx, OnNetAcknowledgeFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kIsAcknowledged, 1>()
        .This<kSendTime, 0>()
        .This<kAcknowledge, 1>()
        .This<kFreeData, 0>()
        .This<kPingReceived, 2>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    test::ScopedJump log(kDebugLog, reinterpret_cast<const void*>(&DebugLogStub));
    kit::Compare(
        ctx, "CNetThread::OnNetAcknowledge", cases, Setup,
        [](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t player = r.Below(20);
            return Original_CNetThread_OnNetAcknowledge(reinterpret_cast<NetThread*>(base + kThis), nullptr,
                                                        reinterpret_cast<const std::uint8_t*>(base + kMessage), player);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t player = r.Below(20);
            return ours(reinterpret_cast<NetThread*>(base + kThis), nullptr,
                        reinterpret_cast<const std::uint8_t*>(base + kMessage), player);
        },
        0, Effect);
}

// Wrong: only the message's byte +4 compared.
std::uint32_t __fastcall WrongAcknowledge(NetThread* self, void* edx, const std::uint8_t* message,
                                          std::uint32_t player) {
    const auto* const view = reinterpret_cast<const AckView*>(self);
    std::uint8_t copy[8];
    std::memcpy(copy, message, sizeof(copy));
    for (std::uint32_t i = 0; i < view->pending.length; ++i) {
        const auto* const data = reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(Words(Words(view->pending.data)[i])[0]));
        if (data[4] == message[4]) {
            copy[5] = data[5];
            break;
        }
    }
    return CNetThread_OnNetAcknowledge(self, edx, copy, player);
}

}  // namespace

S3RE_TEST(NetThreadAcknowledge_MatchOriginal) {
    CompareAll(ctx, &CNetThread_OnNetAcknowledge, 400);
}

S3RE_TEST(NetThreadAcknowledge_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, &WrongAcknowledge, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
