// A lobby player's connection: opening and closing it, and the blocks received and sent (Dirk\protocol.cpp).

#include "game/net/protocol_player_state.h"
#include "game/net/protocol_players.h"
#include "game/strings.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/lobby_errors_layout.h"
#include "game/framework/virtuals.h"
#include "game/graphics/gfx_records.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/protocol.h"
#include "game/net/protocol_layout.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "msvc6/random.h"
#include "registration.h"
#include "system/clock.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

namespace {

using lobby_protocol::PlayerProtocol;

// The protocol states: 0 idle, 1 opening (our CLMOpenConnection sent), 2 answered (an incoming open answered, its
// acknowledgement awaited), 3 open (also after a refusing Answer), 4 closed by the peer (its CLMCloseConnection arrived
// while open), 5 close me (our Close sent while open), 6 closed (both sides), 7 timed out, 8 SetClosed.
constexpr std::int32_t kStateOpen = 3;          // iStateOpen; Close: 3 -> 5
constexpr std::int32_t kStateClosedByPeer = 4;  // Close: 4 -> 6
constexpr std::int32_t kStateCloseMe = 5;       // iStateCloseMe
constexpr std::int32_t kStateClosed = 6;
constexpr std::int32_t kInvalidStateLine = 1010;  // protocol.cpp
constexpr std::uint32_t kConnectionNotifyArg2 = 1;
constexpr std::uint32_t kConnectionNotifyArg3 = 2;
constexpr std::int32_t kStateOpenCheckLine = 1508;  // protocol.cpp

constexpr std::uint32_t kDefaultTimeout = 60000;  // ms
constexpr int kRandomIdRange = 255;
constexpr std::int32_t kStateIdle = 0;
constexpr std::int32_t kStateOpening = 1;   // only the opening message is taken
constexpr std::int32_t kStateAnswered = 2;  // (Answer: accepted; the acknowledgement awaited)
constexpr std::uint32_t kOpeningId = 1;

std::uint32_t Now() { return Milliseconds(); }

}  // namespace

S3RE_METHOD(0x006042e0, lobby_protocol::PlayerProtocol::Reset);
S3RE_METHOD(0x00605970, lobby_protocol::PlayerProtocol::ReceiveBlock);
S3RE_METHOD(0x00605840, lobby_protocol::PlayerProtocol::TakeNextBlock);
S3RE_METHOD(0x00604420, lobby_protocol::PlayerProtocol::Open);
S3RE_METHOD(0x006045c0, lobby_protocol::PlayerProtocol::Answer);
S3RE_METHOD(0x00604e70, lobby_protocol::PlayerProtocol::SendAcknowledgements);
S3RE_METHOD(0x00604ff0, lobby_protocol::PlayerProtocol::SendQueuedMessages);
S3RE_METHOD(0x00604790, lobby_protocol::PlayerProtocol::Close);
S3RE_METHOD(0x00605e90, lobby_protocol::PlayerProtocol::ReceivedOpenConnection);
S3RE_METHOD(0x00606050, lobby_protocol::PlayerProtocol::ReceivedCloseConnection);
S3RE_FUNCTION(0x00608080, Lobby_MessagesHaveOnlyIds0And1);

// Resets a player's protocol state for a new connection: empties its message lists, restarts its timers, picks a new
// random id and the default timeout.
void lobby_protocol::PlayerProtocol::Reset() {
    PlayerProtocol* const p = this;
    p->sendQueue.Clear();
    p->sentBlocks.Clear();
    p->sends.Clear();
    for (lobby_protocol::IdVector* ids : {&p->acknowledgedAhead, &p->receivedAhead, &p->pending}) {
        ids->Clear();
    }
    p->nextReceived = 0;
    p->acknowledgedInOrder = 0;
    p->acknowledged = 0;
    p->closeRequested = 0;
    p->blocks.Clear();
    p->pendingBlocks = 0;
    p->lastSent = Now() - p->sendInterval;  // (the first block goes at once)
    p->idleStep = 0;
    p->timer = Now();
    p->record258 = {};
    p->lastBlockId = 0;
    p->state = 0;
    p->ackedSends = 0;
    p->maxSends = 0;
    p->ackedBytes = 0;
    p->sentBytes = 0;
    p->ackedBlocks = 0;
    p->accepted = 0;
    p->peerRandomId = 0;
    const auto random = static_cast<std::int32_t>(msvc6::Rand());
    p->timeout = kDefaultTimeout;
    p->randomId = static_cast<std::uint32_t>(random % kRandomIdRange + 1);
}

