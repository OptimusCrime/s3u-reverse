// The step of the in-game network thread and the parts it runs every time (Dirk\Net.cpp).

#include "game/framework/wait_times.h"
#include "game/net/net_thread_send_mask.h"
#include "game/net/net_thread_tick_message.h"
#include "tooling/net_schedule.h"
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
#include "registration.h"
#include "system/clock.h"
#include "game/net/message_bytes.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {}     // namespace s3re::game
namespace s3re::tooling {}  // namespace s3re::tooling

namespace s3re::game {

namespace {

using net::NetThread;

constexpr std::uint32_t kWaitKindNet = 1;             // App::WaitTime's kind for this wait
constexpr std::uint32_t kPacketBufferBytes = 0x9c40;  // 40,000
constexpr std::uint32_t kPacketHeaderBytes = 4;       // the CRC
constexpr std::uint32_t kLogicMessageDwords = 100;    // ProcessLogicMessages' buffer
constexpr std::uint32_t kAssertLine = 499;            // Net.cpp line of the invalid-message assertion
constexpr std::int32_t kBadPacketIntervalMs = 30000;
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

constexpr std::uint8_t kMessageBadPacket = 8;    // ReportBadPacket's message to the logic
constexpr std::uint8_t kMessagePingInfo = 0x22;  // FillPingInfo's message

// Does nothing.
void NetThread_IgnoreMessage(const net::NetThread* /*self*/, const std::uint8_t* /*message*/,
                             std::uint32_t /*sender*/) {}
using Member0 = std::uint32_t (*)(std::uintptr_t);
using Member1 = std::uint32_t (*)(net::NetThread*, std::uint32_t a);
using Member2 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a, std::uint32_t b, std::uint32_t c);

// A message from the logic thread, popped as dwords.
union LogicMessageBuffer {
    std::uint32_t dwords[kLogicMessageDwords];
    std::uint8_t bytes[4 * kLogicMessageDwords];
    net::NetMessageHead toPlayers;
    net::TickMessage step;
};

std::uint32_t LocalStep(const NetThread* thread) { return thread->player_steps[thread->local_index]; }

// Waits for work when there is none (0x46ab75).
void WaitForWork(NetThread* thread) {
    if (thread->to_net_queue->count == 0 && !thread->local_player->HasMessages()) {
        const std::uint32_t timeout = App_WaitTime(kWaitKindNet);
        Win32_CWin32WaitableBag_WaitFor(&thread->waits, timeout, 0);
    }
}

void StepBody(NetThread* thread);

}  // namespace

void net::NetThread::Step() {
    try {
        StepBody(this);
    } catch (framework::CTimeout* caught) {
        delete caught;
    }
}

namespace {

// One step; a time-out ends it.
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
            DebugLog(texts::kNetTransferAt, LocalStep(thread));
        }
        thread->SendStepMessages();
        thread->last_transfer = thread->now;
    }
    thread->step_changed = 0;
}

}  // namespace

// Handles the messages the logic thread sent to the network thread (commands to send, player changes).
void net::NetThread::ProcessLogicMessages() {
    LogicMessageBuffer message;
    while (to_net_queue->count != 0) {
        message.dwords[0] = *MessageQueue_Pop(to_net_queue);
        const std::uint32_t dwords = message.bytes[2] >> 2;
        for (std::uint32_t i = 1; i < dwords; ++i) {
            message.dwords[i] = *MessageQueue_Pop(to_net_queue);
        }
        const std::uint8_t type = message.bytes[0];
        switch (static_cast<LogicMessage>(type)) {
        case LogicMessage::MarkPlayer: MarkPlayerAndUpdate(message.bytes); break;
        case LogicMessage::Type6: CNetThread_SendToPlayerMask(this, &message.toPlayers); break;
        case LogicMessage::Type32: CNetThread_OnLogicCurrentStep(this, &message.step); break;
        case LogicMessage::Type33: tooling::OnLogicRequestWithTooling(this, message.bytes); break;
        default: Win32_ThrowAssertmentFailed(texts::kNetInvalidLogicMessage, texts::kNetCppFile, kAssertLine); break;
        }
    }
}

