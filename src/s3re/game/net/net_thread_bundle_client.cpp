// CNetThread::BundleNetDataClient (0x0046b940, Dirk\Net.cpp; was
// Net_sub_46b940; r18-part3). thiscall (unused, unused) ret 8; called by
// CNetThread::SendStepMessages 0x46b270 on a client (with 0 and the status
// buffer, which it never reads). Named from its DebugLog "NET:
// BundleNetDataClient %i %i".
//
//   With the byte +0x30c nothing. Else a packet in a 0x9c40-byte frame
//   buffer: a checksum dword, a message {0x20, 0, 8, 1, +0x1d4[+0x9c]} (3
//   dwords so far); +0x64 counted up. The outgoing packets (+0x160; each
//   object's +4 is its record; IndexCheck 0x428ee0 before each access):
//   from index 0 while index < +0x174 and not (index >= 3 and count >=
//   start + 125): the record's byte 3 counted up, the record (size byte +2)
//   copied at dword `count`, count += size / 4. With the byte +0x88 and
//   packets left over: DebugLog 0x428720(0x69cb0c, left). Then every packet
//   of the vector +0x1b4 (length +0x1c8; each object's +0 is its record;
//   inlined bounds checks only, their fallbacks unreachable): byte 3 counted
//   up, copied, count += size / 4. Checksum = CNetThread::Crc32 0x46dbd0
//   (dword 1, count - 1); +0x5c += count * 4; twice the sender object
//   +0x98's slot 4 (+0xa0, 0, &packet, count * 4). With +0x88:
//   DebugLog(0x69cb2c, +0x1d4[+0x9c], count * 4). EAX: unused.

#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <tuple>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kDebugLog = 0x00428720;    // DebugLog (cdecl)
constexpr std::uint32_t kPacketDwords = 0x9c40 / 4;
constexpr std::uint32_t kFirstPacketsAlways = 3;
constexpr std::uint32_t kBundleDwords = 125;
constexpr std::uint8_t kClientMessageType = 0x20;
constexpr int kSendTimes = 2;

#pragma pack(push, 1)
#pragma pack(pop)

using Member4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);

#if S3RE_WITH_TESTS
std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
#endif  // S3RE_WITH_TESTS
// A packet: byte 2 its size, byte 3 counts how often it was sent.
// An element of `outgoing` (a CRequestType).
struct OutgoingRecord {
    std::uint32_t vtable;
    std::uint8_t* packet;  // +0x04
};
// An element of `acknowledge_vector`: the packet comes first.
struct RepeatRecord {
    std::uint8_t* packet;  // +0x00
};
template <typename Record>
std::uint8_t* PacketAt(const watcom::VectorBase& v, std::uint32_t index) {
    return static_cast<Record* const*>(v.data)[index]->packet;
}
std::uint8_t* RepeatedPacket(const net::NetThread* thread, std::uint32_t index) {
    return PacketAt<RepeatRecord>(thread->acknowledge_vector, index);
}
// outgoing[index]'s packet, through IndexCheck.
std::uint8_t* OutgoingPacket(net::NetThread* thread, std::uint32_t index) {
    const std::uint32_t at = thread->outgoing.Index(index);
    return PacketAt<OutgoingRecord>(thread->outgoing, at);
}

}  // namespace

using BundleNetDataClientFn = std::uint32_t(__fastcall*)(net::NetThread* self, void* edx, std::uint32_t unused1,
                                                         const std::uint8_t* unused2);

void __fastcall CNetThread_BundleNetDataClient(net::NetThread* self, void* edx, std::uint32_t unused1,
                                                        const std::uint8_t* unused2);

S3RE_HOOK(0x0046b940, CNetThread_BundleNetDataClient,decltype(&CNetThread_BundleNetDataClient), Original_CNetThread_BundleNetDataClient,
          CNetThread_BundleNetDataClient);

