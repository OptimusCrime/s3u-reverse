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
//   (+0x198, CAnnounceType*; IndexCheck 0x428ee0 before each access):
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

#include "game/net/net_help_layout.h"
#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/net/net_session_layout.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
s3re::game::framework::CPlayer* __stdcall NetPlayerOfId(std::uint32_t id);         // game/net/net_small.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kDebugLog = 0x00428720;        // DebugLog (cdecl)
constexpr std::uint32_t kFirstPacketsAlways = 3;        // the first three pending packets always go
constexpr std::uint32_t kBundleDwords = 125;            // then only while the bundle is below this
constexpr int kSendTimes = 2;

// pending[index] through IndexCheck: the CAnnounceType*.
net::CAnnounceType* Pending(net::NetThread* thread, std::uint32_t index) {
    const std::uint32_t at = thread->pending.Plain()->Index(index);
    return thread->pending.At(at);
}
// The packet of pending[index] (the inlined access, no check).
std::uint8_t* PendingData(const net::NetThread* thread, std::uint32_t index) {
    return thread->pending.At(index)->data;
}

}  // namespace

using BundleNetDataServerFn = std::uint32_t(__fastcall*)(net::NetThread* self, void* edx, std::uint32_t id,
                                                         const net::ExecuteToMessage* message, std::uint32_t withStatus,
                                                         const net::PingInfoMessage* status);

void __fastcall CNetThread_BundleNetDataServer(net::NetThread* self, void* edx, std::uint32_t id,
                                                        const net::ExecuteToMessage* message, std::uint32_t withStatus,
                                                        const net::PingInfoMessage* status);

S3RE_HOOK(0x0046b5d0, CNetThread_BundleNetDataServer,decltype(&CNetThread_BundleNetDataServer), Original_CNetThread_BundleNetDataServer,
          CNetThread_BundleNetDataServer);

// Purpose: The host's packet to one player: the step message, ping
// information when needed and the packets that player has not
// acknowledged yet, checksummed and sent twice.
void __fastcall CNetThread_BundleNetDataServer(net::NetThread* self, void*, std::uint32_t id,
                                                        const net::ExecuteToMessage* message, std::uint32_t withStatus,
                                                        const net::PingInfoMessage* status) {
    net::BundlePacket packet;
    const bool queueMode = self->ttp_refused != 0;
    std::uint32_t count = 1;
    if (!queueMode) {
        std::memcpy(packet.bytes + 4, message, message->header[2]);
        count = (message->header[2] >> 2) + 1;
    }
    if ((withStatus & 0xff) != 0) {
        std::memcpy(packet.bytes + 4 * count, status, status->header[2]);
        count += status->header[2] >> 2;
    }
    if (!queueMode) {
        // 0x46b662: the pending packets.
        const std::uint32_t start = count;
        std::uint32_t index = 0;
        for (; index < self->pending.length; ++index) {
            if (index >= kFirstPacketsAlways && count >= start + kBundleDwords) {
                break;
            }
            if ((Pending(self, index)->IsAcknowledged(id) &
                 0xff) != 0) {
                continue;
            }
            Pending(self, index)->CountResend(id);
            net::CAnnounceType* const first = Pending(self, index);
            Pending(self, index);  // (the second access's IndexCheck)
            const std::uint32_t resends = first->Resends(id);
            PendingData(self, index)[3] = static_cast<std::uint8_t>(resends);
            const std::uint8_t* const record = PendingData(self, index);
            std::memcpy(packet.bytes + 4 * count, record, record[2]);
            count += PendingData(self, index)[2] >> 2;
        }
        if (self->debug_log != 0 && index < self->pending.length) {
            GameDebugLog(texts::kNetUnsentAnnounces,
                                                            self->pending.length - index);
        }
    }
    // 0x46b8a0: checksum and send.
    packet.dwords[0] = self->Crc32(packet.bytes + 4, count - 1);
    const std::uint32_t size = count * 4;
    self->bytes_sent += size;
    for (int i = 0; i < kSendTimes; ++i) {
        framework::CPlayer* const player = self->session->PlayerOfId(id);
        self->local_player->Send(player, 0, packet.dwords, size);
    }
    if (self->debug_log != 0) {
        GameDebugLog(texts::kNetBundleServerLog,
                                                        self->player_steps[self->local_index], size,
                                                        static_cast<std::uint32_t>(self->ttp_refused));
    }
}

}  // namespace s3re::game
