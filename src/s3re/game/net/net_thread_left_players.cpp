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

#include "game/call.h"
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
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
namespace rtti {
struct TypeDescriptor;
}  // namespace rtti
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const rtti::TypeDescriptor* srcType,
                               const rtti::TypeDescriptor* targetType,
                               std::int32_t isReference);  // msvc6/crt_rtti.cpp
}  // namespace s3re::msvc6
namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti
namespace s3re::game {
std::uint32_t __stdcall NetPlayerOfId(std::uint32_t id);  // game/net/net_small.cpp
std::uint32_t __fastcall NetPendingPacket_Acknowledge(std::uintptr_t self, void*,
                                                      std::uint32_t player);     // game/net/net_help_types.cpp
void NoOp();                                                                     // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall NetPendingPacket_FreeData(std::uintptr_t self, void*);  // game/net/net_help_types.cpp
std::uint32_t __fastcall NetPendingPacket_IsAcknowledged(std::uintptr_t self, void*,
                                                         std::uint32_t player);  // game/net/net_help_types.cpp
std::uint32_t __fastcall GameSettings_HasPlayerId(::s3re::game::GameSettings* self, void*,
                                                  std::uint32_t id);  // game/ui/game_settings_players.cpp
std::uint32_t __fastcall CNetThread_BroadcastCorrectExecuteTo(::s3re::game::net::NetThread* self,
                                                              void*);  // game/net/net_thread_broadcast_execute.cpp
std::uint32_t __fastcall CNetThread_Crc32(std::uintptr_t self, void*, std::uint32_t data,
                                          std::int32_t dwords);  // game/net/net_small.cpp
std::uint32_t __fastcall CNetThread_OnNetNewHost(std::uintptr_t self, void*, std::uint32_t,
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
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;        // watcom::PtrVector::IndexCheck
constexpr std::uintptr_t kAcknowledge = 0x0049d890;       // NetPendingPacket::Acknowledge(p) (AL)
constexpr std::uintptr_t kIsAcknowledged = 0x0049d8c0;    // NetPendingPacket::IsAcknowledged(p) (AL)
constexpr std::uintptr_t kFreeData = 0x0049d870;          // NetPendingPacket::FreeData
constexpr std::uintptr_t kQueuePush = 0x004309c0;         // MessageQueue::Push(message, dwords, 0)
constexpr std::uintptr_t kHasPlayerId = 0x00435590;       // GameSettings::HasPlayerId(p) (AL)
constexpr std::uintptr_t kPlayerOfId = 0x00471590;        // NetPlayerOfId(p)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;       // __RTDynamicCast (cdecl, 5 arguments)
constexpr std::uintptr_t kBroadcastCorrect = 0x0046f250;  // CNetThread::BroadcastCorrectExecuteTo
constexpr std::uintptr_t kMayBecomeHost = 0x00470e00;     // a forwarder to GameSettings 0x4318a0 (AL)
constexpr std::uintptr_t kCrc32 = 0x0046dbd0;             // CNetThread::Crc32(data, dwords)
constexpr std::uintptr_t kOnNetNewHost = 0x0046d6a0;      // CNetThread::OnNetNewHost(message, player)
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // Win32::ThrowAssertmentFailed (fastcall)
constexpr std::uintptr_t kEmptyErrorHook = 0x0059f200;    // the library's (empty) error hook

constexpr int kPlayers = 20;
constexpr std::uint32_t kAckDumpPlayers = 11;  // the NoAck log shows players 0..10
constexpr std::uint32_t kAssertLine = 1875;    // Net.cpp line of "Es dürfen keine Spieler hinzustossen"
constexpr std::uint32_t kSlotRemoteLeft = 3;   // CRemotePlayer's slot 3 (probably: the player left)
constexpr std::uint32_t kSlotPlayerLeft = 1;   // CPlayer's slot 1
constexpr std::uint32_t kSlotSend = 4;         // the local player's Send(to, flags, data, size)
constexpr std::uint32_t kSendGuaranteed = 1;
constexpr std::uint8_t kMessagePlayerLeft = 5;       // net -> logic {5, player, 8, 0, 0}
constexpr std::uint8_t kMessageStopPlayback = 4;     // net -> logic {4, 1, 4, 1}
constexpr std::uint8_t kMessageNewHost = 0x16;       // net message {0x16, player, 8, 0, step}
constexpr std::uint8_t kMessageBytes = 8;
constexpr std::uint32_t kNoPlayer = 0xffffffffu;

#pragma pack(push, 1)
// The CNetThread members used here.
struct PresenceView {
    std::uint8_t unk000[0x44];
    std::uint32_t session;           // +0x44 the CNetSession
    std::uint8_t unk048[4];
    std::uint32_t from_net_queue;    // +0x4c net -> logic messages
    std::uint8_t unk050[0x88 - 0x50];
    std::uint8_t debug_log;          // +0x88
    std::uint8_t recording;          // +0x89
    std::uint8_t playing;            // +0x8a playing back an event file
    std::uint8_t unk08b[0x98 - 0x8b];
    std::uint32_t local_player;      // +0x98 DirectX::CLocalPlayer
    std::uint32_t local_index;       // +0x9c
    std::uint32_t host_record;       // +0xa0 the host's player record
    std::uint8_t status_zero;        // +0xa4 (net_thread_layout.h; set when we are the time server)
    std::uint8_t unk0a5[3];
    std::uint32_t status_player;     // +0xa8 the time server's index (-1: none)
    std::uint8_t unk0ac[0x198 - 0xac];
    VectorBase pending;              // +0x198 NetPendingPacket*
    std::uint8_t unk1b4[0x224 - 0x1b4];
    std::uint32_t last_step;         // +0x224
    std::uint8_t unk228[0x23d - 0x228];
    std::uint8_t player_active[kPlayers];  // +0x23d
    std::uint8_t player_marks[kPlayers];   // +0x251
    std::uint8_t unk265[0x30c - 0x265];
    std::uint8_t ttp_refused;        // +0x30c
    std::uint8_t unk30d[3];
    std::uint32_t new_host_time;     // +0x310
    std::uint32_t max_execute_to[kPlayers];      // +0x314
    std::uint8_t max_execute_received[kPlayers];  // +0x364
    std::uint32_t now;               // +0x378
};
struct NetMessage {
    std::uint8_t header[4];
    std::uint32_t value;  // +4
};
#pragma pack(pop)
static_assert(offsetof(PresenceView, session) == 0x44);
static_assert(offsetof(PresenceView, from_net_queue) == 0x4c);
static_assert(offsetof(PresenceView, debug_log) == 0x88);
static_assert(offsetof(PresenceView, playing) == 0x8a);
static_assert(offsetof(PresenceView, local_player) == 0x98);
static_assert(offsetof(PresenceView, host_record) == 0xa0);
static_assert(offsetof(PresenceView, status_zero) == 0xa4);
static_assert(offsetof(PresenceView, status_player) == 0xa8);
static_assert(offsetof(PresenceView, pending) == 0x198);
static_assert(offsetof(PresenceView, last_step) == 0x224);
static_assert(offsetof(PresenceView, player_active) == 0x23d);
static_assert(offsetof(PresenceView, player_marks) == 0x251);
static_assert(offsetof(PresenceView, ttp_refused) == 0x30c);
static_assert(offsetof(PresenceView, new_host_time) == 0x310);
static_assert(offsetof(PresenceView, max_execute_to) == 0x314);
static_assert(offsetof(PresenceView, max_execute_received) == 0x364);
static_assert(offsetof(PresenceView, now) == 0x378);
static_assert(sizeof(NetMessage) == kMessageBytes);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);
using DynamicCastFn = std::uint32_t(__cdecl*)(std::uint32_t object, std::uint32_t vfDelta, std::uint32_t source,
                                              std::uint32_t target, std::uint32_t isReference);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t* Words(std::uint32_t address) {
    return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(address));
}
std::uint32_t Call0(std::uintptr_t fn, std::uint32_t self) {
    return reinterpret_cast<Member0>(fn)(self, nullptr);
}
std::uint32_t Call4(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                    std::uint32_t d) {
    return reinterpret_cast<Member4>(fn)(self, nullptr, a, b, c, d);
}
std::uint32_t Virtual0(std::uint32_t object, std::uint32_t slot) {
    return Call0(Words(*Words(object))[slot], object);
}
bool Flag(std::uint32_t eax) { return (eax & 0xff) != 0; }