// Purpose: A client's packet to the host: its current step and the packets
// it still has to deliver or repeat, checksummed and sent twice.
void __fastcall CNetThread_BundleNetDataClient(net::NetThread* self, void*, std::uint32_t, const std::uint8_t*) {
    if (self->ttp_refused != 0) {
        return;
    }
    std::uint32_t packet[kPacketDwords];
    auto* const bytes = reinterpret_cast<std::uint8_t*>(packet);
    const std::uint8_t header[4] = {kClientMessageType, 0, 8, 1};
    std::memcpy(bytes + 4, header, 4);
    packet[2] = self->player_steps[self->local_index];
    ++self->bundles_sent;
    std::uint32_t count = (header[2] >> 2) + 1;
    const std::uint32_t start = count;

    // 0x46b9d1: the outgoing packets.
    std::uint32_t index = 0;
    for (; index < self->outgoing.length; ++index) {
        if (index >= kFirstPacketsAlways && count >= start + kBundleDwords) {
            break;
        }
        ++OutgoingPacket(self, index)[3];
        const std::uint8_t* const sizePacket = OutgoingPacket(self, index);
        const std::uint8_t* const source = OutgoingPacket(self, index);
        std::memcpy(bytes + 4 * count, source, sizePacket[2]);
        count += OutgoingPacket(self, index)[2] >> 2;
    }
    if (self->debug_log != 0 && index < self->outgoing.length) {
        GameDebugLog(texts::kNetUnsentAnnounces,
                                                        self->outgoing.length - index);
    }
    // 0x46baab: the packets to repeat, all of them.
    for (std::uint32_t i = 0; i < self->acknowledge_vector.length; ++i) {
        ++RepeatedPacket(self, i)[3];
        const std::uint8_t* const repeated = RepeatedPacket(self, i);
        std::memcpy(bytes + 4 * count, repeated, repeated[2]);
        count += RepeatedPacket(self, i)[2] >> 2;
    }
    // 0x46bcc0: checksum and send.
    packet[0] = self->Crc32(bytes + 4, count - 1);
    const std::uint32_t size = count * 4;
    self->bytes_sent += size;
    for (int i = 0; i < kSendTimes; ++i) {
        self->local_player->Send(self->host_player, 0, packet, size);
    }
    if (self->debug_log != 0) {
        GameDebugLog(texts::kNetBundleClientLog,
                                                        self->player_steps[self->local_index], size);
    }
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kSendSlot = 4;              // the sender object (+0x98)

constexpr std::uintptr_t kCrc32 = 0x0046dbd0;       // CNetThread::Crc32(data, dwords)

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kObjects = 0x3000;  // 8 objects (8 bytes each: record pointers at +0 and +4)
constexpr std::size_t kDataA = 0x3100;    // the outgoing vector's pointers (up to 40)
constexpr std::size_t kDataB = 0x31c0;    // the repeat vector's pointers (up to 8)
constexpr std::size_t kRecords = 0x3200;  // 8 records (0x40 each)
constexpr std::size_t kSenderVt = 0x3700;
constexpr std::size_t kSender = 0x3740;

std::uint32_t Hash(std::uint32_t address, std::uint32_t bytes) {
    std::uint32_t hash = 2166136261u;
    for (std::uint32_t i = 0; i < bytes; ++i) {
        hash = (hash ^ reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(address))[i]) * 16777619u;
    }
    return hash;
}

std::uint32_t __fastcall CrcStub(std::uint32_t self, void*, std::uint32_t data, std::uint32_t dwords) {
    const std::uint32_t args[3] = {dwords, Hash(data, dwords * 4), 0};
    return kit::Record(static_cast<std::uint32_t>(kCrc32), self, args, 2, false);
}
std::uint32_t __fastcall SendStub(std::uint32_t self, void*, std::uint32_t player, std::uint32_t zero,
                                  std::uint32_t packet, std::uint32_t size) {
    const std::uint32_t args[5] = {player, zero, size, Hash(packet, size), 0};
    return kit::Record(0xf0000000u + 4 * kSendSlot, self, args, 4, false);
}
void __cdecl LogStub(std::uint32_t format, std::uint32_t a, std::uint32_t b) {
    const bool two = format == texts::kNetBundleClientLog.address();
    const std::uint32_t args[4] = {format, a, two ? b : 0, 0};
    kit::Record(static_cast<std::uint32_t>(kDebugLog), 0, args, 3, false);
}

