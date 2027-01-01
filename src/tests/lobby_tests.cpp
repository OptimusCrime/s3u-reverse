// The lobby client: the messages it exchanges with the lobby server, and what its session makes of them. No socket:
// the tests hand in the messages themselves and look at what the session would send.

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_errors_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/protocol_layout.h"
#include "game/net/socket_address.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/world.h"
#include "tests/empty_world.h"
#include "tests/game_settings.h"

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
    ~Lobby() noexcept override = default;  // (the session's destructor may throw)

    // The messages that wait to be sent to the server.
    std::vector<CLMGeneric> ToServer() {
        const auto& queue = session.connection->GetPlayer(&server)->sendQueue;
        return {queue.begin(), queue.end()};
    }

    void LogOn() {
        CLMGeneric own(14);
        own.WriteDword(kOwnId);
        session.OnOwnPlayer(&server, &own);
    }

    // A group of the server's: inside `parent`, or one that we have joined (parent 0).
    void AddGroup(std::uint32_t parent, std::uint32_t id, const std::string& name, std::uint32_t flags = 0) {
        const std::string text = "about " + name;
        const std::string none;
        const lobby::GroupRecord record;
        lobby::CLMAddGroupToGroup message(parent, id, &name, &text, &none, flags, 0, &record);
        session.OnAddGroupToGroup(&server, &message);
    }

    void AddPlayer(std::uint32_t group, std::uint32_t id, const std::string& name) {
        const std::string none;
        const SocketAddress address = AddressOf(id);
        lobby::CLMAddPlayerToGroup message(group, id, &none, &address, &name);
        session.OnAddPlayerToGroup(&server, &message);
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
        session.OnChatMessage2(&server, &message);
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
        session.OnResult(sender, &message);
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
    session.OnClanLogon(&server, &message);

    EXPECT_EQ(kOwnId, session.ownPlayer->id);
    EXPECT_EQ(55u, session.ownPlayer->clan);
    EXPECT_EQ("[BB]", session.ownPlayer->clan_name);
    EXPECT_EQ("", session.ownPlayer->name);
}

// --- groups and players

TEST_F(Lobby, OnlyTheServerChangesGroups) {
    EnterHall();
    lobby::CLMRemovePlayerFromGroup message(kHall, 8);
    EXPECT_THROW(session.OnRemovePlayerFromGroup(&stranger, &message), lobby::CDataError);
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
    session.OnAddGroupToGroup2(&server, &message);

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
    session.OnUpdateGroup(&server, &rename);
    const Group& game = Hall().groups.At(0);
    EXPECT_EQ("New name", game.name);
    EXPECT_EQ("about Game", game.description);
    EXPECT_EQ(0u, game.flags);
    EXPECT_EQ(0u, game.max_players);
    EXPECT_EQ(0u, game.user_data.Size());

    lobby::CLMUpdateGroup rest(kGame, 0x02 | 0x08 | 0x10 | 0x40, &none, &text, &none, 0x1000, 8, &record, "abc", 3);
    session.OnUpdateGroup(&server, &rest);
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
    EXPECT_THROW(session.OnUpdateGroup(&server, &message), lobby::CDataError);
}

TEST_F(Lobby, AGroupIsTakenOutOfItsParent) {
    AddGroup(0, kHall, "Hall");
    AddGroup(kHall, kGame, "Game");
    lobby::CLMRemoveGroupFromGroup message(kHall, kGame);
    session.OnRemoveGroup(&server, &message);
    EXPECT_EQ(0u, Hall().groups.size());
    EXPECT_THROW(session.OnRemoveGroup(&server, &message), lobby::CSyncError);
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
    session.OnAddPlayerToGroup3(&server, &message);

    ASSERT_EQ(1u, Hall().players.size());
    const Player& player = Hall().players.At(0);
    EXPECT_EQ(8u, player.id);
    EXPECT_EQ("Anna", player.name);
    EXPECT_EQ("[BB]", player.clan_name);
    EXPECT_EQ(55u, player.clan);
    EXPECT_EQ(66u, player.flags);
    EXPECT_TRUE(player.address == AddressOf(8));
}

