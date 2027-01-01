// The handler of net message 0x12 (Dirk\Net.cpp): every announce packet passes through it, from the network, from our
// own sends and from -play.

#include "game/class_types.h"
#include "game/framework/win32_errors.h"
#include "game/net/event_file_layout.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "game/net/net_help_layout.h"
#include "game/net/lobby_client_layout.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <utility>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kAcknowledgeBytes = 8;

constexpr std::uint32_t kAnnounceHeader = 12;  // the packet's payload starts here
constexpr std::uint32_t kCommandHeader = 4;    // the logic's command block's payload starts here
constexpr std::uint8_t kCommandMessage = 1;    // the command block's type byte
constexpr std::uint8_t kAcknowledgeMessage = 0x13;

// The packet's fields (net_thread.cpp).
constexpr std::size_t kPacketCommand = 1;
constexpr std::size_t kPacketSize = 2;
constexpr std::size_t kPacketSender = 4;
constexpr std::size_t kPacketSequence = 5;
constexpr std::size_t kPacketStep = 6;  // unaligned dword

std::uint32_t ExecuteStepOf(const std::uint8_t* packet) {
    std::uint32_t step;
    std::memcpy(&step, packet + kPacketStep, 4);
    return step;
}

// Our own announce came back: its sent request is answered. Returns whether none was found (`missed`).
bool MatchSentRequest(net::NetThread* self, const std::uint8_t* packet) {
    const std::int32_t index =
        self->outgoing.IndexOf(net::CRequestType(packet[kPacketSender], packet[kPacketSequence]));
    if (index < 0) {
        ++self->misses;
        return true;
    }
    net::CRequestType request = std::move(self->outgoing[static_cast<std::uint32_t>(index)]);
    self->outgoing.RemoveAt(index);
    self->OnPingTimeReceived(self->host_index, self->now - request.sent_time);
    self->requests_sorted.Append(std::move(request));
    return false;
}

// The block the logic executes: the packet without its network header.
std::unique_ptr<std::uint8_t[]> NewCommandBlock(const std::uint8_t* packet) {
    auto block = std::make_unique<std::uint8_t[]>(static_cast<std::uint32_t>(packet[kPacketSize]) - 6);
    std::memcpy(block.get(), packet, 4);
    block[0] = kCommandMessage;
    block[2] = static_cast<std::uint8_t>(block[2] - 8);
    block[3] = 0;
    std::memcpy(block.get() + kCommandHeader, packet + kAnnounceHeader, static_cast<std::uint32_t>(block[2]) - 4);
    return block;
}

}  // namespace

// Takes an announced command (a player's, or a computer player's) into the queue of its ExecuteStep, records it with
// -record, matches our own announces with their sent requests and acknowledges the packet.
void net::NetThread::OnNetAnnounce(const std::uint8_t* packet) {
    if (ttp_refused != 0) {
        if (debug_log != 0) {
            DebugLog(texts::kNetAnnounceRefused);
        }
        return;
    }
    if (debug_log != 0) {
        DebugLog(texts::kNetOnNetAnnounce, static_cast<std::uint32_t>(packet[kPacketSender]),
                 static_cast<std::uint32_t>(packet[kPacketSequence]), ExecuteStepOf(packet),
                 static_cast<std::uint32_t>(packet[kPacketCommand]));
    }
    ++announces;
    bool missed = false;
    if (is_host == 0 && packet[kPacketSender] == local_index) {
        missed = MatchSentRequest(this, packet);
    }

    net::CExecuteType command{NewCommandBlock(packet), packet[kPacketSender], packet[kPacketSequence]};
    net::ExecuteTypes& commands = execute_types.ValueOf(ExecuteStepOf(packet));
    if (commands.Contains(command)) {
        if (packet[kPacketSender] == local_index) {
            if (!missed) {
                DebugLog(texts::kNetMultipleFalse);
            }
        } else {
            ++misses;
        }
        return;
    }

    if (recording != 0) {
        if (debug_log != 0) {
            DebugLog(texts::kNetAnnounceRecorded, ExecuteStepOf(packet));
        }
        event_file->WriteEvent(packet);
    }

    commands.Insert(std::move(command));

    auto acknowledge = std::make_unique<std::uint8_t[]>(kAcknowledgeBytes);
    acknowledge[0] = kAcknowledgeMessage;
    acknowledge[2] = static_cast<std::uint8_t>(kAcknowledgeBytes);
    acknowledge[3] = 0;
    acknowledge[4] = packet[kPacketSender];
    acknowledge[5] = packet[kPacketSequence];
    if (is_host != 0) {
        OnNetAcknowledge(acknowledge.get(), local_index);
        return;
    }
    const std::uint32_t step = ExecuteStepOf(packet);
    acknowledge_vector.Append(net::CAcknowledgeType{std::move(acknowledge), step});
    step_changed = 1;
}

}  // namespace s3re::game
