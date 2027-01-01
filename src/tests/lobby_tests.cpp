// The lobby client: the messages it exchanges with the lobby server, and what its session makes of them. No socket:
// the tests hand in the messages themselves and look at what the session would send.

#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_errors_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/protocol_layout.h"
#include "game/net/socket_address.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace s3re::game {
namespace {

using framework::CLMGeneric;
using lobby::Group;
using lobby::Player;
using lobby::SocketAddress;

using Texts = std::vector<std::string>;

constexpr std::uint32_t kOwnId = 7;
constexpr std::uint32_t kHall = 20;  // the chat room we are in
constexpr std::uint32_t kGame = 31;  // a game inside it

constexpr std::uint32_t kHasAddress = 0x400;     // a group's flags: the message holds its address record
constexpr std::uint32_t kHasUserData = 0x40000;  // and its owner's data
constexpr std::uint32_t kWantsImages = 0x4000000;

// --- addresses

TEST(LobbyAddress, IsReadFromTextAndWrittenBack) {
    const std::string text = "192.168.1.20:3343";
    SocketAddress address(&text);

    // 3343 is 0x0d0f; a sockaddr_in has the port and the address with the highest byte first
    std::uint8_t record[16] = {};
    address.CopySockAddr(record);
    EXPECT_EQ(0x0d, record[2]);
    EXPECT_EQ(0x0f, record[3]);
    EXPECT_EQ(192, record[4]);
    EXPECT_EQ(168, record[5]);
    EXPECT_EQ(1, record[6]);
    EXPECT_EQ(20, record[7]);

    EXPECT_EQ("192.168.1.20", address.GetText(0));
    EXPECT_EQ("192.168.1.20:3343", address.GetText(1));
    EXPECT_TRUE(address == SocketAddress(0xc0a80114, 3343));
    EXPECT_FALSE(address == SocketAddress(0xc0a80114, 3344));
}

TEST(LobbyAddress, WithoutAColonReadsTheHostAsThePortToo) {
    const std::string text = "10.0.0.1";  // (as the original does: the number at its start is 10)
    SocketAddress address(&text);
    EXPECT_EQ("10.0.0.1:10", address.GetText(1));
}

TEST(LobbyAddress, KeepsANameUntilItIsNeeded) {
    const std::string text = "lobby.example:3343";
    const SocketAddress address(&text);
    EXPECT_EQ("lobby.example", address.host);
}

// --- the session

// What the session sent without waiting for its turn (the chat): to whom, and the message's bytes.
struct Direct {
    std::string to;
    std::vector<std::uint8_t> bytes;

    bool Holds(const std::string& text) const {
        return std::search(bytes.begin(), bytes.end(), text.begin(), text.end()) != bytes.end();
    }
};

struct Session : lobby::LobbySession {
    Session() : LobbySession(Offline{}) {}
    ~Session() noexcept(false) override = default;

    void Send(const framework::CLMMessageBlock* block) override {
        auto* const message = const_cast<framework::CLMMessageBlock*>(block);
        sent.push_back({message->GetAddress()->GetText(1), message->block.bytes});
    }

    std::vector<Direct> sent;
};

class Lobby : public testing::Test {
protected:
    Lobby() {
        session.connection->OpenPlayer(&server);
        session.connection->GetPlayer(&server)->sendQueue.Clear();  // (the connection's own message)
        session.server = &server;
    }
    ~Lobby() noexcept override {}  // (the session's destructor may throw)

    // The messages that wait to be sent to the server.
    std::vector<CLMGeneric> ToServer() {
        const auto& queue = session.connection->GetPlayer(&server)->sendQueue;
        return {queue.begin(), queue.end()};
    }

    void LogOn() {
        CLMGeneric own(14);
        own.WriteDword(kOwnId);
        session.OnMessage14(&server, &own);
    }

    // A group of the server's: inside `parent`, or one that we have joined (parent 0).
    void AddGroup(std::uint32_t parent, std::uint32_t id, const std::string& name, std::uint32_t flags = 0) {
        const std::string text = "about " + name;
        const std::string none;
        const lobby::GroupRecord record;
        lobby::CLMAddGroupToGroup message(parent, id, &name, &text, &none, flags, 0, &record);
        session.OnMessage15(&server, &message);
    }

