// CNetThread's step (Dirk\Net.cpp, wip/net-r15): the multiplayer lockstep
// thread's slot 9 and the parts it runs every step. thiscall (ECX = the
// thread; fields in net/net_thread_layout.h).
//
// CNetThread::Step (0x0046ab50, slot 9; was CNetThread::vf09): all in a
//   try block whose catch (Win32::CTimeout* e) deletes e (slot 0 with 1)
//   and returns: when the logic -> net queue (+0x48) is empty (its +0x24)
//   and the local player (+0x98) has no packets waiting (CLocalPlayer::
//   HasMessages 0x5c1440, AL), the bag at +0xac waits (WaitFor 0x463100
//   with App::WaitTime(1) 0x40d0e0 and 0). Then +0x378 = timeGetTime(),
//   ReceivePackets 0x46ada0,
//   ProcessLogicMessages 0x46ac80, PlayEventsFromFile 0x46b080,
//   CNetThread::ReportSilentPlayers 0x46de70, CNetThread::UpdatePlayerPresence 0x46e290. With d = +0x378 - +0x234: d >= +0x230
//   (signed) sets +0x23c; when +0x23c is set, d >= +0x238 and (+0xa4 or
//   +0xa0 is set): the log "NET: Transfer at %u" (the local player's step,
//   +0x1d4[+0x9c]) when +0x88, CNetThread::SendStepMessages 0x46b270 (the transfer) and +0x234 =
//   +0x378. Then +0x23c = 0. EAX: CGameThread::Main ignores it.
// CNetThread::ProcessLogicMessages (0x0046ac80; was Net_sub_46ac80): while
//   the logic -> net queue (+0x48) has messages (+0x24): the first dword
//   (MessageQueue::Pop 0x430980), with a size (byte 2) whose dword count
//   (size >> 2) is 2 or more the rest of the message, into a 100-dword
//   buffer; by type (byte 0): 5 MarkPlayerAndUpdate 0x46c6c0, 6
//   CNetThread::SendToPlayerMask 0x46c6e0, 0x20 CNetThread::OnLogicCurrentStep 0x46c170, 0x21 CNetThread::OnLogicRequest 0x46c3d0 (each with
//   the message); else Win32::ThrowAssertmentFailed("Ungültige
//   Logiknachricht", "E:\Siedler3\Dirk\Net.cpp", 499). EAX: Step ignores it.
// CNetThread::ReceivePackets (0x0046ada0; was Net_sub_46ada0): while the
//   local player (+0x98) has packets (slot 5): slot 7 (buffer, &size,
//   &sender) with size = 0x9c40 receives one into a 40,000-byte stack
//   buffer; when it fails (AL != 1) CNetThread::UpdatePlayerPresence 0x46e290 and on. Else the
//   sender's index i = GameSetup_sub_434ec0(g_gameSettings, sender +8),
//   the log "NET: Received netpacket at Step: %i From: %i Size: %i" (the
//   local player's step, i, size) when +0x88; with i != -1, +0x23d[i] set
//   and +0x251[i] clear: +0x268[i] = +0x378, +0x2b8[i] = 0, +0x54 += 1,
//   +0x58 += size, and when the packet's first dword is the CRC-32 of the
//   rest (CNetThread_Crc32 0x46dbd0 with (size - 4) >> 2 dwords) its
//   messages from offset 4 on (each at offset & ~3, advancing by its byte
//   2, while below size) go by type (byte 0) to: 6 PassToLogic 0x46c8b0,
//   0x10 NoOp_ret8 0x45c380, 0x13 CNetThread::OnNetAcknowledge 0x46d190, 0x16 CNetThread::OnNetNewHost 0x46d6a0,
//   0x17 CNetThread::OnMaxExecuteTo 0x46d7c0, 0x20 OnNetCurrentStep 0x46d610, 0x21
//   CNetThread::OnNetRequest 0x46c8d0 (message, i); 0x11 CNetThread::OnNetExecuteTo 0x46d370, 0x12 OnNetAnnounce
//   0x46cbd0, 0x18 CorrectExecuteTo 0x46d820, 0x22 PostStatus 0x46db40
//   (message); others: the log "Invalid NetMessage %i" and the packet's
//   end. A wrong CRC: +0x60 += 1 and ReportBadPacket(i). EAX: Step ignores
//   it.
// CNetThread::ReportBadPacket (0x0046b010; was Net_sub_46b010): (index)
//   ret 4: at most every 30 s per player (+0xe20[index], the difference to
//   +0x378 signed): +0xe20[index] = +0x378 and the 8-byte message {8, 0, 8,
//   1, index, 0, 0, 0} to the net -> logic queue (+0x4c; MessageQueue::Push
//   0x4309c0 with 2 dwords, 0). EAX: Push's, else index (no caller reads
//   it).
// CNetThread::FillPingInfo (0x0046bfe0): (message) ret 4: an unused local
//   Watcom vector of 10 ints (operator new(0x28), freed at the end after
//   its error hook 0x59f200); the 0x58-byte message zeroed, bytes 0..3 =
//   {0x22, +0xa4, 0x58, 1}; with +0xa4: words 4 / 6 = 0 and per player i
//   (of 20) the words at 8 + 4i: 0 / 0 for the local player (+0x9c), else
//   +0x380[i] / +0x378 - +0x268[i]; without: the log "NET: FillPingInfo
//   Time: %i LastReceive: %i Diff: %i" when +0x88, and the words 4 / 6 =
//   +0x380[p] / +0x378 - +0x268[p] for p = +0xa8. EAX: the callers ignore
//   it.

