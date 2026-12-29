#pragma once
// The lobby protocol's objects (Dirk\protocol.cpp): Lobby::CLobbyProtocol,
// which holds every player's connection, and Lobby::priv::CPlayerProtocol,
// one player's connection. Constructors: protocol_lifetime.cpp.

#include "game/framework/framework_layout.h"
#include "game/net/message_handler.h"
#include "watcom/skip_list.h"
#include "game/net/skip_list_pair.h"
#include "watcom/skip_list_nodes.h"
#include "watcom/value_skip_list.h"
#include "watcom/value_vector.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::lobby_protocol {

using MessageVector = watcom::WCValOrderedVector<framework::CLMGeneric>;
using IdVector = watcom::WCValSortedVector<unsigned>;
using CountDict = watcom::WCValSkipListDict<unsigned, int>;
static_assert(sizeof(void*) != 4 || sizeof(CountDict) == 0x80);
using MessageBlockDict = watcom::WCValSkipListDict<unsigned, framework::CLMMessageBlock>;
static_assert(sizeof(void*) != 4 || sizeof(MessageBlockDict) == 0xa0);
using BlockIterator = watcom::WCValSkipListDictIter<unsigned, framework::CLMMessageBlock>;

// A MessageBlockDict as the plain struct, for its hooked copy constructor and
// destructor (watcom/skiplist_nodes2.cpp, skiplist_dicts.cpp).
struct BlockDict : watcom::SkipListDict<msvc6::ObjectBytes<framework::CLMMessageBlock>> {};
static_assert(sizeof(void*) != 4 || sizeof(BlockDict) == 0xa0);

// Its elements: a message block under its first message id.
using MessageBlockPair = MessageBlockDict::Pair;
static_assert(sizeof(void*) != 4 || sizeof(MessageBlockPair) == 0x28);

using net::PairOf;

// A time or a time span in ms, with members of its own (0x609900,
// 0x604410, 0x609910, 0x609c30; protocol_players.cpp).
struct TimeStamp {
    std::uint32_t ms;
};

// A record both protocol classes hold, emptied by Lobby_ResetRecord_603ef0
// (protocol_messages.cpp). What it is for is not known, except for the last
// field of a CPlayerProtocol's.
struct ProtocolRecord {
    ProtocolRecord();                                 // 0x603ef0
    ProtocolRecord(const ProtocolRecord&) = default;

    std::uint32_t unk00[6];          // +0x00 (the reset leaves +0x08..+0x10 alone)
    std::uint32_t maxReceivedAhead;  // +0x18 CPlayerProtocol: the most ids received ahead of sequence
};
static_assert(sizeof(ProtocolRecord) == 0x1c);

// Lobby::priv::CPlayerProtocol (0x2ac bytes).
// A real C++ virtual class (docs/virtual_classes_plan.md).
struct PlayerProtocol {
    PlayerProtocol(lobby::CLMMessageHandler* connection, lobby::SocketAddress* localAddress, lobby::SocketAddress* key,
                   std::uint32_t arg250);                      // 0x603f20
    PlayerProtocol(const PlayerProtocol& other);               // (inlined in CPlayerIndex's copies)
    PlayerProtocol& operator=(const PlayerProtocol&) = delete;
    virtual ~PlayerProtocol() noexcept(false);                 // slot 0 (0x603f00); 0x604120
    S3RE_GAME_HEAP_OPERATORS
    // (the vptr)                        // +0x000
    MessageVector sendQueue;             // +0x004 (length at +0x18)
    MessageBlockDict sentBlocks;         // +0x020 sent, not acknowledged
    CountDict sends;                     // +0x0c0 how often each block was sent
    IdVector acknowledgedAhead;          // +0x140 ids acknowledged ahead of +0x198
    IdVector receivedAhead;              // +0x15c ids received ahead of sequence
    IdVector pending;                    // +0x178 the ids waiting for an acknowledgement (length +0x18c)
    std::uint32_t nextReceived;          // +0x194 the last id received in sequence
    std::uint32_t acknowledgedInOrder;   // +0x198 the last id of ours acknowledged in sequence
    std::uint32_t acknowledged;          // +0x19c
    std::uint8_t closeRequested;         // +0x1a0 set by ReceiveBlock's flag
    std::uint8_t unknown1a1[3];          // +0x1a1
    MessageBlockDict blocks;             // +0x1a4 received ahead of their turn, held back
    std::uint32_t pendingBlocks;         // +0x244 the highest id of a block held back
    TimeStamp sinceStamp;                // +0x248
    std::uint32_t unk24c;                // +0x24c
    std::uint32_t stamp250;              // +0x250
    std::uint32_t timer;                 // +0x254
    ProtocolRecord record258;            // +0x258
    std::uint32_t unk274;                // +0x274
    std::int32_t state;                  // +0x278 0 idle .. 8 (the list: protocol_player_state.cpp, re/structs.md)
    lobby::SocketAddress* localAddress;  // +0x27c the session's own address (CLobbyProtocol +0x40; not read)
    lobby::SocketAddress* key;           // +0x280 the player's address (its key), the receiver of the blocks it builds
    lobby::CLMMessageHandler* connection;            // +0x284 the object blocks are sent through (slot 0)
    std::uint32_t ackedSends;            // +0x288 the sends of the acknowledged blocks
    std::uint32_t ackedBlocks;           // +0x28c the blocks acknowledged
    std::int32_t maxSends;               // +0x290 the most sends of one block
    std::uint32_t ackedBytes;            // +0x294 bytes sent of the acknowledged blocks (resends included)
    std::uint32_t sentBytes;             // +0x298 the size of every block sent
    std::uint8_t unk29c;                 // +0x29c
    std::uint8_t unknown29d[3];          // +0x29d
    std::uint32_t randomId;              // +0x2a0 rand() % 255 + 1
    std::uint32_t unk2a4;                // +0x2a4
    std::uint32_t timeout;               // +0x2a8

