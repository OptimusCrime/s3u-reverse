// The lobby's protocol over UDP: numbered blocks of messages, acknowledged, sent again when they get lost, and taken
// in their order. Two sides in one process, the datagrams between them in the test's hands.

#include "game/net/lobby_errors_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/message_handler.h"
#include "game/net/protocol_layout.h"
#include "game/net/socket_address.h"
#include "game/tables.h"
#include "system/clock.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace s3re::game {
namespace {

using framework::CLMGeneric;
using framework::CLMMessageBlock;
using lobby_protocol::LobbyProtocol;
using lobby_protocol::PlayerProtocol;

using Bytes = std::vector<std::uint8_t>;
using Ids = std::vector<std::uint32_t>;

// The states of a connection (protocol_player_state.cpp).
constexpr std::int32_t kIdle = 0;
constexpr std::int32_t kOpening = 1;
constexpr std::int32_t kAnswered = 2;
constexpr std::int32_t kOpen = 3;
constexpr std::int32_t kClosedByPeer = 4;
constexpr std::int32_t kCloseMe = 5;
constexpr std::int32_t kClosed = 6;
constexpr std::int32_t kTimedOut = 7;
constexpr std::int32_t kSetClosed = 8;

constexpr std::uint32_t kTestMessage = 100;  // an id the protocol passes on
constexpr std::uint32_t kDefaultTimeout = 60000;
constexpr std::uint32_t kLongestStep = 120000;  // longer than every idle step and the timeout

constexpr std::uint32_t kAcknowledgeDelay = 1500;  // an acknowledgement alone waits this long (after the first step)

// Update sends nothing when the clock has moved on since its argument was read (then the next one does): the tests'
// clock is this much ahead of it.
constexpr std::uint32_t kAhead = 50;

// The original's times (re/globals.csv, 0x65d47c and 0x65d498); the program reads them from the game's files.
constexpr std::int32_t kIdleSteps[] = {750, 2000, 5000, 15000, 30000, 60000, 0};
constexpr std::int32_t kDelays[] = {750, 1500, 3000, 5000, 5000, 5000, 5000};

void FillTables() {
    std::memcpy(g_protocolIdleSteps_storage + kConstantMargin, kIdleSteps, sizeof(kIdleSteps));
    std::memcpy(g_messageResendDelays_storage + kConstantMargin, kDelays, sizeof(kDelays));
}

Bytes BytesOf(const CLMMessageBlock& block) { return block.block.bytes; }

Ids ListOf(const lobby_protocol::IdVector& ids) { return {ids.begin(), ids.end()}; }

// The blocks sent and not acknowledged yet, and how often each went out.
std::uint32_t Unacknowledged(const PlayerProtocol* player) {
    EXPECT_EQ(player->sentBlocks.size(), player->sends.size());
    return player->sentBlocks.size();
}
template <typename Value>
Value& Existing(Value* value) {
    if (value == nullptr) {
        throw std::out_of_range("no such block");
    }
    return *value;
}
CLMMessageBlock& SentBlock(PlayerProtocol* player, std::uint32_t id) { return Existing(player->sentBlocks.Find(id)); }
std::int32_t& Sends(PlayerProtocol* player, std::uint32_t id) { return Existing(player->sends.Find(id)); }
std::uint32_t HeldBack(const PlayerProtocol* player) { return player->blocks.size(); }

// What a player of the protocol gets and sends.
struct Listener : lobby::CLMMessageHandler {
    void Send(const CLMMessageBlock* block) override { sent.push_back(BytesOf(*block)); }
    void Dispatch(CLMMessageBlock* /*block*/, CLMGeneric* message) override {
        EXPECT_EQ(kTestMessage, message->GetId() & 0xff);
        received.push_back(message->FirstDword());
    }
    void OnConnectionClosed(lobby::SocketAddress* /*player*/, bool lost, std::uint32_t kind) override {
        closed.emplace_back(lost, kind);
    }
    void AdjustTimeout(lobby::SocketAddress* /*player*/, std::uint32_t value) override { timeouts.push_back(value); }

    std::vector<Bytes> sent;
    Ids received;
    std::vector<std::pair<std::uint32_t, std::uint32_t>> closed;
    Ids timeouts;
};

using Closings = std::vector<std::pair<std::uint32_t, std::uint32_t>>;

CLMGeneric TestMessage(std::uint32_t value) {
    CLMGeneric message(kTestMessage);
    message.WriteDword(value);
    return message;
}

// One side: its protocol, and the other side's address as it knows it.
struct Side {
    explicit Side(std::uint32_t address) : own(address, 3000), protocol(&listener, &own, 0) {}