#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/logic/message_queue.h"
#include "game/net/net_thread_layout.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "system/clock.h"
#include "watcom/error_hook.h"
#include "msvc6/throw.h"
#include "game/net/message_bytes.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {
std::uint32_t __fastcall CNetThread_CorrectExecuteTo(
    net::NetThread* self, void* edx, const net::ExecuteToMessage* message);  // game/net/net_thread_correct_execute.cpp
void __fastcall CNetThread_SendToPlayerMask(
    net::NetThread* self, void* edx, const net::NetMessageHead* message);  // game/net/net_thread_send_mask.cpp
void __fastcall CNetThread_OnLogicCurrentStep(
    net::NetThread* self, void* edx, const net::TickMessage* message);  // game/net/net_thread_tick_message.cpp
std::uint32_t __fastcall CNetThread_OnNetAnnounce(net::NetThread* self, void*,
                                                  const std::uint8_t* packet);  // game/net/net_thread_announce.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_HasMessages(s3re::game::framework::CLocalPlayer* self,
                                                          void*);  // game/framework/directx_play_players.cpp
std::uint32_t __fastcall App_WaitTime(std::uint32_t kind);         // game/framework/wait_times.cpp
void __fastcall CNetThread_ReceivePackets(net::NetThread* self, void*);  // game/net/net_thread_step.cpp
void __fastcall CNetThread_ProcessLogicMessages(net::NetThread* self,
                                                         void*);           // game/net/net_thread_step.cpp
void __fastcall CNetThread_PlayEventsFromFile(net::NetThread* self, void*);  // game/net/net_thread_play_events.cpp
void __fastcall CNetThread_ReportSilentPlayers(net::NetThread* self,
                                                        void*);  // game/net/net_thread_timeouts.cpp
void __fastcall CNetThread_SendStepMessages(net::NetThread* self,
                                                     void*);  // game/net/net_thread_send_steps.cpp
void NoOp_ret8();                                                // game/ui/ui_constant_slots.cpp
std::uint32_t __fastcall CNetThread_Crc32(net::NetThread* self, void*, const void* data,
                                          std::int32_t dwords);  // game/net/net_small.cpp
void __fastcall CNetThread_ReportBadPacket(net::NetThread* self, void*,
                                                    std::uint32_t index);  // game/net/net_thread_step.cpp