// The player's record as a DirectX::CRemotePlayer (0: another kind).
std::uint32_t RemotePlayerOf(const PresenceView* thread, std::uint32_t p) {
    const std::uint32_t player = S3RE_CALL_AS(kPlayerOfId, NetPlayerOfId, Member1)(thread->session, nullptr, p);
    return S3RE_CALL_AS(kDynamicCast, msvc6::Rtti_DynamicCast, DynamicCastFn)(
        player, 0, type_descriptor::kDirectXCPlayer, type_descriptor::kDirectXCRemotePlayer, 0);
}

// 0x46e38d..0x46e41b: the packets the leaving player was the last to
// acknowledge are done.
void AcknowledgeForLeavingPlayer(PresenceView* thread, std::uint32_t p) {
    VectorBase* const pending = &thread->pending;
    for (std::uint32_t i = 0; i < pending->length;) {
        const std::uint32_t packet = Words(pending->data)[static_cast<std::uint32_t>(S3RE_CALL(
            kIndexCheck, watcom::PtrVector_Index)(reinterpret_cast<watcom::PtrVector*>(pending), nullptr, i))];
        if (!Flag(S3RE_CALL(kAcknowledge, NetPendingPacket_Acknowledge)(packet, nullptr, p))) {
            ++i;
            continue;
        }
        // The inlined removeAt(i).
        if (pending->length == 0) {
            S3RE_CALL_AS(kEmptyErrorHook, NoOp, Member0)(Word(pending), nullptr);
            continue;
        }
        std::int32_t j = static_cast<std::int32_t>(S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
            reinterpret_cast<watcom::PtrVector*>(pending), nullptr, i));
        std::uint32_t* const data = Words(pending->data);
        const std::uint32_t removed = data[j];
        for (; j < static_cast<std::int32_t>(pending->length - 1); ++j) {
            data[j] = data[j + 1];
        }
        --pending->length;
        --pending->filled;
        if (removed != 0) {
            S3RE_CALL(kFreeData, NetPendingPacket_FreeData)(removed, nullptr);
            msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(removed)));
        }
    }
}