    void Queue(lobby::SocketAddress* to, std::uint32_t value) {
        CLMGeneric message = TestMessage(value);
        protocol.SendProtocolMessage(to, &message, 0);
    }

    lobby::SocketAddress own;
    Listener listener;
    LobbyProtocol protocol;
};

class Protocol : public testing::Test {
protected:
    ~Protocol() noexcept override {}  // (the players' own destructors may throw)

    Protocol() { FillTables(); }

    PlayerProtocol* FromA() { return a.protocol.GetPlayer(&b.own); }
    PlayerProtocol* FromB() { return b.protocol.GetPlayer(&a.own); }

    // A player's step after this many milliseconds (its times are put back by them instead of waiting).
    static void Tick(PlayerProtocol* player, std::uint32_t passed) {
        player->lastSent -= passed;
        player->timer -= passed;
        player->Update(Milliseconds() + kAhead);
    }
    void TickA(std::uint32_t passed = 0) { Tick(FromA(), passed); }
    void TickB(std::uint32_t passed = 0) { Tick(FromB(), passed); }

    static std::vector<Bytes> Take(Side& from) { return std::exchange(from.listener.sent, {}); }
    void GiveB(const Bytes& datagram) {
        b.protocol.ReceiveData(&a.own, datagram.data(), static_cast<std::uint32_t>(datagram.size()));
    }
    void GiveA(const Bytes& datagram) {
        a.protocol.ReceiveData(&b.own, datagram.data(), static_cast<std::uint32_t>(datagram.size()));
    }
    void AToB() {
        for (const Bytes& datagram : Take(a)) {
            GiveB(datagram);
        }
    }
    void BToA() {
        for (const Bytes& datagram : Take(b)) {
            GiveA(datagram);
        }
    }

    // A opens, B answers, A acknowledges the answer: both are open.
    void Connect() {
        a.protocol.OpenPlayer(&b.own);
        TickA();
        AToB();
        TickB();
        BToA();
        TickA(kAcknowledgeDelay);
        AToB();
        ASSERT_EQ(kOpen, FromA()->state);
        ASSERT_EQ(kOpen, FromB()->state);
    }

    // A block of A's with one message, as it goes over the line (and kept by A until it is acknowledged).
    Bytes BlockOfA(std::uint32_t value) {
        a.Queue(&b.own, value);
        FromA()->SendQueuedMessages(Milliseconds());
        return BytesOf(SentBlock(FromA(), FromA()->lastBlockId));
    }

    Side a{0x7f000001};
    Side b{0x7f000002};
};

// --- one player's numbers

class ProtocolNumbers : public Protocol {
protected:
    ~ProtocolNumbers() noexcept override {}