void NoOp();                                                               // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game
namespace s3re::tooling {
std::uint32_t __fastcall OnLogicRequestWithTooling(game::net::NetThread* self, void* edx,
                                                   const std::uint8_t* message);  // tooling/net_schedule.cpp
std::uint32_t __fastcall OnNetRequestWithTooling(::s3re::game::net::NetThread* self, void* edx,
                                                 const std::uint8_t* message,
                                                 std::uint32_t player);  // tooling/net_schedule.cpp
}  // namespace s3re::tooling

namespace s3re::replay {
void __fastcall Hooked_MessageQueue_Push(s3re::game::MessageQueue* self, void* edx, const void* dwords, int count, int signal);  // 0x4309c0
}  // namespace s3re::replay

namespace s3re::game {

namespace {

using net::kNetPlayers;
using net::NetThread;

constexpr std::uintptr_t kLocalPlayerHasMessages = 0x005c1440;  // DirectX::CLocalPlayer::HasMessages (ours)
constexpr std::uintptr_t kWaitTime = 0x0040d0e0;                // App::WaitTime (ours; ECX = the kind)
S3RE_CODE_CONSTANT std::uintptr_t kBagWaitFor = S3RE_CODE(0x00463100, Hooked_CWin32WaitableBag_WaitFor);              // CWin32WaitableBag<CWin32Waitable>::WaitFor
constexpr std::uintptr_t kQueuePop = 0x00430980;                // MessageQueue::Pop (ours)
constexpr std::uintptr_t kNet46c6e0 = 0x0046c6e0;
constexpr std::uintptr_t kNet46c170 = 0x0046c170;
constexpr std::uintptr_t kNet46c3d0 = 0x0046c3d0;
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // Win32::ThrowAssertmentFailed (ours)
constexpr std::uintptr_t kNoOpRet8 = 0x0045c380;                // NoOp_ret8
constexpr std::uintptr_t kCorrectExecuteTo = 0x0046d820;        // CNetThread::CorrectExecuteTo
constexpr std::uintptr_t kNet46c8d0 = 0x0046c8d0;

constexpr std::uint32_t kWaitKindNet = 1;            // App::WaitTime's kind for this wait
constexpr std::uint32_t kPacketBufferBytes = 0x9c40;  // 40,000
constexpr std::uint32_t kPacketHeaderBytes = 4;      // the CRC
constexpr std::uint32_t kLogicMessageDwords = 100;   // ProcessLogicMessages' buffer
constexpr std::uint32_t kAssertLine = 499;           // Net.cpp line of the invalid-message assertion
constexpr std::int32_t kBadPacketIntervalMs = 30000;
constexpr std::uint32_t kPingVectorBytes = 0x28;     // x64-ok: FillPingInfo's unused vector (10 ints)
constexpr std::uint32_t kPingInfoBytes = 0x58;

// Logic -> net message types (ProcessLogicMessages).
enum class LogicMessage : std::uint8_t {
    MarkPlayer = 5,
    Type6 = 6,
    Type32 = 0x20,
    Type33 = 0x21,
};

// Net message types (ReceivePackets).
enum class NetMessage : std::uint8_t {
    ToLogic = 6,
    Ignored = 0x10,
    Type17 = 0x11,
    Announce = 0x12,
    Type19 = 0x13,
    Type22 = 0x16,
    Type23 = 0x17,
    CorrectExecuteTo = 0x18,
    CurrentStep = 0x20,
    Type33 = 0x21,
    Status = 0x22,
};

constexpr std::uint8_t kMessageBadPacket = 8;   // ReportBadPacket's message to the logic
constexpr std::uint8_t kMessagePingInfo = 0x22;  // FillPingInfo's message

// Purpose: The ignored net message's handler (NoOp_ret8 0x45c380 in the
// table) under this type (S3RE_FOLDED, game/call.h). Does nothing.
void __fastcall NetThread_IgnoreMessage(const net::NetThread* /*self*/, void* /*edx*/,
                                        const std::uint8_t* /*message*/, std::uint32_t /*sender*/) {}
S3RE_FOLDED(0x0045c380, NoOp_ret8, NetThread_IgnoreMessage);
using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(net::NetThread* self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

// CWin32WaitableBag<CWin32Waitable>::WaitFor(ms, throw on a timeout): the
// object that was signalled.
using BagWaitForFn = framework::CWin32Waitable*(__fastcall*)(framework::CWaitableBag* self, void* edx, std::uint32_t timeout,
                                                        std::uint32_t throwOnTimeout);

// A message from the logic thread, popped as dwords.
union LogicMessageBuffer {
    std::uint32_t dwords[kLogicMessageDwords];
    std::uint8_t bytes[4 * kLogicMessageDwords];
    net::NetMessageHead toPlayers;
    net::TickMessage step;
};

std::uint32_t LocalStep(const NetThread* thread) {
    return thread->player_steps[thread->local_index];
}

int TimeoutFilter(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCTimeoutPointer, ".PAVCTimeout@Win32@@");
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

// 0x46ab75..0x46aba6: waits for work when there is none.
void WaitForWork(NetThread* thread) {
    if (thread->to_net_queue->count == 0 &&
        static_cast<std::uint8_t>(
            S3RE_CALL(kLocalPlayerHasMessages, DirectX_CLocalPlayer_HasMessages)(thread->local_player, nullptr)) != 1) {
        const std::uint32_t timeout = S3RE_CALL(kWaitTime, App_WaitTime)(kWaitKindNet);
        S3RE_CALL_TOOLED(0x00463100, Hooked_CWin32WaitableBag_WaitFor, BagWaitForFn)(thread->waits.get(), nullptr,
                                                                                     timeout, 0);
    }
}

void StepBody(NetThread* thread);

}  // namespace

// Purpose: One step of the multiplayer network thread: waits for work,
// then receives the other players' packets, passes on the logic thread's
// messages and sends this player's commands when it is time to.
void __fastcall CNetThread_Step(net::NetThread* self, void*) {
    self->NetThread::Step();
}

void net::NetThread::Step() {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        StepBody(this);
    } S3RE_CATCH(TimeoutFilter(S3RE_THROWN, &caught)) {
        msvc6::DeleteCaughtException(caught);
    } S3RE_CATCH_END
}

namespace {

// 0x46ab72..0x46ac4a: Step's try block.
void StepBody(NetThread* thread) {
    WaitForWork(thread);
    thread->now = Milliseconds();
    thread->ReceivePackets();
    thread->ProcessLogicMessages();
    thread->PlayEventsFromFile();
    thread->ReportSilentPlayers();
    thread->UpdatePlayerPresence();
    const std::int32_t sinceTransfer = static_cast<std::int32_t>(thread->now - thread->last_transfer);
    if (sinceTransfer >= thread->transfer_interval) {
        thread->step_changed = 1;
    }
    if (thread->step_changed != 0 && sinceTransfer >= thread->transfer_min &&
        (thread->is_host != 0 || thread->host_player != nullptr)) {
        if (thread->debug_log != 0) {
            GameDebugLog(texts::kNetTransferAt, LocalStep(thread));
        }
        thread->SendStepMessages();
        thread->last_transfer = thread->now;
    }
    thread->step_changed = 0;
}

}  // namespace

// Purpose: Handles the messages the logic thread sent to the network
// thread (commands to send, player changes).
void __fastcall CNetThread_ProcessLogicMessages(net::NetThread* self, void*) {
    LogicMessageBuffer message;
    while (self->to_net_queue->count != 0) {
        message.dwords[0] = *S3RE_CALL(kQueuePop, MessageQueue_Pop)(
            self->to_net_queue, nullptr);
        const std::uint32_t dwords = message.bytes[2] >> 2;
        for (std::uint32_t i = 1; i < dwords; ++i) {
            message.dwords[i] = *S3RE_CALL(kQueuePop, MessageQueue_Pop)(
                self->to_net_queue, nullptr);
        }
        const std::uint8_t type = message.bytes[0];
        switch (static_cast<LogicMessage>(type)) {
            case LogicMessage::MarkPlayer:
                self->MarkPlayerAndUpdate(message.bytes);
                break;
            case LogicMessage::Type6:
                S3RE_CALL(kNet46c6e0, CNetThread_SendToPlayerMask)(self, nullptr, &message.toPlayers);
                break;
            case LogicMessage::Type32:
                S3RE_CALL(kNet46c170, CNetThread_OnLogicCurrentStep)(self, nullptr, &message.step);
                break;
            case LogicMessage::Type33:
                S3RE_CALL(kNet46c3d0, tooling::OnLogicRequestWithTooling)(
                    self, nullptr, message.bytes);
                break;
            default:
                S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(texts::kNetInvalidLogicMessage,
                                                                               texts::kNetCppFile, kAssertLine);
                break;
        }
    }
}

namespace {

// 0x46aeac..0x46af7d: the messages of one packet (from offset 4).
void DispatchPacket(net::NetThread* self, const std::uint8_t* packet, std::uint32_t size, std::uint32_t sender) {
    std::uint32_t offset = kPacketHeaderBytes;
    while (offset < size) {
        const std::uint8_t* const message = packet + (offset & ~3u);
        const std::uint8_t type = message[0];
        switch (static_cast<NetMessage>(type)) {
            case NetMessage::ToLogic:
                self->PassToLogic(message, sender);
                break;
            case NetMessage::Ignored:
                S3RE_CALL(kNoOpRet8, NetThread_IgnoreMessage)(self, nullptr, message, sender);
                break;
            case NetMessage::Type17:
                self->OnNetExecuteTo(MessageAs<net::ExecuteToMessage>(message));
                break;
            case NetMessage::Announce:
                S3RE_CALL_TOOLED(0x0046cbd0, Hooked_CNetThread_OnNetAnnounce, decltype(&CNetThread_OnNetAnnounce))(
                    self, nullptr,
                    message);
                break;
            case NetMessage::Type19:
                self
                    ->OnNetAcknowledge(message, sender);
                break;
            case NetMessage::Type22:
                self->OnNetNewHost(MessageAs<net::NewHostMessage>(message), sender);
                break;
            case NetMessage::Type23:
                self->OnMaxExecuteTo(MessageAs<net::MaxExecuteToMessage>(message), sender);
                break;
            case NetMessage::CorrectExecuteTo:
                S3RE_CALL(kCorrectExecuteTo, CNetThread_CorrectExecuteTo)(self, nullptr, MessageAs<net::ExecuteToMessage>(message));
                break;
            case NetMessage::CurrentStep:
                self->OnNetCurrentStep(MessageAs<net::CurrentStepMessage>(message), sender);
                break;
            case NetMessage::Type33:
                S3RE_CALL(kNet46c8d0, tooling::OnNetRequestWithTooling)(
                    self, nullptr,
                    message, sender);
                break;
            case NetMessage::Status:
                self->PostStatus(MessageAs<net::PingInfoMessage>(message));
                break;
            default:
                GameDebugLog(texts::kNetInvalidNetMessage, static_cast<std::uint32_t>(message[0]));
                return;  // (the original jumps past the end: size + 0x10000)
        }
        offset += message[2];
    }
}

}  // namespace

// Purpose: Receives the packets the other players sent, checks them and
// hands their messages to the handlers.
void __fastcall CNetThread_ReceivePackets(net::NetThread* self, void*) {
    std::uint8_t packet[kPacketBufferBytes];
    while (self->local_player->GetMessageCount() != 0) {
        std::uint32_t size = kPacketBufferBytes;
        framework::CPlayer* sender = nullptr;  // (uninitialized in the original; the call sets it)
        const auto received =
            static_cast<framework::CGameLocalPlayer*>(self->local_player)->ReceiveFrom(packet, &size, &sender);
        if (received != 1) {
            self->UpdatePlayerPresence();
            continue;
        }
        const std::uint32_t index =
            g_gameSettings->NetIdOfPlayer(sender->id);
        if (self->debug_log != 0) {
            GameDebugLog(texts::kNetReceivedPacket, LocalStep(self), index, size);
        }
        if (index == 0xffffffffu || self->player_active[index] == 0 || self->player_marks[index] != 0) {
            continue;
        }
        self->player_times[index] = self->now;
        self->player_misses[index] = 0;
        self->packets_received += 1;
        self->bytes_received += size;
        std::uint32_t crc = 0;
        std::memcpy(&crc, packet, sizeof(crc));
        if (crc != self->Crc32(packet + kPacketHeaderBytes, (size - kPacketHeaderBytes) >> 2)) {
            self->bad_packets += 1;
            self->ReportBadPacket(index);
            continue;
        }
        if (size > kPacketHeaderBytes) {
            DispatchPacket(self, packet, size, index);
        }
    }
}

// Purpose: Tells the logic thread (at most every 30 seconds per player)
// that a player's packet arrived damaged.
void __fastcall CNetThread_ReportBadPacket(net::NetThread* self, void*, std::uint32_t index) {
    const std::uint8_t message[8] = {kMessageBadPacket, 0, 8, 1, static_cast<std::uint8_t>(index), 0, 0, 0};
    if (static_cast<std::int32_t>(self->now - self->bad_packet_times[index]) < kBadPacketIntervalMs) {
        return;
    }
    self->bad_packet_times[index] = self->now;
    S3RE_CALL_TOOLED(0x004309c0, Hooked_MessageQueue_Push, decltype(&replay::Hooked_MessageQueue_Push))(
        self->from_net_queue, nullptr, message, sizeof(message) / 4, 0);
}

// Purpose: Fills the ping-information message (each player's step and the
// time since its last packet) for the other players.
void __fastcall CNetThread_FillPingInfo(net::NetThread* self, void*, net::PingInfoMessage* message) {
    // An unused local Watcom vector of 10 ints: only its allocation is left
    // (its vtables on the stack are not stored).
    struct {
        std::uint32_t vtable;
        std::uint32_t unk04;
        void* data;
    } unused{0, 0, msvc6::GameOperatorNew(kPingVectorBytes)};
    std::memset(message, 0, kPingInfoBytes);
    message->header[0] = kMessagePingInfo;
    message->header[1] = self->is_host;
    message->header[2] = kPingInfoBytes;
    message->header[3] = 1;
    auto put = [](net::PingTimes* times, std::uint32_t ping, std::uint32_t silence) {
        *times = {static_cast<std::uint16_t>(ping), static_cast<std::uint16_t>(silence)};
    };
    if (self->is_host != 0) {
        put(&message->host, 0, 0);
        for (int i = 0; i < kNetPlayers; ++i) {
            if (static_cast<std::uint32_t>(i) == self->local_index) {
                put(&message->players[i], 0, 0);
            } else {
                put(&message->players[i], self->average_ping[i], self->now - self->player_times[i]);
            }
        }
    } else {
        const std::uint32_t player = self->host_index;
        if (self->debug_log != 0) {
            GameDebugLog(texts::kNetFillPingInfo, self->now, self->player_times[player],
                         self->now - self->player_times[player]);
        }
        put(&message->host, self->average_ping[player], self->now - self->player_times[player]);
    }
    if (unused.data == nullptr) {
        return;
    }
    watcom::ErrorHook(&unused);
    msvc6::GameOperatorDelete(unused.data);
}

S3RE_HOOK(0x0046ab50, CNetThread_Step, decltype(&CNetThread_Step), Original_CNetThread_Step, CNetThread_Step);
S3RE_HOOK(0x0046ac80, CNetThread_ProcessLogicMessages,decltype(&CNetThread_ProcessLogicMessages), Original_CNetThread_ProcessLogicMessages,
          CNetThread_ProcessLogicMessages);
S3RE_HOOK(0x0046ada0, CNetThread_ReceivePackets,decltype(&CNetThread_ReceivePackets), Original_CNetThread_ReceivePackets,
          CNetThread_ReceivePackets);
S3RE_HOOK(0x0046b010, CNetThread_ReportBadPacket,decltype(&CNetThread_ReportBadPacket), Original_CNetThread_ReportBadPacket,
          CNetThread_ReportBadPacket);
S3RE_HOOK(0x0046bfe0, CNetThread_FillPingInfo,decltype(&CNetThread_FillPingInfo), Original_CNetThread_FillPingInfo, CNetThread_FillPingInfo);

}  // namespace s3re::game