// 0x46e421..0x46ea5a: the debug log of the packets still pending.
void LogPendingPackets(PresenceView* thread) {
    VectorBase* const pending = &thread->pending;
    GameDebugLog(texts::kNetNowAnnouncesPending, pending->length);
    if (pending->length != 0) {
        const std::uint32_t first = Words(pending->data)[static_cast<std::uint32_t>(S3RE_CALL(
            kIndexCheck, watcom::PtrVector_Index)(reinterpret_cast<watcom::PtrVector*>(pending), nullptr, 0))];
        std::uint32_t step = 0;
        std::memcpy(&step, reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(*Words(first))) + 6, 4);
        GameDebugLog(texts::kNetFirstForStep, step);
    }
    for (std::uint32_t i = 0; i < pending->length; ++i) {
        const std::uint32_t* const checked =
            Words(pending->data) + S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
                                       reinterpret_cast<watcom::PtrVector*>(pending), nullptr, i);
        const std::uint32_t* const element = Words(pending->data) + i;  // the inlined copies (in range)
        std::uint32_t acks[kAckDumpPlayers];
        for (std::uint32_t k = kAckDumpPlayers; k-- > 0;) {  // called from player 10 down to 0
            acks[k] = S3RE_CALL(kIsAcknowledged, NetPendingPacket_IsAcknowledged)(
                          k == kAckDumpPlayers - 1 ? *checked : *element, nullptr, k) &
                      0xff;
        }
        const auto* const data = reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(*Words(*element)));
        GameDebugLog(texts::kNetNoAck, i, static_cast<std::uint32_t>(data[4]), static_cast<std::uint32_t>(data[5]),
                     acks[0], acks[1], acks[2], acks[3], acks[4], acks[5], acks[6], acks[7], acks[8], acks[9],
                     acks[10]);
    }
}

