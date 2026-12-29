// CNetThread::UpdatePlayerPresence (0x0046e290; was Net_sub_46e290; Dirk\Net.cpp,
// r20-part3): thiscall () ret 0; callers CNetThread::Step 0x46ab50,
// ReceivePackets 0x46ada0 and MarkPlayerAndUpdate 0x46c6c0 (EAX clobbered
// or passed on; left over here).
//
// For each player p (0..19):
//   alive = not marked (+0x251[p]) and packets came from it (+0x23d[p]) and
//   the game settings still have it as a network player
//   (Net_IsLocalPlayerId 0x470440(p), AL; ECX = the session +0x44, unused).
//   The local player (+0x9c) not alive: DebugLog "NET: ACHTUNG, der lokale
//   Spieler ist nicht aktiv %i". +0x251[p] = 0, +0x23d[p] = alive (the AL
//   as it is).(the AL
//   as it is, not only 0 / 1).
//   alive but not active before: ThrowAssertmentFailed("Es dürfen keine
//   Spieler hinzustossen", Net.cpp, 1875) (can't happen: alive needs it).
//   Not alive but active before (the player has left):
//   - DebugLog "NET: player %u has left the game" and "NET: %u announces
//     pending" (the pending packets, +0x198);
//   - every pending packet acknowledged in its name (Acknowledge 0x49d890,
//     AL: now acknowledged by everyone) is removed (the inlined removeAt:
//     the checked index, the later pointers moved down (signed compare with
//     length - 1), length and filled - 1; with length 0 the empty error hook
//     0x59f200) and, when not null, its data freed (0x49d870) and the packet
//     deleted;
//   - with debug logging (+0x88): "NET: now %u announces pending", "NET:
//     first for step %u" (the first packet's data dword +6) and per packet
//     "NET: NoAck %i: (%i %i) %i ... %i" (index, its data bytes +4 / +5,
//     IsAcknowledged 0x49d8c0 for players 0..10, called from 10 down to 0);
//   - net -> logic message {5, p, 8, 0, 0} (MessageQueue::Push 0x4309c0(msg,
//     2, 0) on +0x4c);
//   - with +0xa4 and GameSettings::HasPlayerId(p) (AL): the player's record
//     (NetPlayerOfId 0x471590(p), ECX the session) dynamic_cast from
//     DirectX::CPlayer to DirectX::CRemotePlayer (__RTDynamicCast 0x61f9f0):
//     a remote player: looked up and cast again, its slot 3; otherwise
//     looked up again, its slot 1;
//   - with ttp_refused (+0x30c) and +0xa4: BroadcastCorrectExecuteTo
//     0x46f250;
//   - p is the time server (+0xa8): +0xa0 = 0, +0xa8 = -1, ttp_refused = 1,
//     +0x310 = now (+0x378), DebugLog "NET: TTP activated"; when playing
//     back events (+0x8a): +0x8a = 0, message {4, 1, 4, 1} (1 dword) pushed,
//     with debug logging "NET: EventPlayback stopped due to lost
//     timeserver".
// Then, with no host record (+0xa0) and +0xa4 clear: DebugLog "NET: No
// TimeServer %i" (ttp_refused); when the settings say we may take over
// (0x470e00, a forwarder to GameSettings 0x4318a0; AL): DebugLog "NET: Ich
// bin der neue TimeServer", +0xa8 = the local index, +0xa4 = 1, a NewHost
// message {0x16, local index, 8, 0, last step (+0x224)} and a 12-byte
// packet {CRC-32 (Crc32 0x46dbd0 over the next two dwords), the message's
// two dwords} sent through the local player (+0x98, slot 4 (0, 1, packet,
// 12)), DebugLog "NET: NewHost sent", the MaxExecuteTo steps (+0x314, 20
// dwords) and flags (+0x364, 20 bytes) cleared, OnNetNewHost 0x46d6a0(msg,
// +0xa8).
//
// The debug dump reads the packet once through the checked operator[]
// 0x428ee0 and eleven more times through inlined copies whose out-of-range
// paths can't run (the index is below the length; nothing in the dump
// changes the vector); ours reads the element directly for those.

#include "game/net/net_help_layout.h"
#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/net/net_session_layout.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/logic/message_queue.h"
#include "game/net/net_thread_layout.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/dynamic_cast.h"
#include "msvc6/game_heap.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
namespace rtti {
struct TypeDescriptor;
}  // namespace rtti
}  // namespace s3re::msvc6
namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti
namespace s3re::game {
s3re::game::framework::CPlayer* __stdcall NetPlayerOfId(std::uint32_t id);  // game/net/net_small.cpp
void NoOp();                                                                     // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall CNetThread_Crc32(net::NetThread* self, void*, const void* data,
                                          std::int32_t dwords);  // game/net/net_small.cpp
void __fastcall CNetThread_OnNetNewHost(net::NetThread* self, void*, const net::NewHostMessage*,
                                                 std::uint32_t player);  // game/net/net_session_small.cpp
