// CNetThread::BundleNetDataServer (0x0046b5d0, Dirk\Net.cpp; was
// Net_sub_46b5d0; r18-part3). thiscall (id, message*, bool withStatus,
// status*) ret 0x10; called by CNetThread::SendStepMessages 0x46b270 for
// each other player. Named from its DebugLog "NET: BundleNetDataServer
// Step: %i Size: %i  TTP: %i".
//
//   A packet in a 0x9c40-byte frame buffer: a checksum dword, then without
//   the byte +0x30c the message (its size byte +2; count = size / 4 + 1
//   dwords so far), with withStatus (a byte test) the status record at
//   dword `count` (count += size / 4). Without +0x30c the pending packets
//   (+0x198, NetPendingPacket*; IndexCheck 0x428ee0 before each access):
//   from index 0 while index < +0x1ac and not (index >= 3 and count >=
//   start + 125): unless IsAcknowledged(id) 0x49d8c0: CountResend(id)
//   0x49d8d0, the record's (*packet) byte 3 = Resends(id) 0x49d8e0, the
//   record (its size byte +2) copied at dword `count`, count += size / 4.
//   With the byte +0x88 and packets left over: DebugLog 0x428720(0x69cb0c,
//   left). Then the checksum = CNetThread::Crc32 0x46dbd0(dword 1, count -
//   1); +0x5c += count * 4; twice: the sender object +0x98's slot 4
//   (NetPlayerOfId 0x471590(+0x44, id), 0, &packet, count * 4) (its vtable
//   read before the NetPlayerOfId call). With +0x88: DebugLog(0x69cad8,
//   +0x1d4[+0x9c], count * 4, byte +0x30c). (Inlined bounds checks with
//   unreachable fallbacks, as in CheckPlayersOverdue.) EAX: unused.

#include "game/call.h"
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

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall NetPendingPacket_IsAcknowledged(std::uintptr_t self, void*,
                                                         std::uint32_t player);  // game/net/net_help_types.cpp
std::uint32_t __fastcall NetPendingPacket_CountResend(std::uintptr_t self, void*,
                                                      std::uint32_t player);  // game/net/net_help_types.cpp
std::uint32_t __fastcall NetPendingPacket_Resends(std::uintptr_t self, void*,
                                                  std::uint32_t player);  // game/net/net_help_types.cpp
std::uint32_t __stdcall NetPlayerOfId(std::uint32_t id);         // game/net/net_small.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kDebugLog = 0x00428720;        // DebugLog (cdecl)
constexpr std::uintptr_t kIsAcknowledged = 0x0049d8c0;  // NetPendingPacket::IsAcknowledged(id)
constexpr std::uintptr_t kCountResend = 0x0049d8d0;     // NetPendingPacket::CountResend(id)
constexpr std::uintptr_t kResends = 0x0049d8e0;         // NetPendingPacket::Resends(id)
constexpr std::uintptr_t kCrc32 = 0x0046dbd0;           // CNetThread::Crc32(data, dwords)
constexpr std::uintptr_t kNetPlayerOfId = 0x00471590;   // NetPlayerOfId(id)
constexpr std::uint32_t kSendSlot = 4;                  // the sender object (+0x98)
constexpr std::uint32_t kPacketDwords = 0x9c40 / 4;
constexpr std::uint32_t kFirstPacketsAlways = 3;        // the first three pending packets always go
constexpr std::uint32_t kBundleDwords = 125;            // then only while the bundle is below this
constexpr int kSendTimes = 2;

#pragma pack(push, 1)
#pragma pack(pop)

using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);
using LogFn = void(__cdecl*)(std::uint32_t, ...);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint8_t* Bytes(std::uint32_t address) {
    return reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(address));
}

