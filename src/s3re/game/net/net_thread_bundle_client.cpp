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
#include "game/debug_log.h"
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
std::uint32_t __fastcall CNetThread_Crc32(std::uintptr_t self, void*, std::uint32_t data,
                                          std::int32_t dwords);  // game/net/net_small.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kDebugLog = 0x00428720;    // DebugLog (cdecl)
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;  // watcom::PtrVector::IndexCheck
constexpr std::uintptr_t kCrc32 = 0x0046dbd0;       // CNetThread::Crc32(data, dwords)
constexpr std::uint32_t kSendSlot = 4;              // the sender object (+0x98)
constexpr std::uint32_t kPacketDwords = 0x9c40 / 4;
constexpr std::uint32_t kFirstPacketsAlways = 3;
constexpr std::uint32_t kBundleDwords = 125;
constexpr std::uint8_t kClientMessageType = 0x20;
constexpr int kSendTimes = 2;

#pragma pack(push, 1)
struct NetThreadClientView {
    std::uint8_t unk000[0x5c];
    std::uint32_t bytes_sent;    // +0x5c
    std::uint8_t unk060[4];
    std::uint32_t bundles_sent;  // +0x64
    std::uint8_t unk068[0x88 - 0x68];
    std::uint8_t log;            // +0x88
    std::uint8_t unk089[0x98 - 0x89];
    std::uint32_t sender;        // +0x98
    std::uint32_t slot;          // +0x9c
    std::uint32_t host_player;   // +0xa0
    std::uint8_t unk0a4[0x160 - 0xa4];
    watcom::VectorBase outgoing;  // +0x160 (objects: +4 the record)
    std::uint8_t unk17c[0x1b4 - 0x17c];
    watcom::VectorBase resend;    // +0x1b4 (objects: +0 the record)
    std::uint8_t unk1d0[4];
    std::uint32_t steps[20];      // +0x1d4
    std::uint8_t unk224[0x30c - 0x224];
    std::uint8_t queue_mode;      // +0x30c
};
#pragma pack(pop)
static_assert(offsetof(NetThreadClientView, outgoing) == 0x160);
static_assert(offsetof(NetThreadClientView, resend) == 0x1b4);
static_assert(offsetof(NetThreadClientView, steps) == 0x1d4);
static_assert(offsetof(NetThreadClientView, queue_mode) == 0x30c);

using Member4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);
using LogFn = void(__cdecl*)(std::uint32_t, ...);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Dword(std::uint32_t address) {
    return *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(address));
}
std::uint8_t* Bytes(std::uint32_t address) {
    return reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(address));
}
std::uint32_t ElementAt(const watcom::VectorBase& v, std::uint32_t index) {
    return reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(v.data))[index];
}
// outgoing[index]'s record, through IndexCheck.
std::uint32_t OutgoingRecord(NetThreadClientView* thread, std::uint32_t index) {
    const std::uint32_t at = S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
        reinterpret_cast<watcom::PtrVector*>(&thread->outgoing), nullptr, index);
    return Dword(ElementAt(thread->outgoing, at) + 4);
}

}  // namespace

using BundleNetDataClientFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t unused1,
                                                         std::uint32_t unused2);

std::uint32_t __fastcall CNetThread_BundleNetDataClient(std::uint32_t self, void* edx, std::uint32_t unused1,
                                                        std::uint32_t unused2);

S3RE_HOOK(0x0046b940, CNetThread_BundleNetDataClient, BundleNetDataClientFn, Original_CNetThread_BundleNetDataClient,
          CNetThread_BundleNetDataClient);

// Purpose: A client's packet to the host: its current step and the packets
// it still has to deliver or repeat, checksummed and sent twice.
std::uint32_t __fastcall CNetThread_BundleNetDataClient(std::uint32_t self, void*, std::uint32_t, std::uint32_t) {
    auto* const thread = reinterpret_cast<NetThreadClientView*>(static_cast<std::uintptr_t>(self));
    if (thread->queue_mode != 0) {
        return 0;
    }
    std::uint32_t packet[kPacketDwords];
    auto* const bytes = reinterpret_cast<std::uint8_t*>(packet);
    const std::uint8_t header[4] = {kClientMessageType, 0, 8, 1};
    std::memcpy(bytes + 4, header, 4);
    packet[2] = thread->steps[thread->slot];
    ++thread->bundles_sent;
    std::uint32_t count = (header[2] >> 2) + 1;
    const std::uint32_t start = count;

    // 0x46b9d1: the outgoing packets.
    std::uint32_t index = 0;
    for (; index < thread->outgoing.length; ++index) {
        if (index >= kFirstPacketsAlways && count >= start + kBundleDwords) {
            break;
        }
        ++Bytes(OutgoingRecord(thread, index))[3];
        const std::uint32_t sizeRecord = OutgoingRecord(thread, index);
        const std::uint32_t source = OutgoingRecord(thread, index);
        std::memcpy(bytes + 4 * count, Bytes(source), Bytes(sizeRecord)[2]);
        count += Bytes(OutgoingRecord(thread, index))[2] >> 2;
    }
    if (thread->log != 0 && index < thread->outgoing.length) {
        S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, LogFn)(texts::kNetUnsentAnnounces.address(),
                                                        thread->outgoing.length - index);
    }
    // 0x46baab: the packets to repeat, all of them.
    for (std::uint32_t i = 0; i < thread->resend.length; ++i) {
        const std::uint32_t record = Dword(ElementAt(thread->resend, i));
        ++Bytes(record)[3];
        std::memcpy(bytes + 4 * count, Bytes(Dword(ElementAt(thread->resend, i))),
                    Bytes(Dword(ElementAt(thread->resend, i)))[2]);
        count += Bytes(Dword(ElementAt(thread->resend, i)))[2] >> 2;
    }
    // 0x46bcc0: checksum and send.
    packet[0] = S3RE_CALL(kCrc32, CNetThread_Crc32)(self, nullptr, Word(bytes + 4), count - 1);
    const std::uint32_t size = count * 4;
    thread->bytes_sent += size;
    for (int i = 0; i < kSendTimes; ++i) {
        const std::uint32_t send = Dword(Dword(thread->sender) + 4 * kSendSlot);
        reinterpret_cast<Member4>(send)(thread->sender, nullptr, thread->host_player, 0, Word(packet), size);
    }
    if (thread->log != 0) {
        S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, LogFn)(texts::kNetBundleClientLog.address(),
                                                        thread->steps[thread->slot], size);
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
            return Original_CNetThread_BundleNetDataClient(static_cast<std::uint32_t>(base + kThis), nullptr,
                                                           r.Next32(), r.Next32());
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return ours(static_cast<std::uint32_t>(base + kThis), nullptr, r.Next32(), r.Next32());
        },
        /*eaxMask=*/0);
    return ctx.failures() - before;
}

// Wrong: the repeated packets' counters are not raised.
std::uint32_t __fastcall WrongCounter(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b) {
    auto* const thread = reinterpret_cast<NetThreadClientView*>(static_cast<std::uintptr_t>(self));
    const std::uint32_t length = thread->resend.length;
    const std::uint32_t result = CNetThread_BundleNetDataClient(self, edx, a, b);
    if (thread->queue_mode == 0 && length > 0) {
        --Bytes(Dword(ElementAt(thread->resend, 0)))[3];
    }
    return result;
}

}  // namespace

S3RE_TEST(NetBundleNetDataClient_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, &CNetThread_BundleNetDataClient, 3000), 0);
}

S3RE_TEST(NetBundleNetDataClient_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAll(probe, &WrongCounter, 3000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