std::uint32_t __stdcall Net_IsLocalPlayerId(std::uint32_t id);           // game/net/net_small.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
std::uint32_t __cdecl StaticInit_7a7a18_470e00();  // msvc6/static_stub_others.cpp
}  // namespace s3re::msvc6
namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kIsNetPlayer = 0x00470440;       // Net_IsLocalPlayerId(p) (AL)
constexpr std::uintptr_t kAcknowledge = 0x0049d890;       // CAnnounceType::Acknowledge(p) (AL)
constexpr std::uintptr_t kIsAcknowledged = 0x0049d8c0;    // CAnnounceType::IsAcknowledged(p) (AL)
constexpr std::uintptr_t kFreeData = 0x0049d870;          // CAnnounceType::FreeData
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;       // __RTDynamicCast (cdecl, 5 arguments)
constexpr std::uintptr_t kMayBecomeHost = 0x00470e00;     // a forwarder to GameSettings 0x4318a0 (AL)
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // Win32::ThrowAssertmentFailed (fastcall)

constexpr int kPlayers = 20;
constexpr std::uint32_t kAckDumpPlayers = 11;  // the NoAck log shows players 0..10
constexpr std::uint32_t kAssertLine = 1875;    // Net.cpp line of "Es dürfen keine Spieler hinzustossen"
constexpr std::uint32_t kSendGuaranteed = 1;
constexpr std::uint8_t kMessagePlayerLeft = 5;       // net -> logic {5, player, 8, 0, 0}
constexpr std::uint8_t kMessageStopPlayback = 4;     // net -> logic {4, 1, 4, 1}
constexpr std::uint8_t kMessageNewHost = 0x16;       // net message {0x16, player, 8, 0, step}
constexpr std::uint8_t kMessageBytes = 8;
constexpr std::uint32_t kNoPlayer = 0xffffffffu;

// The CNetThread members used here.
struct NetMessage {
    std::uint8_t header[4];
    std::uint32_t value;  // +4
};
static_assert(sizeof(NetMessage) == kMessageBytes);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);

bool Flag(std::uint32_t eax) { return (eax & 0xff) != 0; }

// The player's record as a DirectX::CRemotePlayer (0: another kind).
framework::CRemotePlayer* RemotePlayerOf(const net::NetThread* thread, std::uint32_t p) {
    return msvc6::DynamicCast<framework::CRemotePlayer>(
        thread->session->PlayerOfId(p), type_descriptor::kDirectXCPlayer, type_descriptor::kDirectXCRemotePlayer);
}

using PendingVector = net::AnnounceVector;

// 0x46e38d..0x46e41b: the packets the leaving player was the last to
// acknowledge are done.
void AcknowledgeForLeavingPlayer(net::NetThread* thread, std::uint32_t p) {
    PendingVector* const pending = &thread->pending;
    for (std::uint32_t i = 0; i < pending->length;) {
        net::CAnnounceType* const packet = pending->At(pending->Plain()->Index(i));
        if (!Flag(packet->Acknowledge(p))) {
            ++i;
            continue;
        }
        // The inlined removeAt(i).
        if (pending->length == 0) {
            watcom::ErrorHook(pending);
            continue;
        }
        std::int32_t j = static_cast<std::int32_t>(pending->Plain()->Index(i));
        void** const data = pending->Elements();
        net::CAnnounceType* const removed = pending->At(j);
        for (; j < static_cast<std::int32_t>(pending->length - 1); ++j) {
            data[j] = data[j + 1];
        }
        --pending->length;
        --pending->filled;
        if (removed != nullptr) {
            removed->FreeData();
            msvc6::GameOperatorDelete(removed);
        }
    }
}

// 0x46e421..0x46ea5a: the debug log of the packets still pending.
void LogPendingPackets(net::NetThread* thread) {
    PendingVector* const pending = &thread->pending;
    GameDebugLog(texts::kNetNowAnnouncesPending, pending->length);
    if (pending->length != 0) {
        const net::CAnnounceType* const first = pending->At(pending->Plain()->Index(0));
        std::uint32_t step = 0;
        std::memcpy(&step, first->data + 6, 4);
        GameDebugLog(texts::kNetFirstForStep, step);
    }
    for (std::uint32_t i = 0; i < pending->length; ++i) {
        const std::uint32_t checked = pending->Plain()->Index(i);  // (the inlined copies are in range)
        std::uint32_t acks[kAckDumpPlayers];
        for (std::uint32_t k = kAckDumpPlayers; k-- > 0;) {  // called from player 10 down to 0
            acks[k] = pending->At(k == kAckDumpPlayers - 1 ? checked : i)->IsAcknowledged(k) & 0xff;
        }
        const std::uint8_t* const data = pending->At(i)->data;
        GameDebugLog(texts::kNetNoAck, i, static_cast<std::uint32_t>(data[4]), static_cast<std::uint32_t>(data[5]),
                     acks[0], acks[1], acks[2], acks[3], acks[4], acks[5], acks[6], acks[7], acks[8], acks[9],
                     acks[10]);
    }
}