    // <generated methods: python tools/class_methods.py gen>
    void AcknowledgeUpTo(std::uint32_t value);
    void AdjustConnectionTimeout(std::uint32_t value);
    void Answer(std::uint32_t accept, std::uint32_t value);
    void CheckIdle();
    std::uint32_t Close();
    std::uint32_t CloseKind();
    void Destroy();
    std::uint32_t GetState();
    void HoldBackMessagesFrom(s3re::game::framework::CLMMessageBlock* block, std::uint32_t index);
    std::uint32_t IsClosedOrIdle();
    std::uint32_t IsIdle_606550();
    void Open();
    std::uint32_t ReceiveBlock(s3re::game::framework::CLMMessageBlock* block, std::uint32_t flag);
    void ReceivedAcknowledge(std::uint32_t msgid);
    void ReceivedCloseConnection();
    void ReceivedOpenConnection(std::uint32_t value, std::uint32_t flag);
    void Reset();
    s3re::game::lobby_protocol::PlayerProtocol* ScalarDeletingDestructor(std::uint32_t flags);
    std::uint32_t Send(const s3re::game::framework::CLMGeneric* message);
    void SendAcknowledgements();
    void SendQueuedMessages(std::uint32_t value);
    void SetClosed();
    void SetTimer_6062f0(std::uint32_t value);
    std::uint32_t TakeInSequence(std::uint32_t msgid);
    std::uint32_t TakeNextBlock(s3re::game::framework::CLMMessageBlock* out);
    void Update(std::uint32_t now);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, sendQueue) == 0x4);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, sentBlocks) == 0x20);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, sends) == 0xc0);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, receivedAhead) == 0x15c);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, record258) == 0x258);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, ackedBytes) == 0x294);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, acknowledgedAhead) == 0x140);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, pending) == 0x178);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, key) == 0x280);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, nextReceived) == 0x194);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, closeRequested) == 0x1a0);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, blocks) == 0x1a4);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, blocks) == 0x1a4);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, pendingBlocks) == 0x244);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, pendingBlocks) == 0x244);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, timer) == 0x254);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, timeout) == 0x2a8);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, state) == 0x278);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, ackedSends) == 0x288);
static_assert(sizeof(void*) != 4 || offsetof(PlayerProtocol, randomId) == 0x2a0);
static_assert(sizeof(void*) != 4 || sizeof(PlayerProtocol) == 0x2ac);

// Lobby::priv::CPlayerIndex (12 bytes): an entry of CLobbyProtocol's players.
struct PlayerIndex {
    explicit PlayerIndex(lobby::SocketAddress* key);     // 0x6065f0
    PlayerIndex(const PlayerIndex& other);               // 0x606630 (clones the protocol)
    PlayerIndex& operator=(const PlayerIndex&) = delete;  // Assign 0x606ae0
    virtual ~PlayerIndex() noexcept(false);              // slot 0 (0x606610); 0x606950
    S3RE_GAME_HEAP_OPERATORS
    // (the vptr)            // +0
    lobby::SocketAddress* key;  // +4 the player's address (a sender of the UDP session); the order is by pointer
    PlayerProtocol* protocol;  // +8 the player's CPlayerProtocol (owned)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::lobby_protocol::PlayerIndex* Assign(const s3re::game::lobby_protocol::PlayerIndex* otherPtr);
    s3re::game::lobby_protocol::PlayerIndex* Construct(s3re::game::lobby::SocketAddress* key);
    s3re::game::lobby_protocol::PlayerIndex* Copy(const s3re::game::lobby_protocol::PlayerIndex* otherPtr);
    void Destroy();
    s3re::game::lobby_protocol::PlayerIndex* ScalarDeletingDestructor(std::uint32_t flags);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(PlayerIndex) == 12);