// 0x46e33d..0x46eb77: player p has left.
void HandleLeftPlayer(PresenceView* thread, std::uint32_t self, std::uint32_t p) {
    GameDebugLog(texts::kNetPlayerHasLeft, p);
    GameDebugLog(texts::kNetAnnouncesPending, thread->pending.length);
    AcknowledgeForLeavingPlayer(thread, p);
    if (thread->debug_log != 0) {
        LogPendingPackets(thread);
    }
    NetMessage left{{kMessagePlayerLeft, static_cast<std::uint8_t>(p), kMessageBytes, 0}, 0};
    S3RE_CALL_TOOLED(0x004309c0, Hooked_MessageQueue_Push, decltype(&MessageQueue_Push))(
        reinterpret_cast<MessageQueue*>(static_cast<std::uintptr_t>(thread->from_net_queue)), nullptr,
        reinterpret_cast<const std::uint32_t*>(&left), 2, 0);
    if (thread->status_zero != 0 &&
        Flag(S3RE_CALL(kHasPlayerId, GameSettings_HasPlayerId)(
            reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(g_gameSettings.address())), nullptr, p))) {
        if (RemotePlayerOf(thread, p) != 0) {
            Virtual0(RemotePlayerOf(thread, p), kSlotRemoteLeft);
        } else {
            Virtual0(S3RE_CALL_AS(kPlayerOfId, NetPlayerOfId, Member1)(thread->session, nullptr, p),
                     kSlotPlayerLeft);
        }
    }
    if (thread->ttp_refused != 0 && thread->status_zero != 0) {
        S3RE_CALL(kBroadcastCorrect, CNetThread_BroadcastCorrectExecuteTo)(
            reinterpret_cast<net::NetThread*>(static_cast<std::uintptr_t>(self)), nullptr);
    }
    if (p != thread->status_player) {
        return;
    }
    // 0x46eb0f: the time server left.
    thread->host_record = 0;
    thread->status_player = kNoPlayer;
    thread->ttp_refused = 1;
    thread->new_host_time = thread->now;
    GameDebugLog(texts::kNetTtpActivated);
    if (thread->playing == 0) {
        return;
    }
    thread->playing = 0;
    const std::uint8_t stop[4] = {kMessageStopPlayback, 1, 4, 1};
    S3RE_CALL_TOOLED(0x004309c0, Hooked_MessageQueue_Push, decltype(&MessageQueue_Push))(
        reinterpret_cast<MessageQueue*>(static_cast<std::uintptr_t>(thread->from_net_queue)), nullptr,
        reinterpret_cast<const std::uint32_t*>(stop), 1, 0);
    if (thread->debug_log != 0) {
        GameDebugLog(texts::kNetEventPlaybackStopped);
    }
}

// 0x46eb9f..0x46ec82: no time server: maybe we become it.
void TakeOverAsHost(PresenceView* thread, std::uint32_t self) {
    GameDebugLog(texts::kNetNoTimeServer, static_cast<std::uint32_t>(thread->ttp_refused));
    if (!Flag(S3RE_CALL_AS(kMayBecomeHost, msvc6::StaticInit_7a7a18_470e00, Member0)(thread->session, nullptr))) {
        return;
    }
    GameDebugLog(texts::kNetNewTimeServer);
    thread->status_player = thread->local_index;
    NetMessage newHost{{kMessageNewHost, static_cast<std::uint8_t>(thread->local_index), kMessageBytes, 0},
                       thread->last_step};
    std::uint32_t packet[3];
    std::memcpy(&packet[1], &newHost, sizeof(newHost));
    thread->status_zero = 1;
    packet[0] = S3RE_CALL(kCrc32, CNetThread_Crc32)(self, nullptr, Word(&packet[1]), 2);
    Call4(Words(*Words(thread->local_player))[kSlotSend], thread->local_player, 0, kSendGuaranteed, Word(packet),
          sizeof(packet));
    GameDebugLog(texts::kNetNewHostSent);
    std::memset(thread->max_execute_to, 0, sizeof(thread->max_execute_to));
    std::memset(thread->max_execute_received, 0, sizeof(thread->max_execute_received));
    S3RE_CALL(kOnNetNewHost, CNetThread_OnNetNewHost)(self, nullptr, Word(&newHost), thread->status_player);
}

}  // namespace

using UpdatePlayerPresenceFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
std::uint32_t __fastcall CNetThread_UpdatePlayerPresence(std::uint32_t self, void* edx);

S3RE_HOOK(0x0046e290, CNetThread_UpdatePlayerPresence, UpdatePlayerPresenceFn,
          Original_CNetThread_UpdatePlayerPresence, CNetThread_UpdatePlayerPresence);