// 0x46e33d..0x46eb77: player p has left.
void HandleLeftPlayer(net::NetThread* thread, std::uint32_t p) {
    GameDebugLog(texts::kNetPlayerHasLeft, p);
    GameDebugLog(texts::kNetAnnouncesPending, thread->pending.length);
    AcknowledgeForLeavingPlayer(thread, p);
    if (thread->debug_log != 0) {
        LogPendingPackets(thread);
    }
    NetMessage left{{kMessagePlayerLeft, static_cast<std::uint8_t>(p), kMessageBytes, 0}, 0};
    S3RE_CALL_TOOLED(0x004309c0, Hooked_MessageQueue_Push, decltype(&MessageQueue_Push))(
        thread->from_net_queue, nullptr,
        &left, 2, 0);
    if (thread->is_host != 0 &&
        Flag(
            g_gameSettings->HasPlayerId(p))) {
        if (RemotePlayerOf(thread, p) != nullptr) {
            RemotePlayerOf(thread, p)->DestroyPlayer();
        } else {
            thread->session->PlayerOfId(p)->Clear();
        }
    }
    if (thread->ttp_refused != 0 && thread->is_host != 0) {
        thread->BroadcastCorrectExecuteTo();
    }
    if (p != thread->host_index) {
        return;
    }
    // 0x46eb0f: the time server left.
    thread->host_player = nullptr;
    thread->host_index = kNoPlayer;
    thread->ttp_refused = 1;
    thread->new_host_time = thread->now;
    GameDebugLog(texts::kNetTtpActivated);
    if (thread->playing == 0) {
        return;
    }
    thread->playing = 0;
    const std::uint8_t stop[4] = {kMessageStopPlayback, 1, 4, 1};
    S3RE_CALL_TOOLED(0x004309c0, Hooked_MessageQueue_Push, decltype(&MessageQueue_Push))(
        thread->from_net_queue, nullptr,
        stop, 1, 0);
    if (thread->debug_log != 0) {
        GameDebugLog(texts::kNetEventPlaybackStopped);
    }
}

// 0x46eb9f..0x46ec82: no time server: maybe we become it.
void TakeOverAsHost(net::NetThread* thread) {
    GameDebugLog(texts::kNetNoTimeServer, static_cast<std::uint32_t>(thread->ttp_refused));
    if (!Flag(S3RE_CALL(kMayBecomeHost, CNetSession_IsTimeServer)(thread->session, nullptr))) {
        return;
    }
    GameDebugLog(texts::kNetNewTimeServer);
    thread->host_index = thread->local_index;
    net::NewHostMessage newHost{{kMessageNewHost, static_cast<std::uint8_t>(thread->local_index), kMessageBytes, 0},
                       thread->last_step};
    std::uint32_t packet[3];
    std::memcpy(&packet[1], &newHost, sizeof(newHost));
    thread->is_host = 1;
    packet[0] = thread->Crc32(&packet[1], 2);
    thread->local_player->Send(nullptr, kSendGuaranteed, packet, sizeof(packet));
    GameDebugLog(texts::kNetNewHostSent);
    std::memset(thread->max_execute_to, 0, sizeof(thread->max_execute_to));
    std::memset(thread->max_execute_received, 0, sizeof(thread->max_execute_received));
    thread->OnNetNewHost(&newHost, thread->host_index);
}

}  // namespace

using UpdatePlayerPresenceFn = std::uint32_t(__fastcall*)(net::NetThread* self, void* edx);
void __fastcall CNetThread_UpdatePlayerPresence(net::NetThread* self, void* edx);

S3RE_HOOK(0x0046e290, CNetThread_UpdatePlayerPresence,decltype(&CNetThread_UpdatePlayerPresence),
          Original_CNetThread_UpdatePlayerPresence, CNetThread_UpdatePlayerPresence);

// Purpose: In a network game, notices players that have left (marked, or
// gone from the session): stops waiting for their acknowledgements, tells
// the game, and when the time server (host) was among them, switches to
// the "no time server" state in which a player may take over as the new
// host.
void __fastcall CNetThread_UpdatePlayerPresence(net::NetThread* self, void*) {
    for (std::uint32_t p = 0; p < kPlayers; ++p) {
        const std::uint8_t wasActive = self->player_active[p];
        // The flag keeps the callee's AL as it is (not only 0 / 1).
        std::uint8_t alive = 0;
        if (self->player_marks[p] == 0 && wasActive != 0) {
            alive =
                static_cast<std::uint8_t>(S3RE_CALL(kIsNetPlayer, CNetSession_IsNetPlayer)(self->session, nullptr, p));
        }
        if (p == self->local_index && alive == 0) {
            GameDebugLog(texts::kNetLocalPlayerNotActive, p);
        }
        self->player_marks[p] = 0;
        self->player_active[p] = alive;
        if (alive != 0) {
            if (wasActive == 0) {
                S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(texts::kNetNoPlayersMayJoin,
                                                                               texts::kNetCppFile, kAssertLine);
            }
            continue;
        }
        if (wasActive != 0) {
            HandleLeftPlayer(self, p);
        }
    }
    if (self->host_player == nullptr && self->is_host == 0) {
        TakeOverAsHost(self);
    }
}

}  // namespace s3re::game
