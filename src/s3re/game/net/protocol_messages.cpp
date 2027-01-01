// Lobby protocol messages (Dirk\protocol.cpp): a message's reading and writing members, the small message classes, and
// blocks of messages waiting to be sent. A message starts with a four-byte header: the message id (byte 0), a zero byte
// and the size including the header (word at +2); the payload follows. A failed check throws the lobby's data error.

#include "game/framework/framework_helpers.h"
#include "game/framework/win32_exceptions.h"
#include "game/net/protocol_messages.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/debug_log.h"
#include "game/net/message_bytes.h"
#include "game/net/protocol.h"
#include "game/net/protocol_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {}  // namespace s3re::game
namespace s3re::game::framework {
struct CMemoryBlock;
}  // namespace s3re::game::framework

namespace s3re::game {

namespace {

using framework::CLMGeneric;
using framework::CLMMessageBlock;
using framework::CMemoryBlock;

// Message ids (header byte 0) of the message classes here.
enum class MessageId : std::uint8_t {
    AcknowledgeMessages = 0,
    MinMissingAcknowledge = 1,
    MessageId = 2,
    CloseConnection = 3,
    AdjustConnectionTimeout = 254,
    OpenConnection = 255,
};

constexpr std::uint32_t kHeaderBytes = 4;  // sizeof (MsgHeader)

// The source lines the original's checks report.
constexpr std::int32_t kLineCheckedAt = 127;
constexpr std::int32_t kLineCtorMaxSize = 411;
constexpr std::int32_t kLineSizeHasHeader = 432;
constexpr std::int32_t kLineSizeHeaderSize = 433;
constexpr std::int32_t kLineDataHasHeader = 439;
constexpr std::int32_t kLineRead = 503;
constexpr std::int32_t kLineReadString = 521;
constexpr std::int32_t kLineGetHeader = 601;
constexpr std::int32_t kLineMessageIdSize = 654;
constexpr std::int32_t kLineDwordPayloadSize = 735;

}  // namespace

// --- The checks

namespace protocol {

void CheckFailedThrowing(DataErrorThrower thrower, const GameText& text, std::int32_t line) {
    const std::string file(texts::kProtocolFile.c_str());
    const std::string message(text.c_str());
    thrower(&message, &file, line);
    S3RE_UNREACHABLE();  // the thrower never returns
}

void CheckFailed(const GameText& text, std::int32_t line) { CheckFailedThrowing(&Lobby_ThrowDataError, text, line); }

void CheckFailedFormatted(const GameText& text, std::int32_t line, const GameText& format, std::uint32_t a) {
    const std::string file(texts::kProtocolFile.c_str());
    const std::string message(text.c_str());
    Lobby_ThrowDataErrorFormatted(&message, &file, line, format.c_str(), a);
    S3RE_UNREACHABLE();
}

void CheckFailedFormatted(const GameText& text, std::int32_t line, const GameText& format, std::uint32_t a,
                          std::uint32_t b) {
    const std::string file(texts::kProtocolFile.c_str());
    const std::string message(text.c_str());
    Lobby_ThrowDataErrorFormatted(&message, &file, line, format.c_str(), a, b);
    S3RE_UNREACHABLE();
}

}  // namespace protocol

std::uint32_t Lobby_CLMMessageId_GetMessageId(s3re::game::framework::CLMGeneric* self);
lobby_protocol::ProtocolRecord* Lobby_ResetRecord_603ef0(lobby_protocol::ProtocolRecord* self);

namespace {

std::uint32_t BlockSize(framework::CMemoryBlock* block) { return block->Size(); }

std::uint8_t* CheckedAt(framework::CMemoryBlock* block, std::uint32_t index) { return block->CheckedAt(index); }

std::uint32_t Header(framework::CLMGeneric* message) {
    std::uint32_t header = 0;
    return *message->GetHeader(&header);
}

std::uint32_t MessageSize(framework::CLMGeneric* message) { return message->GetSize(); }

CMemoryBlock* Data(framework::CLMGeneric* message) { return message->GetData(); }

std::uint32_t ReadPos(const std::int32_t* offset) {
    return offset != nullptr ? static_cast<std::uint32_t>(*offset) + kHeaderBytes : kHeaderBytes;
}

constexpr std::uint32_t IdNumber(MessageId id) { return static_cast<std::uint32_t>(id); }

}  // namespace

// --- CMemoryBlock ----------------------------------------------------------

S3RE_METHOD(0x00600f10, framework::CMemoryBlock::CheckedAt);

// The address of byte `index` of a protocol buffer, with a check that it lies inside the used bytes (reading a received
// message).
std::uint8_t* framework::CMemoryBlock::CheckedAt(std::uint32_t index) {
    CMemoryBlock* const block = this;
    if (index >= block->used) {
        DebugLog(texts::kDataAccessError, index, block->used);
        if (index >= block->used) {
            protocol::CheckFailed(texts::kIndexBelowUsed, kLineCheckedAt);
        }
    }
    return block->data + index;
}

// --- CLMGeneric: the header and the bytes ----------------------------------

S3RE_METHOD(0x00602ff0, framework::CLMGeneric::GetHeader);

// Reads a protocol message's header dword (its id and size).
std::uint32_t* framework::CLMGeneric::GetHeader(std::uint32_t* out) {
    framework::CMemoryBlock* block = &this->block;
    if (BlockSize(block) < kHeaderBytes) {
        protocol::CheckFailedFormatted(texts::kDataLengthAtLeast4, kLineGetHeader, texts::kMessageWithoutHeader,
                                       BlockSize(block));
    }
    std::uint8_t bytes[kHeaderBytes];
    for (std::uint32_t i = 0; i < kHeaderBytes; ++i) {
        bytes[i] = *CheckedAt(block, i);
    }
    std::memcpy(out, bytes, kHeaderBytes);
    return out;
}

S3RE_METHOD(0x006021b0, framework::CLMGeneric::GetSize);

// The size of a protocol message from its header (header included), with checks that it has a valid header.
std::uint32_t framework::CLMGeneric::GetSize() {
    if (BlockSize(&block) < kHeaderBytes) {
        protocol::CheckFailed(texts::kDataLengthAtLeast4, kLineSizeHasHeader);
    }
    if ((Header(this) >> 16) < kHeaderBytes) {
        protocol::CheckFailed(texts::kHeaderSizeAtLeast4, kLineSizeHeaderSize);
    }
    return Header(this) >> 16;
}

S3RE_METHOD(0x006021a0, framework::CLMGeneric::GetId);

// The id of a protocol message (which kind of message it is).
std::uint32_t framework::CLMGeneric::GetId() { return Header(this) & 0xFF; }

S3RE_METHOD(0x00602580, framework::CLMGeneric::GetData);

// The bytes of a protocol message, checked to hold a header.
CMemoryBlock* framework::CLMGeneric::GetData() {
    CMemoryBlock* const block = &this->block;
    if (BlockSize(block) < kHeaderBytes) {
        protocol::CheckFailed(texts::kDataLengthAtLeast4, kLineDataHasHeader);
    }
    return block;
}

S3RE_METHOD(0x006027f0, framework::CLMGeneric::Write);

// Appends n bytes to a protocol message's payload and adds them to the size in its header.
std::uint32_t framework::CLMGeneric::Write(const void* p, std::uint32_t n) {
    const std::uint32_t header = Header(this);
    const auto size = static_cast<std::uint16_t>((header >> 16) + n);
    SetHeader((header & 0xFFFF) | (static_cast<std::uint32_t>(size) << 16));
    return block.AppendBytes(p, n);
}

S3RE_METHOD(0x00602830, framework::CLMGeneric::WriteString);

// Appends a text with its terminating zero to a protocol message.
std::uint32_t framework::CLMGeneric::WriteString(const std::string* s) {
    const char* text = s->c_str();
    return Write(text, static_cast<std::uint32_t>(s->size() + 1));
}

S3RE_METHOD(0x00602850, framework::CLMGeneric::Read);

// Reads n bytes of a protocol message's payload at *offset (0 without one) and advances the offset (parsing a received
// message).
std::uint32_t framework::CLMGeneric::Read(void* out, std::uint32_t n, std::int32_t* offset) {
    const std::uint32_t pos = ReadPos(offset);
    if (static_cast<std::int32_t>(MessageSize(this)) < static_cast<std::int32_t>(pos + n)) {
        protocol::CheckFailed(texts::kSizeCoversRead, kLineRead);
    }
    std::memcpy(out, CheckedAt(Data(this), pos), n);
    if (offset != nullptr) {
        *offset += static_cast<std::int32_t>(n);
    }
    return n;
}

S3RE_METHOD(0x00602e20, framework::CLMGeneric::ReadDword);

// Reads a dword of a protocol message's payload at *offset.
std::uint32_t framework::CLMGeneric::ReadDword(std::int32_t* offset) {
    std::uint32_t value = 0;
    Read(&value, sizeof(value), offset);
    return value;
}

S3RE_METHOD(0x00602af0, framework::CLMGeneric::ReadString);

// Reads a zero-terminated text of a protocol message's payload at *offset into a string.
std::string framework::CLMGeneric::ReadString(std::int32_t* offset) {
    const std::uint32_t pos = ReadPos(offset);
    const std::string text(MessageAs<char>(CheckedAt(Data(this), pos)));
    const std::uint32_t length = static_cast<std::uint32_t>(text.size());
    if (MessageSize(this) < pos + length + 1) {
        protocol::CheckFailed(texts::kSizeCoversString, kLineReadString);
    }
    if (offset != nullptr) {
        *offset += static_cast<std::int32_t>(length + 1);
    }
    return text;
}

// --- CLMGeneric: constructors -----------------------------------------------

S3RE_METHOD(0x00601ef0, framework::CLMGeneric::CLMGeneric);

// A protocol message from received bytes (size 0: take the size from their header, which may not exceed maxSize).
framework::CLMGeneric::CLMGeneric(const void* data, std::uint32_t size, std::int32_t maxSize) {
    Lobby_CMemoryBlock_Construct(&block);
    if (data != nullptr) {
        if (size == 0) {
            std::uint16_t headerSize;
            std::memcpy(&headerSize, static_cast<const std::uint8_t*>(data) + 2, sizeof(headerSize));
            size = headerSize;
            if (static_cast<std::int32_t>(size) > maxSize) {
                protocol::CheckFailedFormatted(texts::kDatasizeWithinMax, kLineCtorMaxSize,
                                               texts::kInvalidMessageLength, size, static_cast<std::uint32_t>(maxSize));
            }
        }
        if (size != 0) {
            block.AppendBytes(data, size);
        }
    }
}

S3RE_METHOD(0x00601e40, framework::CLMGeneric::CLMGeneric);

framework::CLMGeneric::CLMGeneric() { Lobby_CMemoryBlock_Construct(&block); }

// --- the message classes ----------------------------------------------------

S3RE_METHOD(0x006032b0, lobby::CLMMessageId::CLMMessageId);

// Constructor of the protocol message that carries a message number (id 2).
lobby::CLMMessageId::CLMMessageId(std::uint32_t id) : CLMGeneric(IdNumber(MessageId::MessageId)) {
    Write(&id, sizeof(id));
}

namespace {

// The payload of a message that holds exactly one dword.
std::uint32_t DwordPayload(framework::CLMGeneric* self, const GameText& check, std::int32_t line) {
    if (MessageSize(self) - kHeaderBytes != sizeof(std::uint32_t)) {
        protocol::CheckFailed(check, line);
    }
    std::uint32_t value;
    std::memcpy(&value, CheckedAt(Data(self), kHeaderBytes), sizeof(value));
    return value;
}

}  // namespace

S3RE_FUNCTION(0x00603310, Lobby_CLMMessageId_GetMessageId);

// The message number a CLMMessageId carries.
std::uint32_t Lobby_CLMMessageId_GetMessageId(s3re::game::framework::CLMGeneric* self) {
    return DwordPayload(self, texts::kMessageIdPayloadSize, kLineMessageIdSize);
}

S3RE_METHOD(0x00603560, lobby::CLMAcknowledgeMessages::CLMAcknowledgeMessages);

// Constructor of the protocol message that acknowledges received messages (id 0; the numbers are written by the
// caller).
lobby::CLMAcknowledgeMessages::CLMAcknowledgeMessages() : CLMGeneric(IdNumber(MessageId::AcknowledgeMessages)) {}

S3RE_METHOD(0x00603880, lobby::CLMMinMissingAcknowledge::CLMMinMissingAcknowledge);

// Constructor of the protocol message that names the lowest message number still missing an acknowledgement (id 1; no
// payload for 0).
lobby::CLMMinMissingAcknowledge::CLMMinMissingAcknowledge(std::uint32_t value)
    : CLMGeneric(IdNumber(MessageId::MinMissingAcknowledge)) {
    if (value != 0) {
        Write(&value, sizeof(value));
    }
}

S3RE_METHOD(0x006038e0, framework::CLMGeneric::WriteDword);

// Appends a dword to a protocol message's payload.
std::uint32_t framework::CLMGeneric::WriteDword(std::uint32_t value) { return Write(&value, sizeof(value)); }

S3RE_METHOD(0x006038f0, framework::CLMGeneric::GetDwordPayload);

// The dword payload of a protocol message that holds exactly one (e.g. a CLMMinMissingAcknowledge's or
// CLMOpenConnection's value).
std::uint32_t framework::CLMGeneric::GetDwordPayload() {
    return DwordPayload(this, texts::kDwordPayloadSize, kLineDwordPayloadSize);
}

S3RE_METHOD(0x00603b40, lobby::CLMCloseConnection::CLMCloseConnection);

// Constructor of the protocol message that closes a connection (id 3).
lobby::CLMCloseConnection::CLMCloseConnection() : CLMGeneric(IdNumber(MessageId::CloseConnection)) {}

S3RE_METHOD(0x00603b60, lobby::CLMOpenConnection::CLMOpenConnection);

// Constructor of the protocol message that opens a connection (id 255, with a dword).
lobby::CLMOpenConnection::CLMOpenConnection(std::uint32_t value) : CLMGeneric(IdNumber(MessageId::OpenConnection)) {
    WriteDword(value);
}

S3RE_METHOD(0x00603bc0, lobby::CLMAdjustConnectionTimeout::CLMAdjustConnectionTimeout);

// Constructor of the protocol message that changes a connection's timeout (id 254, with the new value).
lobby::CLMAdjustConnectionTimeout::CLMAdjustConnectionTimeout(std::uint32_t value)
    : CLMGeneric(IdNumber(MessageId::AdjustConnectionTimeout)) {
    WriteDword(value);
}

// --- CLMMessageBlock --------------------------------------------------------

S3RE_METHOD(0x00601370, framework::CLMMessageBlock::CLMMessageBlock);

// A block of protocol messages to send, starting with a message number unless it is 0, or a received one from its
// bytes.
framework::CLMMessageBlock::CLMMessageBlock(lobby::SocketAddress* key_, std::uint32_t messageId) {
    Lobby_CMemoryBlock_Construct(&block);
    key = key_;
    firstSent = 0;
    resendAt = 0;
    resends = 0;
    if (messageId != 0) {
        AppendMessageId(messageId);
    }
}

S3RE_METHOD(0x00601400, framework::CLMMessageBlock::CLMMessageBlock);

framework::CLMMessageBlock::CLMMessageBlock(lobby::SocketAddress* key_, const void* data, std::uint32_t size) {
    Lobby_CMemoryBlock_Construct(&block);
    key = key_;
    firstSent = 0;
    resendAt = 0;
    resends = 0;
    block.AppendBytes(data, size);
}

S3RE_METHOD(0x006014b0, framework::CLMMessageBlock::~CLMMessageBlock);

// Destructor of a block of protocol messages.
framework::CLMMessageBlock::~CLMMessageBlock() noexcept(false) { Clear(); }

S3RE_METHOD(0x00601510, framework::CLMMessageBlock::Assign);

// Assignment of a block of protocol messages (bytes and resend state).
s3re::game::framework::CLMMessageBlock* framework::CLMMessageBlock::Assign(
    const s3re::game::framework::CLMMessageBlock* other) {
    if (this != other) {
        CLMMessageBlock* const to = this;
        const CLMMessageBlock* const from = other;
        Clear();
        to->block.Assign(&from->block);
        to->key = from->key;
        to->firstSent = from->firstSent;
        to->resendAt = from->resendAt;
        to->resends = from->resends;
    }
    return this;
}

S3RE_METHOD(0x006017b0, framework::CLMMessageBlock::SetSent);

// Stamps a block of protocol messages with the time it was sent.
void framework::CLMMessageBlock::SetSent(std::uint32_t time) {
    firstSent = time;
    resendAt = time;
}

S3RE_METHOD(0x006017f0, framework::CLMMessageBlock::AppendMessage);

// Appends a protocol message to a block of messages to send.
void framework::CLMMessageBlock::AppendMessage(const void* message) {
    CMemoryBlock* const bytes = Data(static_cast<CLMGeneric*>(const_cast<void*>(message)));
    block.Append(bytes);
}

S3RE_METHOD(0x00601d10, framework::CLMMessageBlock::AppendMessageId);

// Appends a message number message (CLMMessageId) to a block of messages to send.
void framework::CLMMessageBlock::AppendMessageId(std::uint32_t id) {
    lobby::CLMMessageId message(id);
    AppendMessage(&message);
}

S3RE_METHOD(0x00601d70, framework::CLMMessageBlock::FirstMessageId);

// The message number at the start of a block of protocol messages (0 if the block doesn't start with one).
std::uint32_t framework::CLMMessageBlock::FirstMessageId() {
    framework::CLMGeneric first;
    framework::CMemoryBlock* bytes = &block;
    const std::uint32_t size = BlockSize(bytes);
    framework::CLMGeneric parsed(CheckedAt(bytes, 0), 0, size);
    first.block.Assign(&parsed.block);
    std::uint32_t id = 0;
    if ((first.GetId() & 0xFF) == static_cast<std::uint32_t>(MessageId::MessageId)) {
        id = Lobby_CLMMessageId_GetMessageId(&first);
    }
    return id;
}

S3RE_METHOD(0x00601e20, framework::CLMMessageBlock::Clear);

// Empties a block of protocol messages and resets its resend state.
std::uint32_t framework::CLMMessageBlock::Clear() {
    CLMMessageBlock* const block = this;
    Lobby_FreeBlock_601250(&block->block);
    block->key = nullptr;
    block->firstSent = 0;
    block->resendAt = 0;
    block->resends = 0;
    return 0;
}

S3RE_FUNCTION(0x00603ef0, Lobby_ResetRecord_603ef0);

// Resets four fields of the record both protocol classes hold (its meaning is not known).
lobby_protocol::ProtocolRecord* Lobby_ResetRecord_603ef0(lobby_protocol::ProtocolRecord* self) {
    self->unk00[0] = 0;
    self->unk00[1] = 0;
    self->unk00[5] = 0;
    self->maxReceivedAhead = 0;
    return self;
}

}  // namespace s3re::game
