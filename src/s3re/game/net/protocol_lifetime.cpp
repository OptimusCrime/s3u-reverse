// The lobby protocol's objects coming and going (Dirk\protocol.cpp).

#include "game/framework/win32_exceptions.h"
#include "game/net/protocol_lifetime.h"
#include "game/net/protocol_messages.h"
#include "game/framework/virtuals.h"
#include "game/framework/thread_layout.h"
#include "game/net/protocol_layout.h"
#include "game/call.h"
#include "game/strings.h"
#include "game/framework/framework_layout.h"
#include "game/global_access.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/net/protocol.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "system/clock.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <string>
#include <vector>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

using lobby_protocol::PlayerProtocol;

using lobby_protocol::PlayerIndex;

constexpr std::int32_t kPlayerContainedLine = 2135;
constexpr std::int32_t kIdleCheckLine = 1536;
constexpr std::uint32_t kMaxBlockSize = 0xFFFF;  // USHRT_MAX
constexpr std::int32_t kBlockSizeCheckLine = 265;

constexpr std::uint32_t kDefaultTimeout = 60000;  // ms
constexpr std::int32_t kOpenCheckLine = 1589;     // protocol.cpp
constexpr std::int32_t kAnswerCheckLine = 1602;

std::uint32_t Now() { return Milliseconds(); }

// The current time.
std::uint32_t StampTwice() {
    Now();
    return Now();
}

// A player's connection, made on first use.
void EnsureProtocol(PlayerIndex* self, lobby::CLMMessageHandler* a, lobby::SocketAddress* b, std::uint32_t c,
                    std::int32_t /*checkLine*/) {
    if (self->protocol != nullptr) {
        return;
    }
    self->protocol = new PlayerProtocol(a, b, self->key, c);
}

}  // namespace

lobby_protocol::ProtocolRecord::ProtocolRecord() { Lobby_ResetRecord_603ef0(this); }

lobby_protocol::PlayerProtocol::PlayerProtocol(lobby::CLMMessageHandler* connection_,
                                               lobby::SocketAddress* localAddress_, lobby::SocketAddress* key_,
                                               std::uint32_t arg250)
    : nextReceived(0),
      acknowledgedInOrder(0),
      acknowledged(0),
      closeRequested(0),
      pendingBlocks(0),
      sinceStamp{StampTwice()},
      unk24c(0),
      stamp250(arg250),
      timer(StampTwice()) {
    connection = connection_;
    unk274 = 0;
    state = 0;
    localAddress = localAddress_;
    key = key_;
    ackedSends = 0;
    ackedBlocks = 0;
    maxSends = 0;
    ackedBytes = 0;
    sentBytes = 0;
    unk29c = 0;
    unk2a4 = 0;
    timeout = kDefaultTimeout;
    for (std::uint32_t& field : record258.unk00) {
        field = 0;
    }
    record258.maxReceivedAhead = 0;
}

// Destroys a lobby player's protocol state (its queues and lists).
lobby_protocol::PlayerProtocol::~PlayerProtocol() noexcept(false) {
    sendQueue.Clear();
    sentBlocks.Clear();
    sends.Clear();
    for (lobby_protocol::IdVector* ids : {&acknowledgedAhead, &receivedAhead, &pending}) {
        ids->Clear();
    }
}

// Opens the connection to a lobby player, creating the player's protocol state on first use.
void Lobby_CPlayerIndex_Open(PlayerIndex* entry, lobby::CLMMessageHandler* a, lobby::SocketAddress* b,
                             std::uint32_t c) {
    EnsureProtocol(entry, a, b, c, kOpenCheckLine);
    entry->protocol->Open();
}

// Answers a lobby player's connection request (accept or refuse), creating the player's protocol state on first use.
void Lobby_CPlayerIndex_Answer(PlayerIndex* entry, lobby::CLMMessageHandler* a, lobby::SocketAddress* b,
                               std::uint32_t c, std::uint32_t accept, std::uint32_t value) {
    EnsureProtocol(entry, a, b, c, kAnswerCheckLine);
    entry->protocol->Answer(accept, value);
}

lobby_protocol::LobbyProtocol::LobbyProtocol(lobby::CLMMessageHandler* handler, lobby::SocketAddress* local,
                                             std::uint32_t c)
    : listener(handler), localAddress(local), unk44(c) {
    // each table with the total that follows it
    std::uint32_t* const bytes = bytesById;
    std::uint32_t* const counts = countById;
    for (std::size_t i = 0; i < lobby_protocol::kMessageIds + 1; ++i) {
        bytes[i] = 0;
        counts[i] = 0;
    }
}

// Destroys the lobby protocol object and every player's entry.
lobby_protocol::LobbyProtocol::~LobbyProtocol() noexcept(false) { players.Clear(); }

// The size of a lobby message block's data, checked to fit the 16-bit size field of the protocol.
std::uint32_t framework::CLMMessageBlock::GetSize() {
    if (block.Size() > kMaxBlockSize) {
        protocol::CheckFailed(texts::kDataLengthAtMostUshrtMax, kBlockSizeCheckLine);
    }
    return block.Size();
}

// Changes the connection timeout of a lobby player (probably), checking that the player is known.
void lobby_protocol::LobbyProtocol::AdjustPlayerTimeout(s3re::game::lobby::SocketAddress* key, std::uint32_t timeout) {
    if ((HasPlayer(key) & 0xFF) == 0) {
        protocol::CheckFailed(texts::kIsPlayerContained, kPlayerContainedLine);
    }
    auto* player = GetPlayer(key);
    player->AdjustConnectionTimeout(timeout);
}

// Applies the message ids of a lobby message to a player's protocol state (probably the acknowledgements it carries).
void lobby_protocol::LobbyProtocol::AcknowledgeMessageIds(s3re::game::lobby::SocketAddress* key,
                                                          s3re::game::framework::CLMGeneric* message) {
    const lobby_protocol::IdVector ids = message->ReadDwordList();
    for (std::uint32_t i = 0; i < ids.size(); ++i) {
        GetPlayer(key)->ReceivedAcknowledge(ids[i]);
    }
}

// Asserts that a lobby player's connection is idle (throws the lobby's sync error otherwise).
void lobby_protocol::PlayerProtocol::CheckIdle() {
    const std::uint32_t idle = IsIdle_606550();
    if ((idle & 0xFF) == 0) {
        protocol::CheckFailedThrowing(&Lobby_ThrowSyncError, texts::kFalse, kIdleCheckLine);
    }
}

S3RE_METHOD(0x00603f20, lobby_protocol::PlayerProtocol::PlayerProtocol);
S3RE_FUNCTION(0x00606970, Lobby_CPlayerIndex_Open);
S3RE_FUNCTION(0x00606a10, Lobby_CPlayerIndex_Answer);
S3RE_METHOD(0x00606ef0, lobby_protocol::LobbyProtocol::~LobbyProtocol);
S3RE_METHOD(0x00604120, lobby_protocol::PlayerProtocol::~PlayerProtocol);
S3RE_METHOD(0x006091c0, lobby_protocol::LobbyProtocol::AdjustPlayerTimeout);
S3RE_METHOD(0x00609420, lobby_protocol::LobbyProtocol::AcknowledgeMessageIds);
S3RE_METHOD(0x00606310, lobby_protocol::PlayerProtocol::CheckIdle);
S3RE_METHOD(0x00601550, framework::CLMMessageBlock::GetSize);

}  // namespace s3re::game