// Purpose: In a network game, notices players that have left (marked, or
// gone from the session): stops waiting for their acknowledgements, tells
// the game, and when the time server (host) was among them, switches to
// the "no time server" state in which a player may take over as the new
// host.
std::uint32_t __fastcall CNetThread_UpdatePlayerPresence(std::uint32_t self, void*) {
    auto* const thread = reinterpret_cast<PresenceView*>(static_cast<std::uintptr_t>(self));
    for (std::uint32_t p = 0; p < kPlayers; ++p) {
        const std::uint8_t wasActive = thread->player_active[p];
        // The flag keeps the callee's AL as it is (not only 0 / 1).
        std::uint8_t alive = 0;
        if (thread->player_marks[p] == 0 && wasActive != 0) {
            alive = static_cast<std::uint8_t>(
                S3RE_CALL_AS(kIsNetPlayer, Net_IsLocalPlayerId, Member1)(thread->session, nullptr, p));
        }
        if (p == thread->local_index && alive == 0) {
            GameDebugLog(texts::kNetLocalPlayerNotActive, p);
        }
        thread->player_marks[p] = 0;
        thread->player_active[p] = alive;
        if (alive != 0) {
            if (wasActive == 0) {
                S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(texts::kNetNoPlayersMayJoin,
                                                                               texts::kNetCppFile, kAssertLine);
            }
            continue;
        }
        if (wasActive != 0) {
            HandleLeftPlayer(thread, self, p);
        }
    }
    if (thread->host_record == 0 && thread->status_zero == 0) {
        TakeOverAsHost(thread, self);
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the scene kit (operator new / delete on its heap). The thread at
// kThis with 0..6 pending packets (objects at kPackets, their data at
// kPacketData); the callees are stubs with answers from the case's plan
// (Acknowledge's AL per call, IsNetPlayer / HasPlayerId / MayBecomeHost per
// call, the dynamic cast's result), the local player and the player records
// fake objects (scene::ThisVtable). Push and the send log the message
// bytes.
// ---------------------------------------------------------------------------

namespace {

using test::scene::Put32;
using test::scene::SceneAt;
using test::scene::ScenePtr;

constexpr std::size_t kThis = 0x400;
constexpr std::size_t kPendingBlock = 0x100;  // 8 pointers
constexpr std::size_t kPackets = 0x140;       // 8 packets of 0x10 bytes (+0: data)
constexpr std::size_t kPacketData = 0x1c0;    // 8 data blocks of 0x10 bytes
constexpr std::size_t kLocalPlayer = 0x2c0;
constexpr std::size_t kPlayerRecord = 0x2d0;

struct Plan {
    std::uint32_t bits[4];  // per callee kind: one bit per call
    std::uint32_t calls[4];
};
Plan g_plan{};

std::uint32_t Next(int kind) {
    const std::uint32_t bit = (g_plan.bits[kind] >> (g_plan.calls[kind]++ & 31)) & 1;
    const std::uint32_t al = 1 + (g_plan.calls[kind] * 37) % 255;  // any nonzero AL
    return bit != 0 ? 0x5a5a5a00u | al : 0x5a5a5a00u;
}

std::uint32_t __cdecl FakeDynamicCast(std::uint32_t object, std::uint32_t delta, std::uint32_t source,
                                      std::uint32_t target, std::uint32_t reference) {
    test::scene::Log({0xdca50000u, test::scene::Norm(object), delta, source, target, reference});
    return Next(3) & 1 ? object + 4 : 0;
}

void InstallStubs(test::CalleeStubs& stubs) {
    stubs.Install<1, kIsNetPlayer>([](game::CGameData*, std::uint32_t, const std::uint32_t*) { return Next(0); });
    stubs.Install<1, kAcknowledge>([](game::CGameData*, std::uint32_t, const std::uint32_t*) { return Next(1); });
    stubs.Install<1, kIsAcknowledged>(
        [](game::CGameData*, std::uint32_t, const std::uint32_t* args) { return 0x300u + args[0] * 7; });
    stubs.Install<0, kFreeData>();
    stubs.Install<3, kQueuePush>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        std::uint32_t words[2] = {};
        std::memcpy(words, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(args[0])), 4 * args[1]);
        test::scene::Log({0x9e5e0000u, words[0], words[1]});
        return 0u;
    });
    stubs.Install<1, kHasPlayerId>([](game::CGameData*, std::uint32_t, const std::uint32_t*) { return Next(2); });
    stubs.Install<1, kPlayerOfId>(
        [](game::CGameData*, std::uint32_t, const std::uint32_t* args) { return SceneAt(kPlayerRecord + 4 * (args[0] & 1)); });
    stubs.Install<0, kBroadcastCorrect>();
    stubs.Install<0, kMayBecomeHost>([](game::CGameData*, std::uint32_t, const std::uint32_t*) { return Next(0); });
    stubs.Install<2, kCrc32>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        const std::uint32_t* const data = Words(args[0]);
        return data[0] * 31 + data[1];
    });
    stubs.Install<2, kOnNetNewHost>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        const std::uint32_t* const data = Words(args[0]);
        test::scene::Log({0x4e770000u, data[0], data[1]});
        return 0u;
    });
}