// pending[index] through IndexCheck: the NetPendingPacket*.
std::uint32_t Pending(net::NetThread* thread, std::uint32_t index) {
    const std::uint32_t at = reinterpret_cast<watcom::PtrVector*>(&thread->pending)->Index(index);
    return reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(thread->pending.data))[at];
}
// A packet's record (its first dword).
std::uint32_t Record(std::uint32_t packet) {
    return *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(packet));
}
std::uint32_t PendingDirect(const net::NetThread* thread, std::uint32_t index) {
    return reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(thread->pending.data))[index];
}

}  // namespace

using BundleNetDataServerFn = std::uint32_t(__fastcall*)(net::NetThread* self, void* edx, std::uint32_t id,
                                                         const std::uint8_t* message, std::uint32_t withStatus,
                                                         const std::uint8_t* status);

std::uint32_t __fastcall CNetThread_BundleNetDataServer(net::NetThread* self, void* edx, std::uint32_t id,
                                                        const std::uint8_t* message, std::uint32_t withStatus,
                                                        const std::uint8_t* status);

S3RE_HOOK(0x0046b5d0, CNetThread_BundleNetDataServer, decltype(&CNetThread_BundleNetDataServer), Original_CNetThread_BundleNetDataServer,
          CNetThread_BundleNetDataServer);

// Purpose: The host's packet to one player: the step message, ping
// information when needed and the packets that player has not
// acknowledged yet, checksummed and sent twice.
std::uint32_t __fastcall CNetThread_BundleNetDataServer(net::NetThread* self, void*, std::uint32_t id,
                                                        const std::uint8_t* message, std::uint32_t withStatus,
                                                        const std::uint8_t* status) {
    std::uint32_t packet[kPacketDwords];
    auto* const bytes = reinterpret_cast<std::uint8_t*>(packet);
    const bool queueMode = self->ttp_refused != 0;
    std::uint32_t count = 1;
    if (!queueMode) {
        std::memcpy(bytes + 4, message, message[2]);
        count = (message[2] >> 2) + 1;
    }
    if ((withStatus & 0xff) != 0) {
        std::memcpy(bytes + 4 * count, status, status[2]);
        count += status[2] >> 2;
    }
    if (!queueMode) {
        // 0x46b662: the pending packets.
        const std::uint32_t start = count;
        std::uint32_t index = 0;
        for (; index < self->pending.length; ++index) {
            if (index >= kFirstPacketsAlways && count >= start + kBundleDwords) {
                break;
            }
            if ((S3RE_CALL(kIsAcknowledged, NetPendingPacket_IsAcknowledged)(Pending(self, index), nullptr, id) &
                 0xff) != 0) {
                continue;
            }
            S3RE_CALL(kCountResend, NetPendingPacket_CountResend)(Pending(self, index), nullptr, id);
            const std::uint32_t first = Pending(self, index);
            Pending(self, index);  // (the second access's IndexCheck)
            const std::uint32_t resends = S3RE_CALL(kResends, NetPendingPacket_Resends)(first, nullptr, id);
            Bytes(Record(PendingDirect(self, index)))[3] = static_cast<std::uint8_t>(resends);
            const std::uint8_t* const record = Bytes(Record(PendingDirect(self, index)));
            std::memcpy(bytes + 4 * count, record, record[2]);
            count += Bytes(Record(PendingDirect(self, index)))[2] >> 2;
        }
        if (self->debug_log != 0 && index < self->pending.length) {
            S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, LogFn)(texts::kNetUnsentAnnounces.address(),
                                                            self->pending.length - index);
        }
    }
    // 0x46b8a0: checksum and send.
    packet[0] = self->Crc32(Word(bytes + 4), count - 1);
    const std::uint32_t size = count * 4;
    self->bytes_sent += size;
    for (int i = 0; i < kSendTimes; ++i) {
        const std::uint32_t sender = self->local_player;
        const std::uint32_t vtable = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(sender));
        const std::uint32_t player =
            S3RE_CALL_AS(kNetPlayerOfId, NetPlayerOfId, Member1)(self->session, nullptr, id);
        const std::uint32_t send = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(vtable + 4 * kSendSlot));
        reinterpret_cast<Member4>(send)(self->local_player, nullptr, player, 0, Word(packet), size);
    }
    if (self->debug_log != 0) {
        S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, LogFn)(texts::kNetBundleServerLog.address(),
                                                        self->player_steps[self->local_index], size,
                                                        static_cast<std::uint32_t>(self->ttp_refused));
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kPackets = 0x3000;   // 8 NetPendingPacket objects (0x20 each)
constexpr std::size_t kData = 0x3100;      // the pending vector's pointers (up to 40)
constexpr std::size_t kRecords = 0x3200;   // 8 records (0x40 each)
constexpr std::size_t kMessage = 0x3600;
constexpr std::size_t kStatus = 0x3680;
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
void __cdecl LogStub(std::uint32_t format, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    const bool three = format == texts::kNetBundleServerLog.address();
    const std::uint32_t args[5] = {format, a, three ? b : 0, three ? c : 0, 0};
    kit::Record(static_cast<std::uint32_t>(kDebugLog), 0, args, 4, false);
}