TEST_F(Lobby, LeavingAGroupDropsIt) {
    EnterHall();
    lobby::CLMRemovePlayerFromGroup other(kHall, 8);
    session.OnRemovePlayerFromGroup(&server, &other);
    EXPECT_EQ(2u, Hall().players.size());

    lobby::CLMRemovePlayerFromGroup we(kHall, kOwnId);
    session.OnRemovePlayerFromGroup(&server, &we);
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
    session.OnText(&server, &wrong);
    EXPECT_FALSE(session.GetTextMessage(300, &text, &arguments));

    CLMGeneric right(21);
    right.WriteDword(300);
    right.WriteString(&wanted);
    right.WriteDword(1);
    right.WriteString(&argument);
    session.OnText(&server, &right);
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
    EXPECT_THROW(session.OnPatchInfos(&server, &message), lobby::CDataError);  // (nobody asked)
    session.protocolPending = 1;
    session.OnPatchInfos(&server, &message);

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
    session.OnServerList(&server, &message);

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
    EXPECT_THROW(session.OnGroupTextIds(&server, &message), lobby::CDataError);
    message.WriteDword(501);
    session.OnGroupTextIds(&server, &message);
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
        session.OnAddGroupToGroup(&anna, &message);
    }
    ~PrivateChats() noexcept override = default;

    void Whisper(SocketAddress* sender, const std::string& text) {
        lobby::CLMChatMessage2 message(0, 8, &text, 0);
        session.OnChatMessage2(sender, &message);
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
    session.OnRemovePlayerFromGroup(&server, &message);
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

// --- the lobby's pages

using ui::LobbyState;

// The server's fixed groups (0x451160) and the first of the nine options' lists.
constexpr std::uint32_t kLobbyPage = 1;
constexpr std::uint32_t kZonesPage = 2;
constexpr std::uint32_t kGameListPage = 3;
constexpr std::uint32_t kInfoPage = 4;
constexpr std::uint32_t kPrivateRooms = 5;
constexpr std::uint32_t kFirstOption = 30;

constexpr std::uint8_t kJoin = 12;  // the messages' numbers
constexpr std::uint8_t kLeave = 13;
constexpr std::uint8_t kTimeout = 254;  // the connection's own: after how many ms it is lost

class LobbyPages : public Lobby {
protected:
    LobbyPages() {
        LogOn();
        client.session = &session;
        Statuses();
    }
    ~LobbyPages() noexcept override { client.session = nullptr; }  // (the client would delete it)

    static Group WithId(std::uint32_t id) {
        Group group;
        group.id = id;
        return group;
    }

    // What was asked of the server since the last call: each message's number and its first number, the group.
    using Request = std::pair<std::uint32_t, std::uint32_t>;
    std::vector<Request> Asked() {
        std::vector<Request> requests;
        for (CLMGeneric& message : ToServer()) {
            requests.emplace_back(message.GetId() & 0xff, message.FirstDword());
        }
        session.connection->GetPlayer(&server)->sendQueue.Clear();
        return requests;
    }

    void GiveTexts(std::uint32_t group, const std::vector<std::uint32_t>& ids) {
        CLMGeneric message(20);
        message.WriteDword(group);
        message.WriteDword(static_cast<std::uint32_t>(ids.size()));
        for (const std::uint32_t id : ids) {
            message.WriteDword(id);
        }
        session.OnGroupTextIds(&server, &message);
    }

    void SendText(std::uint32_t id, const std::string& title) {
        CLMGeneric message(21);
        message.WriteDword(id);
        message.WriteString(&title);
        message.WriteDword(0);
        session.OnText(&server, &message);
    }

    // The player goes through the zones into a chat room.
    void EnterRoom(const std::string& password = "") {
        manager.Start("Me", 1, false);
        manager.ChangeState(LobbyState::kZones, Group(), "");
        manager.ChangeState(LobbyState::kChat, WithId(kHall), password);
        Asked();
    }

    framework::Guid game{};
    containers::Vector<std::string> noServers;
    lobby::LobbyClient client{noServers, &game};
    CLobbyManager manager{&client};
};

TEST_F(LobbyPages, EachPageJoinsItsGroupAndLeavesTheLastOnes) {
    manager.Start("Me", 1, false);
    EXPECT_EQ((std::vector<Request>{{kJoin, kLobbyPage}}), Asked());
    manager.ChangeState(LobbyState::kZones, Group(), "");
    EXPECT_EQ((std::vector<Request>{{kLeave, kLobbyPage}, {kJoin, kZonesPage}}), Asked());

    manager.JoinStateGroup(WithId(40), "");  // a zone
    manager.JoinStateGroup(WithId(40), "");  // (again: nothing to do)
    manager.JoinStateGroup(WithId(41), "");
    EXPECT_EQ((std::vector<Request>{{kJoin, 40}, {kLeave, 40}, {kJoin, 41}}), Asked());

    manager.ChangeState(LobbyState::kInfo, Group(), "");
    EXPECT_EQ((std::vector<Request>{{kLeave, 41}, {kLeave, kZonesPage}, {kJoin, kInfoPage}}), Asked());
    manager.ChangeState(LobbyState::kZones, Group(), "");  // the last zone again
    EXPECT_EQ((std::vector<Request>{{kLeave, kInfoPage}, {kJoin, kZonesPage}, {kJoin, 41}}), Asked());
}

TEST_F(LobbyPages, BackGoesWhereThePlayerCameFrom) {
    constexpr std::uint32_t kBack = 0xffffffff;
    EnterRoom("secret");
    manager.ChangeState(LobbyState::kGame, WithId(kGame), "");
    Asked();
    manager.ChangeState(kBack, Group(), "");
    EXPECT_EQ(LobbyState::kChat, manager.state);  // the game was opened in the room
    EXPECT_EQ((std::vector<Request>{{kLeave, kGame}, {kTimeout, 60000}, {kJoin, kHall}}), Asked());
    EXPECT_EQ("secret", manager.last_chat_password);
    for (const std::uint32_t expected : {LobbyState::kZones, LobbyState::kLobby, LobbyState::kNone}) {
        manager.ChangeState(kBack, Group(), "");
        EXPECT_EQ(expected, manager.state);
    }
}

TEST_F(LobbyPages, StayWhereTheyAreAfterAnError) {
    manager.Start("Me", 1, false);
    manager.suspended = 1;
    manager.ChangeState(LobbyState::kZones, Group(), "");
    EXPECT_EQ(LobbyState::kLobby, manager.state);
    manager.ClearSuspended();
    manager.ChangeState(LobbyState::kZones, Group(), "");
    EXPECT_EQ(LobbyState::kZones, manager.state);
}

TEST_F(LobbyPages, AnOptionOfTheGameListIsAGroupOfItsOwn) {
    manager.Start("Me", 1, false);
    manager.SetOptionMask(0b101);  // (only remembered: the list isn't shown)
    Asked();
    manager.ChangeState(LobbyState::kGameList, Group(), "");
    EXPECT_EQ((std::vector<Request>{
                  {kLeave, kLobbyPage}, {kJoin, kGameListPage}, {kJoin, kFirstOption}, {kJoin, kFirstOption + 2}}),
              Asked());
    manager.SetOptionMask(0b110);
    EXPECT_EQ((std::vector<Request>{{kLeave, kFirstOption}, {kJoin, kFirstOption + 1}}), Asked());

    AddGroup(0, kFirstOption + 1, "one");
    AddGroup(0, kFirstOption + 2, "two");
    AddGroup(kFirstOption + 1, 72, "B");
    AddGroup(kFirstOption + 2, 71, "A");
    AddGroup(kFirstOption + 2, 73, "C");
    manager.Update();
    const lobby::Groups games = manager.MergeGroupLists();
    ASSERT_EQ(3u, games.size());
    EXPECT_EQ("A", games[0].name);  // by their ids
    EXPECT_EQ("B", games[1].name);
    EXPECT_EQ("C", games[2].name);
}

TEST_F(LobbyPages, ARoomWithAPasswordBelongsToThePrivateOnes) {
    manager.Start("Me", 1, false);
    manager.ChangeState(LobbyState::kZones, Group(), "");
    manager.JoinStateGroup(WithId(40), "");
    Asked();
    manager.CreateChatGroup("Room", "for friends", "secret");
    std::vector<CLMGeneric> sent = ToServer();
    ASSERT_LE(3u, sent.size());
    EXPECT_EQ(kPrivateRooms, sent[1].FirstDword());
    const auto& bytes = sent[2].block.bytes;
    const std::string title = "(Me) for friends";  // whose it is
    EXPECT_NE(bytes.end(), std::search(bytes.begin(), bytes.end(), title.begin(), title.end()));
    EXPECT_EQ(kPrivateRooms, sent[2].FirstDword());
    EXPECT_EQ(LobbyState::kChat, manager.state);
}

TEST_F(LobbyPages, AGroupThatRefusesUsIsLeftOrShown) {
    EnterRoom();
    manager.chat_group.Clear();  // (a room of our own: its number comes with the answer)
    session.statusList.push_back({1, 0, 50});
    lobby::StatusMessage status;
    EXPECT_TRUE(manager.TakeStatusMessage(&status));
    EXPECT_EQ(50u, manager.chat_group.id);
    EXPECT_TRUE(Asked().empty());

    session.statusList.push_back({1, 0, 51});  // another one
    EXPECT_TRUE(manager.TakeStatusMessage(&status));
    EXPECT_EQ(50u, manager.chat_group.id);
    EXPECT_EQ((std::vector<Request>{{kLeave, 51}}), Asked());
    EXPECT_FALSE(manager.TakeStatusMessage(&status));
}

TEST_F(LobbyPages, AClosedRoomLeadsBackToTheZones) {
    EnterRoom();
    lobby::StatusMessage status;
    session.statusList.push_back({2, 1, 99});  // not ours
    manager.TakeStatusMessage(&status);
    EXPECT_EQ(LobbyState::kChat, manager.state);
    session.statusList.push_back({2, 1, kHall});
    manager.TakeStatusMessage(&status);
    EXPECT_EQ(LobbyState::kZones, manager.state);
}

TEST_F(LobbyPages, OnlyTheRoomsAndTheServersLinesAreShown) {
    EnterRoom();
    AddGroup(0, kHall, "Hall");
    AddGroup(0, 21, "Cellar");
    AddPlayer(kHall, 8, "Anna");
    AddPlayer(21, 9, "Bert");
    Hear(kHall, 8, "hello");
    Hear(21, 9, "from the cellar");
    manager.Update();
    EXPECT_EQ("Hall", manager.chat_group.name);
    const lobby::ChatMessages shown = manager.TakeChatMessages();
    ASSERT_EQ(1u, shown.size());
    EXPECT_EQ("hello", shown[0].text);
    EXPECT_EQ(0u, manager.TakeChatMessages().size());
}

TEST_F(LobbyPages, TheWelcomeTextIsInThePlayersLanguage) {
    manager.Start("Me", 1, false);  // English: text 0x92; German: 0x91
    AddGroup(0, kLobbyPage, "Lobby");
    GiveTexts(kLobbyPage, {0x90, 0x91, 0x92, 0x95});
    manager.Update();
    EXPECT_EQ(2u, manager.GetSelection().index);
    EXPECT_EQ(4u, manager.GetSelection().count);
    EXPECT_FALSE(manager.FindSelectedEntry());  // asked for, not there yet
    SendText(0x92, "Welcome");
    manager.Update();
    EXPECT_TRUE(manager.FindSelectedEntry());
    EXPECT_EQ("Welcome", manager.GetSelectedText());
    EXPECT_TRUE(manager.TakeSelectionChanged());
    EXPECT_FALSE(manager.TakeSelectionChanged());
}

TEST_F(LobbyPages, TheNewsAreReadOneByOne) {
    constexpr std::uint32_t kUp = 1;
    constexpr std::uint32_t kDown = 2;
    constexpr std::uint32_t kToLast = 4;
    manager.Start("Me", 3, false);  // French: the server has no themes in it, the English ones are shown
    manager.ChangeState(LobbyState::kInfo, Group(), "");
    AddGroup(0, kInfoPage, "Info");
    AddGroup(kInfoPage, 60, "MessageThemesGerman");
    AddGroup(kInfoPage, 61, "MessageThemesEnglish");
    Asked();
    manager.Update();
    EXPECT_EQ((std::vector<Request>{{kJoin, 61}}), Asked());

    manager.JoinStateGroup(WithId(65), "");
    AddGroup(0, 65, "Patches");
    GiveTexts(65, {500, 501, 502});
    manager.Update();
    EXPECT_EQ(2u, manager.GetSelection().index);  // the newest first
    EXPECT_EQ(kUp, manager.GetSelectionPosition());
    SendText(502, "third");
    manager.Update();
    EXPECT_EQ("third", manager.GetSelectedText());

    manager.MoveSelection(kUp);
    EXPECT_EQ(1u, manager.GetSelection().index);
    EXPECT_EQ(kUp | kDown | kToLast, manager.GetSelectionPosition());
    manager.Update();
    manager.MoveSelection(kUp);  // 501 isn't there yet: 500 waits for it
    EXPECT_EQ(1u, manager.GetSelection().index);
    EXPECT_EQ(kDown | kToLast, manager.GetSelectionPosition());
    SendText(501, "second");
    manager.Update();
    EXPECT_EQ(0u, manager.GetSelection().index);
}

// --- a game's result

class GameResult : public LobbyPages {
protected:
    GameResult() {
        RenewGameSettings();
        thread.world.reset(world.get());
        thread.lobby = &client;
        thread.lobby_client = &manager;
        client.loggedIn = 1;
        manager.game_group = WithId(kGame);
        Player(0, 3);
        Player(1, 3);
        Player(4, 6);
    }
    ~GameResult() noexcept override {
        static_cast<void>(thread.world.release());
        RenewGameSettings();
    }

    void Player(std::uint32_t player, std::uint32_t team) {
        world->players[player].active = 1;
        world->players[player].team = static_cast<std::uint8_t>(team);
        world->lobby_ids[player] = 100 + player;
    }
    layout::Building& Tower(std::uint32_t number, std::uint8_t owner) {
        layout::Building& tower = world->buildings[number];
        tower.owner = owner;
        tower.art = BuildingType::SmallTower;
        world->building_high_water = std::max(world->building_high_water + 0u, number);
        return tower;
    }
    // The winners' teams that were reported since the last call.
    std::vector<std::int32_t> Reported() {
        std::vector<std::int32_t> winners;
        for (CLMGeneric& message : ToServer()) {
            EXPECT_EQ(kGame, message.FirstDword());
            std::int32_t cursor = 8;  // behind the group and the flags
            winners.push_back(static_cast<std::int32_t>(message.ReadDword(&cursor)));
        }
        session.connection->GetPlayer(&server)->sendQueue.Clear();
        return winners;
    }

    World world = EmptyWorld();
    CLogicThread thread;
};
using Winners = std::vector<std::int32_t>;

TEST_F(GameResult, TheLastTeamWithATowerHasWon) {
    Tower(1, 0);
    Tower(2, 1);
    layout::Building& last = Tower(3, 4);
    thread.SendGameStatusToLobby(false);
    EXPECT_EQ(Winners{}, Reported());
    last.buildup = 1;  // a building site doesn't count
    thread.SendGameStatusToLobby(false);
    EXPECT_EQ(Winners{3}, Reported());  // the team, not a player
    thread.SendGameStatusToLobby(false);
    EXPECT_EQ(Winners{}, Reported());  // said once
}

TEST_F(GameResult, TheStartIsReportedWithoutAWinner) {
    Tower(1, 0);
    Tower(2, 4);
    thread.SendGameStatusToLobby(true);
    EXPECT_EQ(Winners{-1}, Reported());
    client.loggedIn = 0;
    thread.SendGameStatusToLobby(true);
    EXPECT_EQ(Winners{}, Reported());
}

TEST_F(GameResult, TheOthersHearThatWeLostTheLobby) {
    MessageQueue toNet{64};
    thread.toNet = &toNet;
    world->local_player = 4;
    session.statusList.push_back({6, 0, 0});  // nothing happened
    thread.PollLobbyStatus();
    EXPECT_EQ(0u, toNet.count);
    session.statusList.push_back({6, 2, 0});
    thread.PollLobbyStatus();
    ASSERT_EQ(3u, toNet.count);
    std::uint8_t bytes[12];
    for (std::size_t at = 0; at < sizeof(bytes); at += 4) {
        std::memcpy(bytes + at, toNet.Pop(), 4);
    }
    EXPECT_EQ(0x21, bytes[0]);
    EXPECT_EQ(0xf2, bytes[1]);  // ClearPlayerFlag
    EXPECT_EQ(sizeof(bytes), bytes[2]);
    EXPECT_EQ(4, bytes[4]);  // who
    thread.toNet = nullptr;
}

}  // namespace
}  // namespace s3re::game