void Setup(test::Rng& rng) {
    auto* const thread = reinterpret_cast<PresenceView*>(ScenePtr(kThis));
    thread->debug_log = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : 1);
    thread->playing = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : 1 + rng.Below(255));
    thread->status_zero = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : 1);
    thread->ttp_refused = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : 1);
    thread->host_record = rng.Chance(1, 2) ? 0 : rng.Next32();
    thread->local_index = rng.Below(kPlayers);
    thread->status_player = rng.Chance(1, 5) ? kNoPlayer : rng.Below(kPlayers);
    thread->local_player = SceneAt(kLocalPlayer);
    Put32(kLocalPlayer, test::scene::ThisVtableAddress());
    Put32(kPlayerRecord, test::scene::ThisVtableAddress());
    Put32(kPlayerRecord + 4, test::scene::ThisVtableAddress());
    Put32(kPlayerRecord + 8, test::scene::ThisVtableAddress());
    for (int p = 0; p < kPlayers; ++p) {
        thread->player_active[p] = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : 1 + rng.Below(3));
        thread->player_marks[p] = static_cast<std::uint8_t>(rng.Chance(2, 3) ? 0 : 1);
    }
    const std::uint32_t count = rng.Below(7);
    thread->pending.data = SceneAt(kPendingBlock);
    thread->pending.capacity = 8;
    thread->pending.filled = static_cast<std::int32_t>(count);
    thread->pending.length = count;
    for (std::uint32_t k = 0; k < 8; ++k) {
        Put32(kPendingBlock + 4 * k, rng.Chance(1, 10) ? 0 : SceneAt(kPackets + 0x10 * k));
        Put32(kPackets + 0x10 * k, SceneAt(kPacketData + 0x10 * k));
    }
    for (std::uint32_t& bits : g_plan.bits) {
        bits = rng.Chance(1, 3) ? rng.Next32() | rng.Next32() : rng.Next32();
    }
    // The dump reads the packets through their data pointers: no null ones then.
    if (thread->debug_log != 0) {
        for (std::uint32_t k = 0; k < 8; ++k) {
            Put32(kPendingBlock + 4 * k, SceneAt(kPackets + 0x10 * k));
        }
    }
}

int Compare(test::Context& ctx, UpdatePlayerPresenceFn ours, int cases) {
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(0x04, 0);
    test::scene::ThisSlot(0x0c, 0);
    test::scene::ThisSlot(0x10, 4);
    state.thisResult = [](int slot, std::uint32_t, std::uint32_t* args) -> std::uint32_t {
        if (slot == 0x10) {  // the local player's Send: the packet's bytes; noqa-style: vtable offsets
            const std::uint32_t* const packet = Words(args[2]);
            test::scene::Log({0x5e7d0000u, packet[0], packet[1], packet[2]});
        }
        return 0;
    };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        Setup(rng);
        const Plan plan = g_plan;
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        const auto run = [&](UpdatePlayerPresenceFn fn) {
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            test::PatchJump(kDynamicCast, reinterpret_cast<const void*>(&FakeDynamicCast));
            g_plan = plan;
            test::scene::Result result =
                test::scene::Run(initial.data(), options, [&] { return fn(SceneAt(kThis), nullptr); }, &stubs);
            test::UnpatchJump(kDynamicCast);
            return result;
        };
        const test::scene::Result a = run(Original_CNetThread_UpdatePlayerPresence);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0, "UpdatePlayerPresence", i)) {
            ++failures;
        }
    }
    state.thisResult = nullptr;
    return failures;
}

// Wrong: the time server's leaving doesn't stop the event playback.
std::uint32_t __fastcall WrongPresence(std::uint32_t self, void* edx) {
    auto* const thread = reinterpret_cast<PresenceView*>(static_cast<std::uintptr_t>(self));
    const std::uint8_t playing = thread->playing;
    thread->playing = 0;
    const std::uint32_t eax = CNetThread_UpdatePlayerPresence(self, edx);
    if (thread->status_player == kNoPlayer && thread->ttp_refused == 1) {
        thread->playing = playing;
    }
    return eax;
}

}  // namespace

S3RE_TEST(NetThreadPlayerPresence_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CNetThread_UpdatePlayerPresence, 3000), 0);
}

S3RE_TEST(NetThreadPlayerPresence_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongPresence, 1000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