void Setup(test::Rng& r, std::uint8_t* b) {
    b[kMessage + 2] = static_cast<std::uint8_t>(4 + r.Below(80));
    b[kStatus + 2] = static_cast<std::uint8_t>(4 + r.Below(80));
    const std::uint32_t length = r.Chance(1, 4) ? 0 : r.Below(41);
    kit::Put(b, kThis + 0x198 + 0x14, length);
    kit::Put(b, kThis + 0x198 + 0x10, length);
    kit::Put(b, kThis + 0x198 + 0xc, 40);
    kit::Link(b, kThis + 0x198 + 8, kData);
    for (std::uint32_t k = 0; k < 40; ++k) {
        kit::Link(b, kData + 4 * k, kPackets + 0x20 * (k % 8));
    }
    for (std::uint32_t k = 0; k < 8; ++k) {
        kit::Link(b, kPackets + 0x20 * k, kRecords + 0x40 * k);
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

int CompareAll(test::Context& ctx, BundleNetDataServerFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kNetPlayerOfId, 1>();
    test::ScopedJump crc(kCrc32, reinterpret_cast<const void*>(&CrcStub));
    test::ScopedJump log(kDebugLog, reinterpret_cast<const void*>(&LogStub));
    const auto call = [](BundleNetDataServerFn fn, std::uintptr_t base, test::Rng& r) {
        const std::uint32_t id = r.Below(20);
        const std::uint32_t withStatus = r.Chance(1, 2) ? r.Next32() & 0xffffff00u : r.Next32() | 1;
        return fn(reinterpret_cast<net::NetThread*>(base + kThis), nullptr, id,
                  reinterpret_cast<const std::uint8_t*>(base + kMessage), withStatus,
                  reinterpret_cast<const std::uint8_t*>(base + kStatus));
    };
    kit::Compare(
        ctx, "BundleNetDataServer", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) { return call(Original_CNetThread_BundleNetDataServer, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); },
        /*eaxMask=*/0);
    return ctx.failures() - before;
}

// Wrong: the bundle limit is one dword larger.
std::uint32_t __fastcall WrongLimit(net::NetThread* self, void* edx, std::uint32_t id, const std::uint8_t* message,
                                    std::uint32_t withStatus, const std::uint8_t* status) {
    auto* const thread = self;
    if (thread->pending.length > 4) {
        thread->pending.length -= 1;
        const std::uint32_t result = CNetThread_BundleNetDataServer(self, edx, id, message, withStatus, status);
        thread->pending.length += 1;
        return result;
    }
    return CNetThread_BundleNetDataServer(self, edx, id, message, withStatus, status);
}

}  // namespace

S3RE_TEST(NetBundleNetDataServer_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, &CNetThread_BundleNetDataServer, 3000), 0);
}

S3RE_TEST(NetBundleNetDataServer_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAll(probe, &WrongLimit, 3000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
