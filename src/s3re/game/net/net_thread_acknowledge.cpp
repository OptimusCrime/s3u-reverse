// CNetThread::OnNetAcknowledge (0x0046d190; was Net_sub_46d190; Dirk\Net.cpp,
// wip/r18-part4). thiscall (message, player) ret 8: the handler of net
// message 0x13 (CNetThread::Step 0x46b9b0 ignores EAX).
//
//   ttp_refused (+0x30c) set: with debug logging DebugLog "NET: Acknowledge
//     due to TTP not accepted"; nothing else.
//   Otherwise: with debug logging DebugLog "NET: OnNetAcknowledge %i %i %i"
//     (player, message bytes +4, +5); acknowledges (+0x70) + 1. The pending
//     packets (+0x198, a vector of CAnnounceType pointers; the length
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

#include "game/net/net_help_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
}  // namespace s3re::game

namespace s3re::game {

namespace {

using net::NetThread;
using watcom::VectorBase;

constexpr std::uintptr_t kIsAcknowledged = 0x0049d8c0;  // CAnnounceType::IsAcknowledged(player)
constexpr std::uintptr_t kSendTime = 0x0049d8f0;        // GetMemberDword2C: the packet's send time
constexpr std::uintptr_t kAcknowledge = 0x0049d890;     // CAnnounceType::Acknowledge(player)
constexpr std::uintptr_t kFreeData = 0x0049d870;        // CAnnounceType::FreeData
constexpr std::uintptr_t kPingReceived = 0x0046ec90;    // CNetThread::OnPingTimeReceived(player, ping ms) (ours)
constexpr std::uint32_t kFindSlot = 3;
constexpr auto kFindExact = static_cast<watcom::FindMode>(1);

// The members of CNetThread used here besides net_thread_layout.h's.

using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

// 0x46d2ce..0x46d32b: the inlined removal of `packet` from the vector.
void RemovePending(net::AnnounceVector* pending, net::CAnnounceType* packet) {
    std::int32_t pos = 0;
    if (pending->length == 0) {
        return;
    }
    void* value = packet;
    if (pending->Find(&value, kFindExact, &pos) == 0) {
        return;
    }
    for (; pos < static_cast<std::int32_t>(pending->length - 1); ++pos) {
        (*pending)[pos] = (*pending)[pos + 1];
    }
    --pending->length;
    --pending->filled;
}

}  // namespace

void __fastcall CNetThread_OnNetAcknowledge(NetThread* self, void* edx, const std::uint8_t* message,
                                                     std::uint32_t player);
using OnNetAcknowledgeFn = decltype(&CNetThread_OnNetAcknowledge);

S3RE_HOOK(0x0046d190, CNetThread_OnNetAcknowledge, decltype(&CNetThread_OnNetAcknowledge), Original_CNetThread_OnNetAcknowledge,
          CNetThread_OnNetAcknowledge);

// Purpose: A player acknowledged one of our guaranteed packets: records its
// ping and, once every player has acknowledged it, drops the packet from
// the resend list.
void __fastcall CNetThread_OnNetAcknowledge(NetThread* self, void*, const std::uint8_t* message,
                                                     std::uint32_t player) {
    net::NetThread* const view = self;
    if (self->ttp_refused != 0) {
        if (self->debug_log != 0) {
            GameDebugLog(texts::kNetAcknowledgeRefused);
        }
        return;
    }
    if (self->debug_log != 0) {
        GameDebugLog(texts::kNetOnNetAcknowledge, player, static_cast<std::uint32_t>(message[4]),
                     static_cast<std::uint32_t>(message[5]));
    }
    ++view->acknowledges;
    net::CAnnounceType* packet = nullptr;
    for (std::uint32_t i = 0; i < view->pending.length && packet == nullptr; ++i) {
        packet = view->pending.At(i);
        const std::uint8_t* const data = packet->data;
        if (data[4] != message[4] || data[5] != message[5]) {
            packet = nullptr;
        }
    }
    if (packet == nullptr) {
        ++view->unmatched;
        return;
    }
    if ((packet->IsAcknowledged(player) & 0xff) == 0) {
        const std::uint32_t sent = packet->GetSentTime();
        self->OnPingTimeReceived(player, self->now - sent);
    }
    if ((packet->Acknowledge(player) & 0xff) == 0) {
        return;
    }
    RemovePending(&view->pending, packet);
    packet->FreeData();
    msvc6::GameOperatorDelete(packet);
}

}  // namespace s3re::game
