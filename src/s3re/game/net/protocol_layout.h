#pragma once
// The lobby protocol's objects (Dirk\protocol.cpp): LobbyProtocol, which holds every player's connection, and
// PlayerProtocol, one player's connection.

#include "containers/dictionary.h"
#include "containers/vector.h"
#include "game/framework/framework_layout.h"
#include "game/net/message_handler.h"

#include <cstddef>
#include <cstdint>
#include <memory>

namespace s3re::game::lobby_protocol {

using MessageVector = containers::Vector<framework::CLMGeneric>;
using IdVector = containers::SortedVector<unsigned>;
// Message blocks under their first message id.
using MessageBlocks = containers::Dictionary<std::uint32_t, framework::CLMMessageBlock>;

// A record both protocol classes hold. What it is for is not known, except for the last field of a PlayerProtocol's.
struct ProtocolRecord {
    std::uint32_t unk00[6] = {};
    std::uint32_t maxReceivedAhead = 0;  // CPlayerProtocol: the most ids received ahead of sequence
};
static_assert(sizeof(ProtocolRecord) == 0x1c);

// One player's connection.
struct PlayerProtocol {
    PlayerProtocol(lobby::CLMMessageHandler* connection, lobby::SocketAddress* localAddress, lobby::SocketAddress* key,
                   std::uint32_t interval);  // 0x603f20
    PlayerProtocol(const PlayerProtocol& other);
    PlayerProtocol& operator=(const PlayerProtocol&) = delete;
    virtual ~PlayerProtocol() noexcept(false);  // 0x604120
    MessageVector sendQueue;
    MessageBlocks sentBlocks;                                   // sent, not acknowledged
    containers::Dictionary<std::uint32_t, std::int32_t> sends;  // how often each block was sent
    IdVector acknowledgedAhead;                                 // ids acknowledged ahead of the next one
    IdVector receivedAhead;                                     // ids received ahead of sequence
    IdVector pending;                                           // the ids waiting for an acknowledgement
    std::uint32_t nextReceived;                                 // the last id received in sequence
    std::uint32_t acknowledgedInOrder;                          // the last id of ours acknowledged in sequence
    std::uint32_t acknowledged;
    std::uint8_t closeRequested;  // set by ReceiveBlock's flag
    std::uint8_t unknown1a1[3];
    MessageBlocks blocks;         // received ahead of their turn, held back
    std::uint32_t pendingBlocks;  // the highest id of a block held back
    std::uint32_t lastSent;       // ms
    std::uint32_t idleStep;
    std::uint32_t sendInterval;
    std::uint32_t timer;
    ProtocolRecord record258;
    std::uint32_t lastBlockId;
    std::int32_t state;                  // 0 idle .. 8 (the list: protocol_player_state.cpp, re/structs.md)
    lobby::SocketAddress* localAddress;  // the session's own address (not read)
    // the player's address (its key), the receiver of the blocks it builds
    lobby::SocketAddress* key;
    lobby::CLMMessageHandler* connection;  // the object blocks are sent through
    std::uint32_t ackedSends;              // the sends of the acknowledged blocks
    std::uint32_t ackedBlocks;             // the blocks acknowledged
    std::int32_t maxSends;                 // the most sends of one block
    std::uint32_t ackedBytes;              // bytes sent of the acknowledged blocks (resends included)
    std::uint32_t sentBytes;               // the size of every block sent
    std::uint8_t accepted;
    std::uint8_t unknown29d[3];
    std::uint32_t randomId;  // rand() % 255 + 1
    std::uint32_t peerRandomId;
    std::uint32_t timeout;