namespace {

// The messages of one packet (from offset 4) (0x46aeac).
void DispatchPacket(net::NetThread* self, const std::uint8_t* packet, std::uint32_t size, std::uint32_t sender) {
    std::uint32_t offset = kPacketHeaderBytes;
    while (offset < size) {
        const std::uint8_t* const message = packet + (offset & ~3u);
        const std::uint8_t type = message[0];
        switch (static_cast<NetMessage>(type)) {
        case NetMessage::ToLogic: self->PassToLogic(message, sender); break;
        case NetMessage::Ignored: NetThread_IgnoreMessage(self, message, sender); break;
        case NetMessage::Type17: self->OnNetExecuteTo(MessageAs<net::ExecuteToMessage>(message)); break;
        case NetMessage::Announce: Hooked_CNetThread_OnNetAnnounce(self, message); break;
        case NetMessage::Type19: self->OnNetAcknowledge(message, sender); break;
        case NetMessage::Type22: self->OnNetNewHost(MessageAs<net::NewHostMessage>(message), sender); break;
        case NetMessage::Type23: self->OnMaxExecuteTo(MessageAs<net::MaxExecuteToMessage>(message), sender); break;
        case NetMessage::CorrectExecuteTo: self->CorrectExecuteTo(MessageAs<net::ExecuteToMessage>(message)); break;
        case NetMessage::CurrentStep:
            self->OnNetCurrentStep(MessageAs<net::CurrentStepMessage>(message), sender);
            break;
        case NetMessage::Type33: tooling::OnNetRequestWithTooling(self, message, sender); break;
        case NetMessage::Status: self->PostStatus(MessageAs<net::PingInfoMessage>(message)); break;
        default: DebugLog(texts::kNetInvalidNetMessage, static_cast<std::uint32_t>(message[0])); return;
        }
        offset += message[2];
    }
}

}  // namespace

// Receives the packets the other players sent, checks them and hands their messages to the handlers.
void net::NetThread::ReceivePackets() {
    std::uint8_t packet[kPacketBufferBytes];
    while (local_player->GetMessageCount() != 0) {
        std::uint32_t size = 0;
        const framework::CPlayer* const sender =
            static_cast<framework::CGameLocalPlayer*>(local_player)->ReceiveFrom(packet, &size);
        if (sender == nullptr) {
            UpdatePlayerPresence();
            continue;
        }
        const std::uint32_t index = g_gameSettings->NetIdOfPlayer(sender->id);
        if (debug_log != 0) {
            DebugLog(texts::kNetReceivedPacket, LocalStep(this), index, size);
        }
        if (index == 0xffffffffu || player_active[index] == 0 || player_marks[index] != 0) {
            continue;
        }
        player_times[index] = now;
        player_misses[index] = 0;
        packets_received += 1;
        bytes_received += size;
        std::uint32_t crc = 0;
        std::memcpy(&crc, packet, sizeof(crc));
        if (crc != Crc32(packet + kPacketHeaderBytes, (size - kPacketHeaderBytes) >> 2)) {
            bad_packets += 1;
            ReportBadPacket(index);
            continue;
        }
        if (size > kPacketHeaderBytes) {
            DispatchPacket(this, packet, size, index);
        }
    }
}

// Tells the logic thread (at most every 30 seconds per player) that a player's packet arrived damaged.
void net::NetThread::ReportBadPacket(std::uint32_t index) {
    const std::uint8_t message[8] = {kMessageBadPacket, 0, 8, 1, static_cast<std::uint8_t>(index), 0, 0, 0};
    if (static_cast<std::int32_t>(now - bad_packet_times[index]) < kBadPacketIntervalMs) {
        return;
    }
    bad_packet_times[index] = now;
    replay::Hooked_MessageQueue_Push(from_net_queue, message, sizeof(message) / 4, 0);
}

// Fills the ping-information message (each player's step and the time since its last packet) for the other players.
void net::NetThread::FillPingInfo(net::PingInfoMessage* message) {
    std::memset(message, 0, kPingInfoBytes);
    message->header[0] = kMessagePingInfo;
    message->header[1] = is_host;
    message->header[2] = kPingInfoBytes;
    message->header[3] = 1;
    auto put = [](net::PingTimes* times, std::uint32_t ping, std::uint32_t silence) {
        *times = {static_cast<std::uint16_t>(ping), static_cast<std::uint16_t>(silence)};
    };
    if (is_host != 0) {
        put(&message->host, 0, 0);
        for (int i = 0; i < kNetPlayers; ++i) {
            if (static_cast<std::uint32_t>(i) == local_index) {
                put(&message->players[i], 0, 0);
            } else {
                put(&message->players[i], average_ping[i], now - player_times[i]);
            }
        }
    } else {
        const std::uint32_t player = host_index;
        if (debug_log != 0) {
            DebugLog(texts::kNetFillPingInfo, now, player_times[player], now - player_times[player]);
        }
        put(&message->host, average_ping[player], now - player_times[player]);
    }
}

S3RE_METHOD(0x0046ac80, net::NetThread::ProcessLogicMessages);
S3RE_METHOD(0x0046ada0, net::NetThread::ReceivePackets);
S3RE_METHOD(0x0046b010, net::NetThread::ReportBadPacket);
S3RE_METHOD(0x0046bfe0, net::NetThread::FillPingInfo);

}  // namespace s3re::game