    PlayerProtocol player{&a.listener, &a.own, &b.own, 0};
};

TEST(MemoryBlock, GrowsByteByByteAtItsEnd) {
    framework::CMemoryBlock block;
    EXPECT_EQ(0u, block.Size());
    block.AppendBytes("abc", 3);
    *block.At(3) = 'd';  // just behind the end
    *block.At(0) = 'A';
    EXPECT_EQ(4u, block.Size());

    framework::CMemoryBlock copy = block;
    EXPECT_TRUE(copy == block);
    copy.Append(block);
    copy.Append(framework::CMemoryBlock());
    EXPECT_FALSE(copy == block);
    EXPECT_EQ("AbcdAbcd", std::string(copy.bytes.begin(), copy.bytes.end()));
}

TEST_F(ProtocolNumbers, TakenInSequence) {
    EXPECT_TRUE(player.TakeInSequence(1));
    EXPECT_TRUE(player.TakeInSequence(2));
    EXPECT_FALSE(player.TakeInSequence(2));
    EXPECT_FALSE(player.TakeInSequence(0));
    EXPECT_EQ(2u, player.nextReceived);
    EXPECT_EQ((Ids{1, 2}), ListOf(player.pending));
}

TEST_F(ProtocolNumbers, AheadOfSequenceWaitForTheGap) {
    player.TakeInSequence(1);
    EXPECT_TRUE(player.TakeInSequence(5));
    EXPECT_TRUE(player.TakeInSequence(3));
    EXPECT_FALSE(player.TakeInSequence(5));  // twice
    EXPECT_EQ(1u, player.nextReceived);
    EXPECT_EQ((Ids{3, 5}), ListOf(player.receivedAhead));
    EXPECT_TRUE(player.TakeInSequence(2));
    EXPECT_EQ(3u, player.nextReceived);
    EXPECT_EQ((Ids{5}), ListOf(player.receivedAhead));
    EXPECT_TRUE(player.TakeInSequence(4));
    EXPECT_EQ(5u, player.nextReceived);
    EXPECT_TRUE(player.receivedAhead.empty());
    EXPECT_EQ((Ids{1, 2, 3, 4, 5}), ListOf(player.pending));
    EXPECT_EQ(2u, player.record258.maxReceivedAhead);
}

TEST_F(ProtocolNumbers, HighestNumberIsRefused) {
    try {
        player.TakeInSequence(0xffffffff);
        ADD_FAILURE() << "taken";
    } catch (lobby::CDataError* error) {
        delete error;
    }
}

TEST_F(ProtocolNumbers, AcknowledgementsLeaveTheList) {
    for (std::uint32_t id = 1; id <= 5; ++id) {
        player.TakeInSequence(id);
    }
    player.AcknowledgeUpTo(3);
    EXPECT_EQ((Ids{3, 4, 5}), ListOf(player.pending));
    EXPECT_EQ(3u, player.acknowledged);
    player.AcknowledgeUpTo(2);  // older than what is known
    EXPECT_EQ((Ids{3, 4, 5}), ListOf(player.pending));
    EXPECT_EQ(3u, player.acknowledged);
    player.AcknowledgeUpTo(100);
    EXPECT_TRUE(player.pending.empty());
}

TEST_F(ProtocolNumbers, AcknowledgedInAnyOrder) {
    player.state = kOpen;
    for (std::uint32_t value = 1; value <= 3; ++value) {
        const CLMGeneric message = TestMessage(value);
        player.Send(&message);
        player.SendQueuedMessages(Milliseconds());
    }
    EXPECT_EQ(3u, Unacknowledged(&player));
    const std::uint32_t size = SentBlock(&player, 1).GetSize();
    EXPECT_EQ(3 * size, player.sentBytes);
    Sends(&player, 3) = 4;
    Sends(&player, 1) = 1;
    player.ReceivedAcknowledge(3);
    EXPECT_EQ(0u, player.acknowledgedInOrder);
    EXPECT_EQ((Ids{3}), ListOf(player.acknowledgedAhead));
    player.ReceivedAcknowledge(3);  // twice: nothing
    EXPECT_EQ(1u, player.ackedBlocks);
    player.ReceivedAcknowledge(1);
    EXPECT_EQ(1u, player.acknowledgedInOrder);
    player.ReceivedAcknowledge(2);
    EXPECT_EQ(3u, player.acknowledgedInOrder);
    EXPECT_TRUE(player.acknowledgedAhead.empty());
    EXPECT_EQ(0u, Unacknowledged(&player));
    EXPECT_EQ(3u, player.ackedBlocks);
    EXPECT_EQ(5u, player.ackedSends);
    EXPECT_EQ(4, player.maxSends);
    EXPECT_EQ(5 * size, player.ackedBytes);
}

TEST_F(ProtocolNumbers, AcknowledgingWhatWasNeverSent) {
    try {
        player.ReceivedAcknowledge(1);
        ADD_FAILURE() << "accepted";
    } catch (lobby::CDataError* error) {
        delete error;
    }
}

TEST_F(ProtocolNumbers, MessagesAreOnlyTakenWhileConnected) {
    const CLMGeneric message = TestMessage(1);
    for (const std::int32_t state : {kIdle, kCloseMe, kClosed, kTimedOut, kSetClosed}) {
        player.state = state;
        player.Send(&message);
        EXPECT_EQ(0u, player.sendQueue.size());
    }
    std::uint32_t queued = 0;
    for (const std::int32_t state : {kOpening, kAnswered, kOpen, kClosedByPeer}) {
        player.state = state;
        player.Send(&message);
        EXPECT_EQ(++queued, player.sendQueue.size());
    }
}

// --- the connection

TEST_F(Protocol, Opens) {
    a.protocol.OpenPlayer(&b.own);
    EXPECT_EQ(kOpening, FromA()->state);
    TickA();
    ASSERT_EQ(1u, a.listener.sent.size());
    AToB();
    ASSERT_EQ(1u, b.protocol.GetPlayerCount());
    EXPECT_EQ(kAnswered, FromB()->state);
    EXPECT_EQ(FromA()->randomId, FromB()->peerRandomId);
    TickB();
    BToA();
    EXPECT_EQ(kOpen, FromA()->state);
    EXPECT_EQ(FromB()->randomId, FromA()->peerRandomId);
    EXPECT_EQ(0u, Unacknowledged(FromA()));  // (acknowledged along with the answer)
    TickA(kAcknowledgeDelay - 100);
    EXPECT_TRUE(a.listener.sent.empty());
    TickA(100);
    AToB();
    EXPECT_EQ(kOpen, FromB()->state);
    EXPECT_TRUE(a.listener.closed.empty());
    EXPECT_TRUE(b.listener.closed.empty());
}

TEST_F(Protocol, OpeningIsRepeatedUntilAnswered) {
    a.protocol.OpenPlayer(&b.own);
    TickA();
    const std::vector<Bytes> lost = Take(a);
    TickA();
    EXPECT_EQ(lost, a.listener.sent);
    EXPECT_EQ(2, Sends(FromA(), 1));
    AToB();
    GiveB(lost[0]);  // and the first one after all
    EXPECT_EQ(1u, b.protocol.GetPlayerCount());
    EXPECT_EQ(kAnswered, FromB()->state);
    EXPECT_TRUE(b.listener.closed.empty());
}

TEST_F(Protocol, MessagesArriveInTheirOrder) {
    Connect();
    for (const std::uint32_t value : {11, 12, 13}) {
        a.Queue(&b.own, value);
    }
    TickA();
    AToB();
    EXPECT_EQ((Ids{11, 12, 13}), b.listener.received);
    TickB(kAcknowledgeDelay);
    BToA();
    EXPECT_EQ(0u, Unacknowledged(FromA()));
}

TEST_F(Protocol, ToEverybody) {
    Connect();
    a.Queue(nullptr, 7);
    TickA();
    AToB();
    EXPECT_EQ((Ids{7}), b.listener.received);
    EXPECT_EQ(1u, a.protocol.countById[kTestMessage]);
    EXPECT_EQ(8u, a.protocol.bytesById[kTestMessage]);
}

TEST_F(Protocol, LostBlockIsSentAgainWithItsNumber) {
    Connect();
    const std::uint32_t id = FromA()->lastBlockId + 1;
    a.Queue(&b.own, 21);
    TickA();
    ASSERT_EQ(1u, a.listener.sent.size());
    Take(a);
    EXPECT_TRUE(b.listener.received.empty());
    TickA();
    ASSERT_EQ(1u, a.listener.sent.size());
    EXPECT_EQ(2, Sends(FromA(), id));
    AToB();
    EXPECT_EQ((Ids{21}), b.listener.received);
    EXPECT_EQ(id, FromB()->nextReceived);
}

TEST_F(Protocol, BlockArrivingTwiceCountsOnce) {
    Connect();
    const Bytes block = BlockOfA(31);
    GiveB(block);
    GiveB(block);
    EXPECT_EQ((Ids{31}), b.listener.received);
}

TEST_F(Protocol, EarlyBlockIsHandedOnAtOnce) {
    Connect();
    const Bytes first = BlockOfA(41);
    const Bytes second = BlockOfA(42);
    GiveB(second);
    EXPECT_EQ((Ids{42}), b.listener.received);
    GiveB(first);
    EXPECT_EQ((Ids{42, 41}), b.listener.received);
    EXPECT_TRUE(FromB()->receivedAhead.empty());
}

TEST_F(Protocol, EarlyClosingIsHeldBack) {
    Connect();
    const Bytes message = BlockOfA(51);
    a.protocol.ClosePlayer(&b.own);
    EXPECT_EQ(kCloseMe, FromA()->state);
    FromA()->SendQueuedMessages(Milliseconds());
    const Bytes closing = BytesOf(SentBlock(FromA(), FromA()->lastBlockId));
    GiveB(closing);
    EXPECT_EQ(kOpen, FromB()->state);
    EXPECT_EQ(FromA()->lastBlockId, FromB()->pendingBlocks);
    GiveB(message);
    // (The message's block goes into the dictionary as well, before the closing one: both are handed on from there.)
    EXPECT_EQ((Ids{51}), b.listener.received);
    EXPECT_EQ(kClosedByPeer, FromB()->state);
    EXPECT_EQ((Closings{{0, 0}}), b.listener.closed);
    EXPECT_EQ(0u, FromB()->pendingBlocks);
    EXPECT_EQ(0u, HeldBack(FromB()));
}

TEST_F(Protocol, ClosedOnBothSides) {
    Connect();
    a.protocol.ClosePlayer(&b.own);
    TickA();
    AToB();
    EXPECT_EQ(kClosedByPeer, FromB()->state);
    b.protocol.ClosePlayer(&a.own);
    EXPECT_EQ(kClosed, FromB()->state);
    TickB();
    BToA();
    EXPECT_EQ(kClosed, FromA()->state);
}

TEST_F(Protocol, SilenceEndsTheConnection) {
    Connect();
    for (std::uint32_t step = 0; step < 4; ++step) {
        TickA(kLongestStep);
        EXPECT_EQ(kOpen, FromA()->state) << step;
    }
    TickA(kLongestStep);
    EXPECT_EQ(kTimedOut, FromA()->state);
    EXPECT_EQ(1u, FromA()->CloseKind());
    a.protocol.UpdatePlayers();
    EXPECT_EQ(0u, a.protocol.GetPlayerCount());
    EXPECT_EQ((Closings{{1, 1}}), a.listener.closed);
}

TEST_F(Protocol, LongerTimeout) {
    Connect();
    a.protocol.AdjustPlayerTimeout(&b.own, 20 * kLongestStep);
    TickA();
    AToB();
    EXPECT_EQ((Ids{20 * kLongestStep}), b.listener.timeouts);
    EXPECT_EQ(kDefaultTimeout, FromB()->timeout);  // (only the listener hears of it)
    for (std::uint32_t step = 0; step < 10; ++step) {
        TickA(kLongestStep);
    }
    EXPECT_EQ(kOpen, FromA()->state);
}

TEST_F(Protocol, ResendsOnlyWhileTheOtherSideIsHeardOf) {
    Connect();
    a.Queue(&b.own, 61);
    TickA();
    for (std::uint32_t step = 0; step < 3; ++step) {
        TickA(kLongestStep);
    }
    Take(a);
    TickA(kLongestStep);
    // Only an acknowledgement goes out now, without the message.
    ASSERT_EQ(1u, a.listener.sent.size());
    AToB();
    EXPECT_TRUE(b.listener.received.empty());
    EXPECT_EQ(1u, Unacknowledged(FromA()));
}

// --- wrong input

TEST_F(Protocol, StrangerWithoutAConnection) {
    lobby::CLMAcknowledgeMessages acknowledge;
    acknowledge.WriteDword(1);
    CLMMessageBlock block(nullptr, 1);
    block.AppendMessage(&acknowledge);
    GiveB(BytesOf(block));
    EXPECT_EQ(0u, b.protocol.GetPlayerCount());
    EXPECT_TRUE(b.listener.sent.empty());
}

TEST_F(Protocol, OpeningNeedsTheFirstNumber) {
    for (const std::uint32_t id : {0u, 2u}) {
        lobby::CLMOpenConnection open(5);
        CLMMessageBlock block(nullptr, id);
        block.AppendMessage(&open);
        GiveB(BytesOf(block));
        EXPECT_EQ(0u, b.protocol.GetPlayerCount()) << id;
    }
}

TEST_F(Protocol, DamagedBlockClosesTheConnection) {
    Connect();
    Bytes block = BlockOfA(71);
    block.resize(block.size() - 1);  // cut short
    GiveB(block);
    EXPECT_TRUE(b.listener.received.empty());
    EXPECT_EQ(kSetClosed, FromB()->state);
    EXPECT_EQ(2u, FromB()->CloseKind());
    b.protocol.UpdatePlayers();
    EXPECT_EQ((Closings{{1, 2}}), b.listener.closed);
}

TEST_F(Protocol, NewOpeningStartsOver) {
    Connect();
    const std::uint32_t other = FromA()->randomId + 1;
    lobby::CLMOpenConnection open(other);
    CLMMessageBlock block(nullptr, 1);
    block.AppendMessage(&open);
    // Number 1 was taken long ago: the opening is read all the same.
    GiveB(BytesOf(block));
    EXPECT_EQ((Closings{{1, 2}}), b.listener.closed);
    EXPECT_EQ(kAnswered, FromB()->state);
    EXPECT_EQ(other, FromB()->peerRandomId);
    EXPECT_EQ(1u, FromB()->nextReceived);
}

}  // namespace
}  // namespace s3re::game