// Opens the connection to a player: resets the state and queues the "open connection" message with the player's random
// id.
void lobby_protocol::PlayerProtocol::Open() {
    PlayerProtocol* const p = this;
    Reset();
    p->accepted = 1;
    lobby::CLMOpenConnection message(p->randomId);
    p->sendQueue.Append(message);
    p->state = kStateOpening;
}

// Closes the connection to a player: queues the "close connection" message and moves to the matching closed state. Only
// an open connection, or one the peer closed, can be closed.
void lobby_protocol::PlayerProtocol::Close() {
    PlayerProtocol* const p = this;
    if (p->state != kStateOpen && p->state != kStateClosedByPeer) {
        return;
    }
    lobby::CLMCloseConnection message;
    p->sendQueue.Append(message);
    const std::int32_t state = p->state;
    if (state == kStateOpen) {
        p->state = kStateCloseMe;
    } else if (state == kStateClosedByPeer) {
        p->state = kStateClosed;
        p->closeRequested = 0;
    } else {
        Win32_ThrowAssertmentFailed(texts::kInvalidProtocolState, texts::kProtocolFile, kInvalidStateLine);
    }
}

// The peer opens the connection. While we are opening too, its value is taken when `flag` is set. Otherwise the same
// value again means nothing; another one is a new connection: the listener is told, the state reset and answered, and
// the received block is to be read again (CReparseError).
void lobby_protocol::PlayerProtocol::ReceivedOpenConnection(std::uint32_t value, bool accept) {
    PlayerProtocol* const p = this;
    if (p->state == kStateOpening) {
        if (!accept) {
            return;
        }
        p->state = kStateOpen;
        p->peerRandomId = value;
        return;
    }
    if (value == p->peerRandomId) {
        return;
    }
    p->connection->OnConnectionClosed(p->key, kConnectionNotifyArg2, kConnectionNotifyArg3);
    static_cast<lobby_protocol::PlayerProtocol*>(this)->Reset();
    Answer(true, value);
    throw new lobby::CReparseError(texts::kReceivedOpenConnection.c_str());
}

// The peer closed the connection: an open one waits for the idle check and tells the listener; one this side asked to
// close is finished.
void lobby_protocol::PlayerProtocol::ReceivedCloseConnection() {
    PlayerProtocol* const p = this;
    if (p->state != kStateOpen && p->state != kStateCloseMe) {
        protocol::CheckFailed(texts::kStateOpenOrCloseMe, kStateOpenCheckLine);
    }
    if (p->state == kStateOpen) {
        CheckIdle();
        p->state = kStateClosedByPeer;
        p->connection->OnConnectionClosed(p->key, 0, 0);
        return;
    }
    const std::int32_t state = p->state;
    if (state == kStateCloseMe) {
        p->closeRequested = 0;
        p->state = kStateClosed;
    }
}

// Answers a player's request to open a connection (probably): accepting queues the "open connection" message, refusing
// only records it.
void lobby_protocol::PlayerProtocol::Answer(bool accept, std::uint32_t value) {
    PlayerProtocol* const p = this;
    if (p->state != kStateIdle) {
        return;
    }
    Reset();
    p->accepted = accept ? 1 : 0;
    if (!accept) {
        p->state = kStateOpen;
        return;
    }
    p->peerRandomId = value;
    lobby::CLMOpenConnection message(p->randomId);
    p->sendQueue.Append(message);
    p->state = kStateAnswered;
}