void Setup(test::Rng& r, std::uint8_t* b) {
    const std::uint32_t lengthA = r.Chance(1, 4) ? 0 : r.Below(41);
    const std::uint32_t lengthB = r.Chance(1, 3) ? 0 : r.Below(9);
    for (const auto& [vector, data, length] :
         {std::tuple<std::size_t, std::size_t, std::uint32_t>{kThis + 0x160, kDataA, lengthA},
          std::tuple<std::size_t, std::size_t, std::uint32_t>{kThis + 0x1b4, kDataB, lengthB}}) {
        kit::Put(b, vector + 0x14, length);
        kit::Put(b, vector + 0x10, length);
        kit::Put(b, vector + 0xc, 40);
        kit::Link(b, vector + 8, data);
    }
    for (std::uint32_t k = 0; k < 40; ++k) {
        kit::Link(b, kDataA + 4 * k, kObjects + 8 * (k % 8));
    }
    for (std::uint32_t k = 0; k < 8; ++k) {
        kit::Link(b, kDataB + 4 * k, kObjects + 8 * ((k * 3) % 8));
        kit::Link(b, kObjects + 8 * k, kRecords + 0x40 * ((k + 1) % 8));
        kit::Link(b, kObjects + 8 * k + 4, kRecords + 0x40 * k);
        b[kRecords + 0x40 * k + 2] = static_cast<std::uint8_t>(4 + r.Below(56));
    }
    kit::Put(b, kThis + 0x9c, r.Below(20));
    for (std::uint32_t slot = 0; slot < 8; ++slot) {
        kit::Put(b, kSenderVt + 4 * slot, slot == kSendSlot ? Word(reinterpret_cast<const void*>(&SendStub)) : 0);
    }
    kit::Link(b, kSender, kSenderVt);
    kit::Link(b, kThis + 0x98, kSender);
    for (const std::size_t flag : {kThis + 0x88, kThis + 0x30c}) {
        if (r.Chance(1, 2)) {
            b[flag] = 0;
        }
    }
}

int CompareAll(test::Context& ctx, BundleNetDataClientFn ours, int cases) {
    const int before = ctx.failures();
    test::ScopedJump crc(kCrc32, reinterpret_cast<const void*>(&CrcStub));
    test::ScopedJump log(kDebugLog, reinterpret_cast<const void*>(&LogStub));
    kit::Compare(
        ctx, "BundleNetDataClient", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = r.Next32();
            const auto* const b = reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(r.Next32()));
            return Original_CNetThread_BundleNetDataClient(reinterpret_cast<net::NetThread*>(base + kThis), nullptr, a, b);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = r.Next32();
            const auto* const b = reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(r.Next32()));
            return ours(reinterpret_cast<net::NetThread*>(base + kThis), nullptr, a, b);
        },
        /*eaxMask=*/0);
    return ctx.failures() - before;
}

// Wrong: the repeated packets' counters are not raised.
std::uint32_t __fastcall WrongCounter(net::NetThread* self, void* edx, std::uint32_t a, const std::uint8_t* b) {
    auto* const thread = self;
    const std::uint32_t length = thread->acknowledge_vector.length;
    CNetThread_BundleNetDataClient(self, edx, a, b);
    const std::uint32_t result = 0;
    if (thread->ttp_refused == 0 && length > 0) {
        --RepeatedPacket(thread, 0)[3];
    }
    return result;
}

}  // namespace

S3RE_TEST(NetBundleNetDataClient_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, test::AnyFunction(&CNetThread_BundleNetDataClient), 3000), 0);
}

S3RE_TEST(NetBundleNetDataClient_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAll(probe, &WrongCounter, 3000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
