// The messages in a block (Dirk\protocol.cpp).

#include "game/net/lobby_group_access.h"
#include "game/framework/virtuals.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using framework::CLMGeneric;

constexpr std::uint32_t kHeaderBytes = 4;      // sizeof (MsgHeader)
constexpr std::uint8_t kMessageIdMessage = 2;  // CLMMessageId (not collected)
constexpr std::int32_t kLineRoomForHeader = 311;
constexpr std::int32_t kLineWithinBlock = 323;

using lobby_protocol::MessageVector;

std::uint32_t BlockSize(framework::CMemoryBlock* block) { return block->Size(); }

// The log of a block that can't be split: the messages collected so far, then a dump of the block's bytes.
void DumpMessages(framework::CMemoryBlock* block, MessageVector* list) {
    DebugLog(texts::kLobInvalidMessageLength);
    for (CLMGeneric& message : *list) {
        const std::uint32_t size = message.GetSize();
        DebugLog(texts::kLobMessageIdSize, message.GetId() & 0xff, size);
    }
    DebugLog(texts::kLobMessageDumpFollows);
    for (std::uint32_t i = 0; i < BlockSize(block); ++i) {
        const std::uint32_t byte = *block->CheckedAt(i);
        DebugLog(texts::kLobDumpByte, i, byte);
    }
}

// The message at pos into `message`; collected unless it is a CLMMessageId. Returns the new position.
std::uint32_t TakeMessage(framework::CMemoryBlock* block, CLMGeneric* message, MessageVector* list, std::uint32_t pos) {
    if (BlockSize(block) - pos < kHeaderBytes) {
        protocol::CheckFailedFormatted(texts::kDataLengthRoomForHeader, kLineRoomForHeader,
                                       texts::kInvalidMessageLengthNoHeader, pos, BlockSize(block));
    }
    const std::uint8_t* const at = block->CheckedAt(pos);
    framework::CLMGeneric temporary(at, 0, BlockSize(block) - pos);
    message->block.Assign(&temporary.block);
    if (static_cast<std::uint8_t>(message->GetId()) != kMessageIdMessage) {
        list->Append(*message);
    }
    pos += message->GetSize();
    if (pos > BlockSize(block)) {
        protocol::CheckFailedFormatted(texts::kPosWithinDataLength, kLineWithinBlock, texts::kInvalidMessageLength, pos,
                                       BlockSize(block));
    }
    return pos;
}

// All the block's messages; an error is logged with a dump.
void TakeMessages(framework::CMemoryBlock* block, CLMGeneric* message, MessageVector* list) {
    try {
        std::uint32_t pos = 0;
        while (pos < BlockSize(block)) {
            pos = TakeMessage(block, message, list, pos);
        }
    } catch (...) {
        DumpMessages(block, list);
        throw;
    }
}

}  // namespace

// Splits a received block of lobby protocol bytes into its messages (all but the message-number ones), for the receiver
// to handle.
MessageVector framework::CLMMessageBlock::GetMessages() {
    MessageVector list;
    framework::CLMGeneric message;
    TakeMessages(&block, &message, &list);
    return list;
}

S3RE_METHOD(0x00601810, framework::CLMMessageBlock::GetMessages);

// Keeps the messages of a received block from `index` on as a block of their own, stored under its first message number
// until the messages before it have arrived (probably: an out-of-order block).
void lobby_protocol::PlayerProtocol::HoldBackMessagesFrom(s3re::game::framework::CLMMessageBlock* block,
                                                          std::uint32_t index) {
    framework::CLMMessageBlock held(block->GetAddress(), block->FirstMessageId());
    const MessageVector messages = block->GetMessages();
    for (std::uint32_t i = index; i < messages.size(); ++i) {
        held.AppendMessage(&messages[i]);
    }
    blocks.Insert(held.FirstMessageId(), held);
    pendingBlocks = held.FirstMessageId();
}

S3RE_METHOD(0x00605600, lobby_protocol::PlayerProtocol::HoldBackMessagesFrom);

}  // namespace s3re::game