// Sends the player a block acknowledging the ids received (probably) and naming the next id expected.
void lobby_protocol::PlayerProtocol::SendAcknowledgements() {
    PlayerProtocol* const p = this;
    framework::CLMMessageBlock block(p->key, 0);
    lobby::CLMAcknowledgeMessages acknowledge;
    lobby::CLMMinMissingAcknowledge minMissing(0);
    block.AppendMessageId(p->lastBlockId);
    if (!p->pending.empty()) {
        for (const std::uint32_t id : p->pending) {
            acknowledge.WriteDword(id);
        }
        block.AppendMessage(&acknowledge);
    }
    minMissing.WriteDword(p->acknowledgedInOrder + 1);
    block.AppendMessage(&minMissing);
    p->connection->Send(&block);
}

// Packs the queued messages into one numbered block, keeps the block until it is acknowledged (probably) and empties
// the queue.
void lobby_protocol::PlayerProtocol::SendQueuedMessages(std::uint32_t value) {
    PlayerProtocol* const p = this;
    framework::CLMMessageBlock block(p->key, 0);
    ++p->lastBlockId;
    block.AppendMessageId(p->lastBlockId);
    block.SetSent(value);
    for (framework::CLMGeneric& message : p->sendQueue) {
        block.AppendMessage(&message);
    }
    p->sendQueue.Clear();
    p->sentBlocks.Insert(p->lastBlockId, block);
    p->sends.Insert(p->lastBlockId, 0);
    p->sentBytes += block.GetSize();
}

// Takes a message block received from a player: answers whether the caller may handle it now; blocks that arrive ahead
// of their turn are kept in the player's dictionary.
bool lobby_protocol::PlayerProtocol::ReceiveBlock(s3re::game::framework::CLMMessageBlock* block, bool closing) {
    PlayerProtocol* const p = this;
    const std::uint32_t id = block->FirstMessageId();
    NoteReceived(Now());
    if (id == 0) {
        return true;
    }
    if (IsClosedOrIdle()) {
        return false;
    }
    if (closing) {
        p->closeRequested = 1;
        return true;
    }
    if (p->state == kStateOpening && id != kOpeningId) {
        return false;
    }
    if (p->pendingBlocks == 0) {
        return TakeInSequence(id);
    }
    if (TakeInSequence(id)) {
        p->blocks.Insert(id, *block);
        if (p->pendingBlocks <= id) {
            p->pendingBlocks = id;
        }
    }
    return false;
}

// Hands out the next held-back message block when it is the one in sequence (and forgets the held-back state when none
// is left).
bool lobby_protocol::PlayerProtocol::TakeNextBlock(s3re::game::framework::CLMMessageBlock* out) {
    PlayerProtocol* const p = this;
    bool taken = false;
    if (p->pendingBlocks == 0) {
        return taken;
    }
    // (without one: an empty block under the key 0)
    const auto first = p->blocks.begin();
    const bool none = first == p->blocks.end();
    if (p->nextReceived >= (none ? 0 : first->first)) {
        *out = none ? framework::CLMMessageBlock(nullptr, 0) : first->second;
        taken = true;
        p->blocks.Remove(out->FirstMessageId());
    }
    if (p->nextReceived >= p->pendingBlocks && p->blocks.empty()) {
        p->pendingBlocks = 0;
    }
    return taken;
}

// Whether every message of a list has the id 0 or 1 (probably: only connection messages).
bool Lobby_MessagesHaveOnlyIds0And1(lobby_protocol::MessageVector& messages) {
    for (framework::CLMGeneric& message : messages) {
        if (const std::uint8_t id = static_cast<std::uint8_t>(message.GetId()); id != 0 && id != 1) {
            return false;
        }
    }
    return true;
}

}  // namespace s3re::game