    void AddPlayer(std::uint32_t group, std::uint32_t id, const std::string& name) {
        const std::string none;
        const SocketAddress address = AddressOf(id);
        lobby::CLMAddPlayerToGroup message(group, id, &none, &address, &name);
        session.OnMessage12(&server, &message);
    }
    static SocketAddress AddressOf(std::uint32_t player) { return {0x0a000000 + player, 3343}; }

    // We are in the hall, with two others.
    void EnterHall() {
        LogOn();
        AddGroup(0, kHall, "Hall");
        AddPlayer(kHall, kOwnId, "Me");
        AddPlayer(kHall, 8, "Anna");
        AddPlayer(kHall, 9, "Bert");
    }

    Group& Hall() { return session.groups.At(0); }

    void Say(const std::string& text) { session.SendChatMessage(&Hall(), &text); }

    Texts ChatLines() {
        Texts lines;
        for (const lobby::ChatMessage& line : session.TakeChatMessages()) {
            lines.push_back(line.text);
        }
        return lines;
    }

    void Hear(std::uint32_t group, std::uint32_t player, const std::string& text) {
        lobby::CLMChatMessage2 message(group, player, &text, 0);
        session.OnMessage30(&server, &message);
    }

    std::vector<std::uint32_t> Statuses() {  // kind, value and id of each
        std::vector<std::uint32_t> all;
        lobby::StatusMessage status;
        while (session.TakeStatusMessage(&status)) {
            all.insert(all.end(), {status.kind, status.value, status.id});
        }
        return all;
    }

    void Result(std::uint32_t result, std::uint32_t value, SocketAddress* sender) {
        lobby::CLMResult message(result, value);
        session.OnMessage09(sender, &message);
    }

