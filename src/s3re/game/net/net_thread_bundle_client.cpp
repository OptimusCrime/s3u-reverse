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
#include "game/net/net_help_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "hooks.h"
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
constexpr std::uint32_t kFirstPacketsAlways = 3;
constexpr std::uint32_t kBundleDwords = 125;
constexpr std::uint8_t kClientMessageType = 0x20;
constexpr int kSendTimes = 2;

using Member4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);

// A packet: byte 2 its size, byte 3 counts how often it was sent.
// acknowledge_vector[index]'s packet (a CAcknowledgeType's block).
std::uint8_t* RepeatedPacket(const net::NetThread* thread, std::uint32_t index) {
    return thread->acknowledge_vector.At(index)->block;
}
// outgoing[index]'s packet (a CRequestType's), through IndexCheck.
std::uint8_t* OutgoingPacket(net::NetThread* thread, std::uint32_t index) {
    const std::uint32_t at = thread->outgoing.Plain()->Index(index);
    return thread->outgoing.At(at)->packet;
}

}  // namespace

using BundleNetDataClientFn = std::uint32_t(__fastcall*)(net::NetThread* self, void* edx, std::uint32_t unused1,
                                                         const net::PingInfoMessage* unused2);

void __fastcall CNetThread_BundleNetDataClient(net::NetThread* self, void* edx, std::uint32_t unused1,
                                                        const net::PingInfoMessage* unused2);

S3RE_HOOK(0x0046b940, CNetThread_BundleNetDataClient,decltype(&CNetThread_BundleNetDataClient), Original_CNetThread_BundleNetDataClient,
          CNetThread_BundleNetDataClient);

// Purpose: A client's packet to the host: its current step and the packets
// it still has to deliver or repeat, checksummed and sent twice.
void __fastcall CNetThread_BundleNetDataClient(net::NetThread* self, void*, std::uint32_t, const net::PingInfoMessage*) {
    if (self->ttp_refused != 0) {
        return;
    }
    net::BundlePacket packet;
    const std::uint8_t header[4] = {kClientMessageType, 0, 8, 1};
    std::memcpy(packet.bytes + 4, header, 4);
    packet.dwords[2] = self->player_steps[self->local_index];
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
        std::memcpy(packet.bytes + 4 * count, source, sizePacket[2]);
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
        std::memcpy(packet.bytes + 4 * count, repeated, repeated[2]);
        count += RepeatedPacket(self, i)[2] >> 2;
    }
    // 0x46bcc0: checksum and send.
    packet.dwords[0] = self->Crc32(packet.bytes + 4, count - 1);
    const std::uint32_t size = count * 4;
    self->bytes_sent += size;
    for (int i = 0; i < kSendTimes; ++i) {
        self->local_player->Send(self->host_player, 0, packet.dwords, size);
    }
    if (self->debug_log != 0) {
        GameDebugLog(texts::kNetBundleClientLog,
                                                        self->player_steps[self->local_index], size);
    }
}

}  // namespace s3re::game