using PlayerIndexVector = watcom::WCValOrderedVector<PlayerIndex>;

constexpr std::size_t kMessageIds = 256;

// Lobby::CLobbyProtocol (0x854 bytes). RTTI base: Win32::CObject
// (re/classes.json; the constructor 0x606e00 calls CObject's 0x610320
// first).
struct LobbyProtocol : framework::CObject {
    LobbyProtocol(lobby::CLMMessageHandler* handler, lobby::SocketAddress* local, std::uint32_t c);  // 0x606e00
    LobbyProtocol(const LobbyProtocol&) = delete;
    virtual ~LobbyProtocol() noexcept(false);  // 0x606ef0; slot 0: 0x606ed0

    // vptr                                   +0x000 (CObject's; vtable 0x65d5f4)
    ProtocolRecord record;                 // +0x004
    PlayerIndexVector players;             // +0x020 in the order they came
    lobby::CLMMessageHandler* listener;                // +0x03c the message handler (Lobby::CLMMessageHandler)
    lobby::SocketAddress* localAddress;    // +0x040 the session's own address, passed on to each player's protocol
    std::uint32_t unk44;                   // +0x044 passed on likewise
    std::uint32_t bytesSent;               // +0x048 all bytes sent
    std::uint32_t bytesById[kMessageIds];  // +0x04c per message id
    std::uint32_t directBytes;             // +0x44c the bytes sent directly (as blocks)
    std::uint32_t countById[kMessageIds];  // +0x450 messages per id
    std::uint32_t directCount;             // +0x850 the blocks sent directly

    // <generated methods: python tools/class_methods.py gen>
    void AcknowledgeMessageIds(s3re::game::lobby::SocketAddress* key, s3re::game::framework::CLMGeneric* message);
    void AdjustPlayerTimeout(s3re::game::lobby::SocketAddress* key, std::uint32_t timeout);
    void AnswerPlayer(s3re::game::lobby::SocketAddress* key);
    void Destroy();
    void FilterReceivedBlock(s3re::game::lobby::SocketAddress* key, s3re::game::framework::CLMMessageBlock* msg, s3re::game::lobby_protocol::MessageVector* messages);
    s3re::game::lobby_protocol::PlayerProtocol* GetPlayer(s3re::game::lobby::SocketAddress* key);
    std::uint32_t GetPlayerCount();
    s3re::game::lobby::SocketAddress* GetPlayerKeyAt(std::uint32_t index);
    void HandleBlockMessages(s3re::game::lobby::SocketAddress* key, s3re::game::framework::CLMMessageBlock* msg, s3re::game::lobby_protocol::MessageVector* messages, std::uint32_t haveMessages, std::uint32_t updatePlayer, std::uint32_t* index, std::uint32_t deliver);
    std::uint32_t HasPlayer(s3re::game::lobby::SocketAddress* key);
    void OnCloseConnection(s3re::game::lobby::SocketAddress* key, const s3re::game::framework::CLMGeneric* unused);
    void OnMinMissingAcknowledge(s3re::game::lobby::SocketAddress* key, s3re::game::framework::CLMGeneric* message);
    void OnOpenConnection(s3re::game::lobby::SocketAddress* key, s3re::game::framework::CLMGeneric* message, std::uint32_t accept);
    void OpenPlayer(s3re::game::lobby::SocketAddress* key);
    void ReceiveData(s3re::game::lobby::SocketAddress* key, const void* data, std::uint32_t size);
    s3re::game::lobby_protocol::LobbyProtocol* ScalarDeletingDestructor(std::uint32_t flags);
    std::uint32_t SendProtocolMessage(s3re::game::lobby::SocketAddress* key, s3re::game::framework::CLMGeneric* message, std::uint32_t direct);
    void UpdatePlayers();
    void Update_608ea0(s3re::game::lobby::SocketAddress* key);
    void Update_608ec0(s3re::game::lobby::SocketAddress* key);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(LobbyProtocol, players) == 0x20);
static_assert(sizeof(void*) != 4 || offsetof(LobbyProtocol, listener) == 0x3c);
static_assert(sizeof(void*) != 4 || offsetof(LobbyProtocol, bytesById) == 0x4c);
static_assert(sizeof(void*) != 4 || offsetof(LobbyProtocol, countById) == 0x450);
static_assert(sizeof(void*) != 4 || sizeof(LobbyProtocol) == 0x854);

}  // namespace s3re::game::lobby_protocol

#include "game/net/player_protocol_methods.h"
#include "game/net/lobby_protocol_methods.h"
#include "game/net/player_index_methods.h"
#include "msvc6/virtual_class.h"