    SocketAddress server{0x7f000001, 4000};
    SocketAddress stranger{0x7f000002, 4000};
    Session session;
};

using Statuses3 = std::vector<std::uint32_t>;

// --- logon

TEST_F(Lobby, TheLogonsAnswerMakesItsSenderTheServer) {
    session.server = nullptr;
    session.lobbyServer = 1;
    session.logonRetval = 3;  // pending
    session.connection->OpenPlayer(&stranger);

    Result(1, 0, &stranger);

    EXPECT_EQ(1u, session.logonRetval);  // logged in
    EXPECT_EQ(&stranger, session.server);
}

TEST_F(Lobby, EachRefusalOfALogonHasItsOwnResult) {
    // the server's code and LogonRetval after it (0x5cd820)
    const std::pair<std::uint32_t, std::uint32_t> kRefusals[] = {{2, 4},   {3, 5},    {5, 6},    {6, 7},   {7, 8},
                                                                 {103, 9}, {104, 10}, {105, 11}, {109, 12}};
    for (const auto& [code, result] : kRefusals) {
        session.lobbyServer = 1;
        session.logonRetval = 3;
        Result(code, 0, &server);
        EXPECT_EQ(result, session.logonRetval) << "code " << code;
    }
}

TEST_F(Lobby, AnAnswerToNoLogonIsAnError) {
    session.lobbyServer = 1;
    session.logonRetval = 2;  // logged out
    EXPECT_THROW(Result(1, 0, &server), lobby::CDataError);
}

TEST_F(Lobby, TheServerSaysOnceWhoWeAre) {
    LogOn();
    ASSERT_NE(nullptr, session.ownPlayer);
    EXPECT_EQ(kOwnId, session.ownPlayer->id);
    EXPECT_THROW(LogOn(), lobby::CDataError);
}

TEST_F(Lobby, AClanLogonBringsTheClanAndAText) {
    CLMGeneric message(36);
    message.WriteDword(kOwnId);
    message.WriteDword(55);
    const std::string text = "[BB]";
    message.WriteString(&text);
    session.OnMessage36(&server, &message);

    EXPECT_EQ(kOwnId, session.ownPlayer->id);
    EXPECT_EQ(55u, session.ownPlayer->clan);
    EXPECT_EQ("[BB]", session.ownPlayer->text1c);
    EXPECT_EQ("", session.ownPlayer->name);
}

// --- groups and players

TEST_F(Lobby, OnlyTheServerChangesGroups) {
    EnterHall();
    lobby::CLMRemovePlayerFromGroup message(kHall, 8);
    EXPECT_THROW(session.OnMessage13(&stranger, &message), lobby::CDataError);
    EXPECT_EQ(3u, Hall().players.size());
}

TEST_F(Lobby, AGroupWithoutAParentIsOneWeJoined) {
    AddGroup(0, kHall, "Hall");
    AddGroup(kHall, kGame, "Game", kHasAddress);

    ASSERT_EQ(1u, session.groups.size());
    EXPECT_EQ("Hall", Hall().name);
    EXPECT_EQ("about Hall", Hall().description);
    EXPECT_TRUE(Hall().IsJoined());
    ASSERT_EQ(1u, Hall().groups.size());
    EXPECT_EQ("Game", Hall().groups.At(0).name);
    EXPECT_FALSE(Hall().groups.At(0).IsJoined());
    EXPECT_EQ((Statuses3{2, 0, kHall}), Statuses());  // only the joined one is reported

    EXPECT_THROW(AddGroup(0, kHall, "Again"), lobby::CSyncError);
    EXPECT_THROW(AddGroup(99, 32, "Nowhere"), lobby::CSyncError);
}

TEST_F(Lobby, AsksForTheImagesOfAGroupThatHasSome) {
    AddGroup(0, kHall, "Hall", kWantsImages);
    const std::vector<CLMGeneric> asked = ToServer();
    ASSERT_EQ(1u, asked.size());
    CLMGeneric request = asked[0];
    EXPECT_EQ(29u, request.GetId() & 0xff);
    EXPECT_EQ(kHall, request.FirstDword());
}

TEST_F(Lobby, AGamesRecordComesWithTheSecondMessageForm) {
    AddGroup(0, kHall, "Hall");
    const std::string name = "Game";
    const std::string text = "(Anna) 2 players";
    const std::string none;
    lobby::GroupRecord record;
    record.address = AddressOf(8);
    for (std::uint8_t i = 0; i < 16; ++i) {
        record.guid[i] = i;
    }
    record.version = 160;
    record.build[0] = 11;
    record.build[1] = 12;
    record.flags = 1;
    record.league = 2;
    lobby::CLMAddGroupToGroup2 message(kHall, kGame, &name, &text, &none, kHasAddress | kHasUserData, 6, &record);
    message.WriteDword(5);
    message.Write("bytes", 5);
    session.OnMessage32(&server, &message);

    const Group& game = Hall().groups.At(0);
    EXPECT_EQ(kGame, game.id);
    EXPECT_TRUE(game.entry.address == AddressOf(8));
    EXPECT_EQ(0, std::memcmp(record.guid, game.entry.guid, sizeof(record.guid)));
    EXPECT_EQ(160u, game.entry.version);
    EXPECT_EQ(11u, game.entry.build[0]);
    EXPECT_EQ(12u, game.entry.build[1]);
    EXPECT_EQ(1u, game.entry.flags);
    EXPECT_EQ(2u, game.entry.league);
    EXPECT_EQ((std::vector<std::uint8_t>{'b', 'y', 't', 'e', 's'}), game.user_data.bytes);
}

TEST_F(Lobby, AnUpdateChangesOnlyTheFieldsItNames) {
    AddGroup(0, kHall, "Hall");
    AddGroup(kHall, kGame, "Game");
    const std::string name = "New name";
    const std::string text = "New text";
    const std::string none;
    const lobby::GroupRecord record;

    lobby::CLMUpdateGroup rename(kGame, 0x01, &name, &text, &none, 0x1000, 8, &record, "abc", 3);
    session.OnMessage25(&server, &rename);
    const Group& game = Hall().groups.At(0);
    EXPECT_EQ("New name", game.name);
    EXPECT_EQ("about Game", game.description);
    EXPECT_EQ(0u, game.flags);
    EXPECT_EQ(0u, game.max_players);
    EXPECT_EQ(0u, game.user_data.Size());

    lobby::CLMUpdateGroup rest(kGame, 0x02 | 0x08 | 0x10 | 0x40, &none, &text, &none, 0x1000, 8, &record, "abc", 3);
    session.OnMessage25(&server, &rest);
    EXPECT_EQ("New name", game.name);
    EXPECT_EQ("New text", game.description);
    EXPECT_EQ(0x1000u, game.flags);
    EXPECT_EQ(8u, game.max_players);
    EXPECT_EQ((std::vector<std::uint8_t>{'a', 'b', 'c'}), game.user_data.bytes);
}

TEST_F(Lobby, AnUpdateWithTooFewBytesIsAnError) {
    AddGroup(0, kHall, "Hall");
    AddGroup(kHall, kGame, "Game");
    const std::string none;
    const lobby::GroupRecord record;
    lobby::CLMUpdateGroup message(kGame, 0x40, &none, &none, &none, 0, 0, &record, "abc", 3);
    message.block.bytes.pop_back();
    message.SetHeader(((message.block.Size()) << 16) | 25);  // the size is the header's upper half
    EXPECT_THROW(session.OnMessage25(&server, &message), lobby::CDataError);
}

TEST_F(Lobby, AGroupIsTakenOutOfItsParent) {
    AddGroup(0, kHall, "Hall");
    AddGroup(kHall, kGame, "Game");
    lobby::CLMRemoveGroupFromGroup message(kHall, kGame);
    session.OnMessage16(&server, &message);
    EXPECT_EQ(0u, Hall().groups.size());
    EXPECT_THROW(session.OnMessage16(&server, &message), lobby::CSyncError);
}

TEST_F(Lobby, TheLongestPlayerMessageHasTwoTextsAndTwoNumbers) {
    AddGroup(0, kHall, "Hall");
    CLMGeneric message(38);
    message.WriteDword(kHall);
    message.WriteDword(8);
    std::uint8_t record[16];
    SocketAddress address = AddressOf(8);
    message.Write(address.CopySockAddr(record), sizeof(record));
    const std::string name = "Anna";
    const std::string unused = "?";
    const std::string text = "[BB]";
    message.WriteString(&name);
    message.WriteString(&unused);
    message.WriteDword(55);
    message.WriteString(&text);
    message.WriteDword(66);
    session.OnMessage38(&server, &message);

    ASSERT_EQ(1u, Hall().players.size());
    const Player& player = Hall().players.At(0);
    EXPECT_EQ(8u, player.id);
    EXPECT_EQ("Anna", player.name);
    EXPECT_EQ("[BB]", player.text1c);
    EXPECT_EQ(55u, player.clan);
    EXPECT_EQ(66u, player.unk50);
    EXPECT_TRUE(player.address == AddressOf(8));
}

TEST_F(Lobby, LeavingAGroupDropsIt) {
    EnterHall();
    lobby::CLMRemovePlayerFromGroup other(kHall, 8);
    session.OnMessage13(&server, &other);
    EXPECT_EQ(2u, Hall().players.size());

    lobby::CLMRemovePlayerFromGroup we(kHall, kOwnId);
    session.OnMessage13(&server, &we);
    EXPECT_EQ(0u, session.groups.size());
}

// --- the other answers

TEST_F(Lobby, ATextIsHandedOutOnceItHasArrived) {
    std::string text;
    lobby::TextVector arguments;
    EXPECT_FALSE(session.GetTextMessage(300, &text, &arguments));
    EXPECT_FALSE(session.GetTextMessage(300, &text, &arguments));
    EXPECT_EQ(1u, ToServer().size());  // (asked for only once)

    const std::string other = "Other";
    const std::string wanted = "Hello %s";
    const std::string argument = "Anna";
    CLMGeneric wrong(21);
    wrong.WriteDword(301);
    wrong.WriteString(&other);
    wrong.WriteDword(0);
    session.OnMessage21(&server, &wrong);
    EXPECT_FALSE(session.GetTextMessage(300, &text, &arguments));

    CLMGeneric right(21);
    right.WriteDword(300);
    right.WriteString(&wanted);
    right.WriteDword(1);
    right.WriteString(&argument);
    session.OnMessage21(&server, &right);
    EXPECT_TRUE(session.GetTextMessage(300, &text, &arguments));
    EXPECT_EQ("Hello %s", text);
    ASSERT_EQ(1u, arguments.size());
    EXPECT_EQ("Anna", arguments[0]);
}

TEST_F(Lobby, ThePatchInfosHoldServersFilesAndVersions) {
    CLMGeneric message(18);
    message.WriteDword(1);
    message.WriteDword(2);
    for (const std::string& host : {std::string("ftp.b"), std::string("ftp.a")}) {
        message.WriteString(&host);
    }
    message.WriteDword(2);
    const std::string first = "one.rtp";
    const std::string second = "two.rtp";
    message.WriteString(&first);
    message.WriteDword(161);
    message.WriteString(&second);
    message.WriteDword(162);

    session.server = nullptr;
    session.indexServer = 1;
    EXPECT_THROW(session.OnMessage18(&server, &message), lobby::CDataError);  // (nobody asked)
    session.protocolPending = 1;
    session.OnMessage18(&server, &message);

    EXPECT_EQ(1, session.answerReceived);
    EXPECT_EQ(1u, session.patch.offered);
    EXPECT_EQ((Texts{"ftp.a", "ftp.b"}), (Texts{session.patch.servers.begin(), session.patch.servers.end()}));
    EXPECT_EQ((Texts{"one.rtp", "two.rtp"}), (Texts{session.patch.files.begin(), session.patch.files.end()}));
    ASSERT_EQ(2u, session.patch.versions.size());
    EXPECT_EQ(161u, session.patch.versions[0]);
    EXPECT_EQ(162u, session.patch.versions[1]);
}

TEST_F(Lobby, TheServerListEndsTheConnection) {
    CLMGeneric message(6);
    const Texts kServers = {"10.0.0.1:4000", "Europe", "10.0.0.2:4000", "America"};
    for (const std::string& text : kServers) {
        message.WriteString(&text);
    }
    session.protocolPending = 1;
    session.OnMessage06(&server, &message);

    ASSERT_EQ(2u, session.serverData.size());
    EXPECT_EQ("10.0.0.1:4000", session.serverData[0].address);
    EXPECT_EQ("Europe", session.serverData[0].name);
    EXPECT_EQ("America", session.serverData[1].name);
    EXPECT_EQ(nullptr, session.server);
}

TEST_F(Lobby, AGroupsIdsMustFillTheirMessage) {
    AddGroup(0, kHall, "Hall");
    CLMGeneric message(20);
    message.WriteDword(kHall);
    message.WriteDword(2);
    message.WriteDword(502);
    EXPECT_THROW(session.OnMessage20(&server, &message), lobby::CDataError);
    message.WriteDword(501);
    session.OnMessage20(&server, &message);
    ASSERT_EQ(2u, Hall().text_ids.size());
    EXPECT_EQ(501u, Hall().text_ids[0]);  // (sorted)
}

// --- the chat

TEST_F(Lobby, AChatLineGoesToEveryOtherPlayerOfTheGroup) {
    EnterHall();
    Say("Hello    all");

    ASSERT_EQ(2u, session.sent.size());
    EXPECT_EQ("10.0.0.8:3343", session.sent[0].to);
    EXPECT_EQ("10.0.0.9:3343", session.sent[1].to);
    EXPECT_EQ(1u, ChatLines().size());  // our own
}

TEST_F(Lobby, LinesOfIgnoredPlayersAreDropped) {
    EnterHall();
    Hear(kHall, 8, "first");
    Say("/ignore  anna ");
    Hear(kHall, 8, "second");
    Hear(kHall, 9, "third");
    Say("/UNIGNORE Anna");
    Hear(kHall, 8, "fourth");

    EXPECT_EQ((Texts{"first", "Ignoring all chat messages from player anna", "third",
                     "No longer ignoring chat messages from player Anna", "fourth"}),
              ChatLines());
    EXPECT_TRUE(session.sent.empty());
}

TEST_F(Lobby, NobodyIsIgnoredWhoIsNotThere) {
    EnterHall();
    Say("/IGNORE Carl");
    EXPECT_EQ((Texts{"Ignore: Player Carl not found!"}), ChatLines());
}

TEST_F(Lobby, AWhisperGoesToOnePlayer) {
    EnterHall();
    for (const char* const command : {"/whisper Bert: psst", "/w BERT: psst", "/msg bert psst"}) {
        session.sent.clear();
        Say(command);
        ASSERT_EQ(1u, session.sent.size()) << command;
        EXPECT_EQ("10.0.0.9:3343", session.sent[0].to);
        EXPECT_TRUE(session.sent[0].Holds("psst"));
    }
    EXPECT_EQ(3u, ChatLines().size());
}

TEST_F(Lobby, AWhisperNeedsANameAndALine) {
    EnterHall();
    Say("/w Bert");
    EXPECT_EQ((Texts{"Whisper: Invalid Syntax!", "Whisper: Use /whisper [Player]: [Message]"}), ChatLines());
    Say("/w Carl: psst");
    EXPECT_EQ((Texts{"Whisper: Player Carl not found!"}), ChatLines());
    EXPECT_TRUE(session.sent.empty());
}

TEST_F(Lobby, OtherCommandsAreTheServersBusiness) {
    EnterHall();
    Say("/who");
    std::vector<CLMGeneric> asked = ToServer();
    ASSERT_EQ(1u, asked.size());
    EXPECT_EQ(34u, asked[0].GetId() & 0xff);
    std::int32_t cursor = 8;  // behind the group and a number
    EXPECT_EQ("/who", asked[0].ReadString(&cursor));
    EXPECT_TRUE(ChatLines().empty());
}

TEST_F(Lobby, AChatLineOfSomeoneUnknownIsAnError) {
    EnterHall();
    EXPECT_THROW(Hear(kHall, 99, "?"), lobby::CSyncError);
    EXPECT_THROW(Hear(99, 8, "?"), lobby::CSyncError);
}

TEST_F(Lobby, KeepsTheLastHundredLinesForTheLog) {
    EnterHall();
    for (int i = 0; i < 105; ++i) {
        Hear(kHall, 8, std::to_string(i));
    }
    ASSERT_EQ(100u, session.chatBacklog.size());
    EXPECT_EQ("5", session.chatBacklog[0].text);
    EXPECT_EQ("104", session.chatBacklog[99].text);
}

// --- private chats

class PrivateChats : public Lobby {
protected:
    PrivateChats() {
        EnterHall();
        Statuses();
        // Anna opens one: her own message, with the group we share and no id
        const std::string none;
        const lobby::GroupRecord record;
        lobby::CLMAddGroupToGroup message(kHall, 0, &none, &none, &none, 0, 0, &record);
        session.OnMessage15(&anna, &message);
    }
    ~PrivateChats() noexcept override {}