    void AcknowledgeUpTo(std::uint32_t value);
    void AdjustConnectionTimeout(std::uint32_t value);
    void Answer(bool accept, std::uint32_t value);
    void CheckIdle();
    void Close();
    std::uint32_t CloseKind();
    std::uint32_t GetState();
    void HoldBackMessagesFrom(framework::CLMMessageBlock* block, std::uint32_t index);
    bool IsClosedOrIdle();
    bool NeedNotHoldBack();
    void Open();
    bool ReceiveBlock(framework::CLMMessageBlock* block, bool closing);
    void ReceivedAcknowledge(std::uint32_t msgid);
    void ReceivedCloseConnection();
    void ReceivedOpenConnection(std::uint32_t value, bool accept);
    void Reset();
    void Send(const framework::CLMGeneric* message);
    void SendAcknowledgements();
    void SendQueuedMessages(std::uint32_t value);
    void SetClosed();
    void NoteReceived(std::uint32_t value);
    bool TakeInSequence(std::uint32_t msgid);
    bool TakeNextBlock(framework::CLMMessageBlock* out);
    void Update(std::uint32_t now);
};

// An entry of LobbyProtocol's players.
struct PlayerIndex {
    explicit PlayerIndex(lobby::SocketAddress* key = nullptr);  // 0x6065f0
    PlayerIndex(const PlayerIndex& other);                      // 0x606630 (clones the protocol)
    PlayerIndex& operator=(const PlayerIndex& other);           // 0x606ae0 (clones it, too)
    virtual ~PlayerIndex() noexcept(false);                     // 0x606950
    lobby::SocketAddress* key;  // +4 the player's address (a sender of the UDP session); the order is by pointer
    std::unique_ptr<PlayerProtocol> protocol;  // the player's connection

    bool operator==(const PlayerIndex& other) const { return key == other.key; }
    void Open(lobby::CLMMessageHandler* connection, lobby::SocketAddress* localAddress, std::uint32_t interval);
    void Answer(lobby::CLMMessageHandler* connection, lobby::SocketAddress* localAddress, std::uint32_t interval,
                bool accept, std::uint32_t value);
};

using PlayerIndexVector = containers::Vector<PlayerIndex>;

constexpr std::size_t kMessageIds = 256;

// The protocol with all its players.
struct LobbyProtocol : framework::CObject {
    LobbyProtocol(lobby::CLMMessageHandler* handler, lobby::SocketAddress* local, std::uint32_t c);  // 0x606e00
    LobbyProtocol(const LobbyProtocol&) = delete;
    ~LobbyProtocol() noexcept(false) override;  // 0x606ef0

    ProtocolRecord record;
    PlayerIndexVector players;             // in the order they came
    lobby::CLMMessageHandler* listener;    // the message handler (Lobby::CLMMessageHandler)
    lobby::SocketAddress* localAddress;    // the session's own address, passed on to each player's protocol
    std::uint32_t sendInterval;            // passed on likewise
    std::uint32_t bytesSent;               // all bytes sent
    std::uint32_t bytesById[kMessageIds];  // per message id
    std::uint32_t directBytes;             // the bytes sent directly (as blocks)
    std::uint32_t countById[kMessageIds];  // messages per id
    std::uint32_t directCount;             // the blocks sent directly

    void AcknowledgeMessageIds(lobby::SocketAddress* key, framework::CLMGeneric* message);
    void AdjustPlayerTimeout(lobby::SocketAddress* key, std::uint32_t timeout);
    void AnswerPlayer(lobby::SocketAddress* key);
    void FilterReceivedBlock(lobby::SocketAddress* key, framework::CLMMessageBlock* msg, MessageVector* messages);
    PlayerProtocol* GetPlayer(lobby::SocketAddress* key);
    std::uint32_t GetPlayerCount();
    lobby::SocketAddress* GetPlayerKeyAt(std::uint32_t index);
    void HandleBlockMessages(lobby::SocketAddress* key, framework::CLMMessageBlock* msg, MessageVector* messages,
                             bool haveMessages, bool updatePlayer, std::uint32_t* index, bool deliver);
    bool HasPlayer(lobby::SocketAddress* key);
    void OnCloseConnection(lobby::SocketAddress* key, const framework::CLMGeneric* unused);
    void OnMinMissingAcknowledge(lobby::SocketAddress* key, framework::CLMGeneric* message);
    void OnOpenConnection(lobby::SocketAddress* key, framework::CLMGeneric* message, bool accept);
    void OpenPlayer(lobby::SocketAddress* key);
    void ReceiveData(lobby::SocketAddress* key, const void* data, std::uint32_t size);
    void SendProtocolMessage(lobby::SocketAddress* key, framework::CLMGeneric* message, std::uint32_t direct);
    void UpdatePlayers();
    void ClosePlayer(lobby::SocketAddress* key);
    void CheckPlayerIdle(lobby::SocketAddress* key);
};

}  // namespace s3re::game::lobby_protocol

#include "msvc6/virtual_class.h"
