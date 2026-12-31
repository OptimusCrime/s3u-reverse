// CNetThread::OnNetAnnounce (0x0046cbd0, Dirk\Net.cpp; s5, a passthrough
// for --log-commands before). thiscall (packet) ret 4, EAX not read. Every
// announce packet (type 0x12: a player's or computer player's command for
// an ExecuteStep; layout in net_thread.cpp) passes through it: from the
// network, from our own sends and from -play (PlayEventsFromFile 0x46b080).
//
//   ttp_refused (+0x30c): with debug logging (+0x88) DebugLog "NET:
//     Announce due to TTP not accepted"; nothing else.
//   Otherwise, with debug logging DebugLog "NET: OnNetAnnounce %i %i %i %i"
//   (sender +4, sequence +5, ExecuteStep +6, command +1); announces (+0x6c)
//   + 1.
//   1. Our own packet (is_host +0xa4 clear and the sender == the local
//      index +0x9c): a CRequestType(sender, sequence) (new 0x14, 0x49d7b0;
//      null: ThrowOutOfMemory("lpReq", Net.cpp, 1226)) is looked up in the
//      sent requests (+0x160, a pointer vector; its slot 3 find(&value, 1,
//      &index) on a non-empty one). Found: the entry removed (the later
//      pointers moved down, signed compare with length - 1; length and
//      filled - 1); a non-null entry: the ping
//      OnPingTimeReceived(host_index +0xa8, now +0x378 - its send time
//      +0x10 (0x49f4d0)) 0x46ec90 and the entry appended to the
//      acknowledged requests (+0x17c, PtrVector::insertAt(length, &entry)
//      0x428d10). Not found or a null entry: `missed` set and the misses
//      (+0x78) + 1. The CRequestType is deleted (its slot 0 with 1).
//   2. The command for the logic: a block of size - 6 bytes (size: the
//      packet's byte +2; null: ThrowOutOfMemory("exe", 1250)) with the
//      packet's first dword, then byte 0 = 1, byte 2 = size - 8 (a byte),
//      byte 3 = 0, and the payload (packet +12, byte 2 - 4 bytes) at +4; a
//      CExecuteType(block, sender, sequence) (new 0xc, 0x5dc820, folded with
//      CStatusMessage's constructor; null:
//      ThrowOutOfMemory("temp1", 1261)).
//   3. The step's list: the skip list +0xc8 keyed by the ExecuteStep (the
//      key stored in +0x140; base_find 0x60bab0, else base_insert 0x60bbe0;
//      the entry is the node - 0x1c, a WCPtrSortedVector<CExecuteType>).
//      When it is not empty and its slot 3 find(&message, 0, &index) finds
//      the message (a repeat): the message destroyed (~CExecuteType
//      0x49d980) and deleted; then for our
//      own packet DebugLog "NET: bMultiple == false" unless `missed`, for
//      others the misses + 1; done.
//   4. With recording (+0x89): DebugLog "NET: OnNetAnnounce: Event recorded
//      at ExecuteStep: %u" (with debug logging) and CEventFile::WriteEvent
//      (+0x94)(packet) 0x49ddf0.
//   5. The message inserted into the step's list (looked up again as in 3)
//      at the index its slot 3 find(&message, 3, &index) gives (0 for an
//      empty list), the inlined WCValOrderedVector insert of
//      net_thread_play_events.cpp (clamped to 0..length with the error hook
//      0x59f200; when full, grow 0 or a failing resize 0x429a00 inserts
//      nothing).
//   6. The acknowledge: a block of 8 bytes (null: ThrowOutOfMemory("ack",
//      1289)): byte 0 = 0x13, 2 = 8, 3 = 0, 4/5 the sender and sequence
//      (1, 6, 7 not written). With is_host: OnNetAcknowledge(block,
//      local index) 0x46d190 and the block deleted. Otherwise a
//      NetSession pair (new 8, 0x5bd200(block, ExecuteStep); null:
//      ThrowOutOfMemory("temp2", 1304)) appended to the outgoing list
//      +0x1b4 (inlined insert at its length; a negative one: the error hook
//      and 0), and step_changed (+0x23c) = 1.
//   EH states: the new blocks of CRequestType / CExecuteType / the pair
//   are deleted when their constructors throw (as ours).

#include "watcom/skip_list.h"
#include "game/net/event_file_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "watcom/error_hook.h"
#include "game/framework/virtuals.h"
#include "game/net/net_help_layout.h"
#include "game/net/lobby_client_layout.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// The functions called here.
namespace s3re::game {
std::uint32_t CRequestType_GetValue(const net::CRequestType* self);  // game/framework/folded_getters.cpp
std::uint32_t CExecuteType_Destroy(net::OwnedBlock* self);           // 0x49d980
}  // namespace s3re::game

namespace s3re::game {
// game/net/lobby_client_records.cpp, game/framework/framework_helpers.cpp
void Win32_ThrowOutOfMemory(const char* text, const char* file,
                            std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game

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

// The list of the commands for `step` (the skip list's entry, which lies
// right before its node; found or inserted).
net::ExecuteTypes* StepList(net::NetThread* view, std::uint32_t step) { return view->execute_types.ValueOf(step); }

std::uint32_t ExecuteStepOf(const std::uint8_t* packet) {
    std::uint32_t step;
    std::memcpy(&step, packet + kPacketStep, 4);
    return step;
}

// 1. Our own announce came back: its sent request is answered. Returns
// whether none was found (`missed`).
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
    delete request;  // slot 0, its scalar deleting destructor, with flags 1
    return missed;
}

// 2. The block the logic executes: the packet without its network header.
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

// Purpose: Takes an announced command (a player's, or a computer player's)
// into the queue of its ExecuteStep, records it with -record, matches our
// own announces with their sent requests and acknowledges the packet.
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

    const net::ExecuteTypes* const list = StepList(view, ExecuteStepOf(packet));
    if (list->Contains(message)) {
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

    StepList(view, ExecuteStepOf(packet))->Insert(message);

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