    void Whisper(SocketAddress* sender, const std::string& text) {
        lobby::CLMChatMessage2 message(0, 8, &text, 0);
        session.OnMessage30(sender, &message);
    }

    SocketAddress anna = AddressOf(8);
};

TEST_F(PrivateChats, AnotherPlayerOpensOne) {
    ASSERT_EQ(1u, session.privateChats.size());
    EXPECT_EQ(8u, session.privateChats[0].partner.id);
    EXPECT_EQ("Anna", session.privateChats[0].partner.name);
    EXPECT_EQ((Statuses3{3, 0, 8}), Statuses());
}

TEST_F(PrivateChats, OnlyThePartnersOwnAddressSpeaksInIt) {
    Whisper(&anna, "psst");
    EXPECT_EQ((Texts{"psst"}), ChatLines());
    EXPECT_THROW(Whisper(&stranger, "psst"), lobby::CDataError);
}

TEST_F(PrivateChats, EndsWhenThePartnerLeavesTheGroup) {
    lobby::CLMRemovePlayerFromGroup message(kHall, 8);
    session.OnMessage13(&server, &message);
    EXPECT_EQ(0u, session.privateChats.size());
}

TEST_F(PrivateChats, IsReportedWhenItsConnectionIsLost) {
    Statuses();
    session.OnConnectionClosed(&anna, true, 1);
    EXPECT_EQ((Statuses3{5, 2, 8}), Statuses());
    EXPECT_EQ(0u, session.privateChats.size());
}

TEST_F(Lobby, LosingTheServerIsReported) {
    session.OnConnectionClosed(&server, true, 1);
    EXPECT_EQ((Statuses3{6, 2, 0}), Statuses());
    EXPECT_EQ(nullptr, session.server);
    EXPECT_TRUE(session.IsConnectionLost());
}

}  // namespace
}  // namespace s3re::game
