// The handler of net message 0x12 (Dirk\Net.cpp): every announce packet passes through it, from the network, from our
// own sends and from -play.

#include "game/framework/folded_getters.h"
#include "game/framework/win32_errors.h"
#include "game/net/net_help_types.h"
#include "game/net/net_thread_announce.h"
#include "game/net/event_file_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/framework/virtuals.h"
#include "game/net/net_help_layout.h"
#include "game/net/lobby_client_layout.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uint32_t kAcknowledgeBytes = 8;

constexpr std::uint32_t kAnnounceHeader = 12;  // the packet's payload starts here
constexpr std::uint32_t kCommandHeader = 4;    // the logic's command block's payload starts here
constexpr std::uint8_t kCommandMessage = 1;    // the command block's type byte
constexpr std::uint8_t kAcknowledgeMessage = 0x13;
constexpr std::uint32_t kLineCommand = 1250;
constexpr std::uint32_t kLineAcknowledge = 1289;

// The packet's fields (net_thread.cpp).
constexpr std::size_t kPacketCommand = 1;
constexpr std::size_t kPacketSize = 2;
constexpr std::size_t kPacketSender = 4;
constexpr std::size_t kPacketSequence = 5;
constexpr std::size_t kPacketStep = 6;  // unaligned dword

[[noreturn]] void ThrowOutOfMemory(const GameText& what, std::uint32_t line) {
    Win32_ThrowOutOfMemory(what.c_str(), texts::kNetCppFile.c_str(), line);
    S3RE_UNREACHABLE();
}

std::uint32_t ExecuteStepOf(const std::uint8_t* packet) {
    std::uint32_t step;
    std::memcpy(&step, packet + kPacketStep, 4);
    return step;
}

// Our own announce came back: its sent request is answered. Returns whether none was found (`missed`).
bool MatchSentRequest(net::NetThread* self, net::NetThread* view, const std::uint8_t* packet) {
    net::CRequestType* const request = new net::CRequestType(packet[kPacketSender], packet[kPacketSequence]);
    net::CRequestType* entry = nullptr;
    if (const std::int32_t index = view->outgoing.IndexOf(request); index >= 0) {
        entry = view->outgoing[static_cast<std::uint32_t>(index)];
        view->outgoing.RemoveAt(index);
    }
    bool missed = false;
    if (entry != nullptr) {
        const std::uint32_t sent = CRequestType_GetValue(entry);
        self->OnPingTimeReceived(self->host_index, self->now - sent);
        view->requests_sorted.Append(entry);
    } else {
        missed = true;
        ++view->misses;
    }
    delete request;
    return missed;
}

// The block the logic executes: the packet without its network header.
std::uint8_t* NewCommandBlock(const std::uint8_t* packet) {
    auto* const block =
        static_cast<std::uint8_t*>(msvc6::GameOperatorNew(static_cast<std::uint32_t>(packet[kPacketSize]) - 6));
    if (block == nullptr) {
        ThrowOutOfMemory(texts::kNetExe, kLineCommand);
    }
    std::memcpy(block, packet, 4);
    block[0] = kCommandMessage;
    block[2] = static_cast<std::uint8_t>(block[2] - 8);
    block[3] = 0;
    std::memcpy(block + kCommandHeader, packet + kAnnounceHeader, static_cast<std::uint32_t>(block[2]) - 4);
    return block;
}

}  // namespace

// Takes an announced command (a player's, or a computer player's) into the queue of its ExecuteStep, records it with
// -record, matches our own announces with their sent requests and acknowledges the packet.
std::uint32_t CNetThread_OnNetAnnounce(net::NetThread* self, const std::uint8_t* packet) {
    net::NetThread* const view = self;
    if (self->ttp_refused != 0) {
        if (self->debug_log != 0) {
            DebugLog(texts::kNetAnnounceRefused);
        }
        return 0;
    }
    if (self->debug_log != 0) {
        DebugLog(texts::kNetOnNetAnnounce, static_cast<std::uint32_t>(packet[kPacketSender]),
                 static_cast<std::uint32_t>(packet[kPacketSequence]), ExecuteStepOf(packet),
                 static_cast<std::uint32_t>(packet[kPacketCommand]));
    }
    ++view->announces;
    bool missed = false;
    if (self->is_host == 0 && packet[kPacketSender] == self->local_index) {
        missed = MatchSentRequest(self, view, packet);
    }

    std::uint8_t* const command = NewCommandBlock(packet);
    auto* const message = new net::CExecuteType{command, packet[kPacketSender], packet[kPacketSequence]};

    if (view->execute_types.ValueOf(ExecuteStepOf(packet)).Contains(message)) {
        if (message != nullptr) {
            CExecuteType_Destroy(message);
            msvc6::GameOperatorDelete(message);
        }
        if (packet[kPacketSender] == self->local_index) {
            if (!missed) {
                DebugLog(texts::kNetMultipleFalse);
            }
        } else {
            ++view->misses;
        }
        return 0;
    }

    if (self->recording != 0) {
        if (self->debug_log != 0) {
            DebugLog(texts::kNetAnnounceRecorded, ExecuteStepOf(packet));
        }
        self->event_file->WriteEvent(packet);
    }

    view->execute_types.ValueOf(ExecuteStepOf(packet)).Insert(message);

    auto* const acknowledge = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(kAcknowledgeBytes));
    if (acknowledge == nullptr) {
        ThrowOutOfMemory(texts::kNetAck, kLineAcknowledge);
    }
    acknowledge[0] = kAcknowledgeMessage;
    acknowledge[2] = static_cast<std::uint8_t>(kAcknowledgeBytes);
    acknowledge[3] = 0;
    acknowledge[4] = packet[kPacketSender];
    acknowledge[5] = packet[kPacketSequence];
    if (self->is_host != 0) {
        self->OnNetAcknowledge(acknowledge, self->local_index);
        return msvc6::GameOperatorDelete(acknowledge);
    }
    const std::uint32_t step = ExecuteStepOf(packet);
    view->acknowledge_vector.Append(new net::CAcknowledgeType{acknowledge, step});
    self->step_changed = 1;
    return 0;
}

}  // namespace s3re::game
