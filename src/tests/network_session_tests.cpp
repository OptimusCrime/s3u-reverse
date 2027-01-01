// A network game's session (host/network_session.h): two or three computers' sides in one process, over this
// computer's own address (127.0.0.1).

#include "host/network_session.h"

#include <array>
#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "system/program.h"

namespace s3re::host {

namespace {

using Bytes = std::vector<std::uint8_t>;
using Kind = Message::Kind;

constexpr std::size_t kRoom = 1024;
constexpr std::uint32_t kNobody = 12345;  // no player's number

// Tries until it is so, for a few seconds.
bool Eventually(const std::function<bool()>& condition) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (!condition()) {
        if (std::chrono::steady_clock::now() > end) {
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return true;
}

// The error a call ends with.
NetworkError ErrorOf(const std::function<void()>& call) {
    try {
        call();
        return NetworkError::kNone;
    } catch (game::framework::NetworkException* caught) {
        return game::framework::TakeError(caught);
    }
}

Bytes BytesOf(const std::string& text) { return {text.begin(), text.end()}; }

class NetworkSessions : public testing::Test {
protected:
    NetworkSessions() {
        NewUniqueNumber(&application_);  // (so a game that runs here, or another test, is not found)
        game_.application = application_;
        game_.name = "The game";
        game_.flags = game::framework::session_flags::kSessionMigrateHost;
        game_.max_players = 4;
        game_.build[0] = 7;
        game_.build[1] = 8;
        game_.version = 160;
        game_.options = 1;
    }
    ~NetworkSessions() noexcept override {}

    static std::unique_ptr<NetworkSession> NewSide() {
        return std::make_unique<NetworkSession>("", NetworkOptions{.loopback_only = true});
    }
    std::vector<CRunningSession> Found(NetworkSession* side, const std::string& password = "",
                                       bool onlyJoinable = true) {
        return side->FindSessions(application_, password, onlyJoinable);
    }
    // A session of `host_` with its player, and `guest_` in it with its own. The messages of that are taken out.
    void HostAndJoin() {
        host_->Host(game_, "");
        host_player_ = host_->CreatePlayer("Host", "", {}, nullptr);
        guest_->Join(application_, host_->Description().instance, "");
        guest_player_ = guest_->CreatePlayer("Guest", "", {}, nullptr);
        const std::optional<Message> created = Next(host_.get(), host_player_);
        ASSERT_TRUE(created);
        ASSERT_EQ(created->kind, Kind::kPlayerCreated);
    }
    // A local player's next message, waited for.
    static std::optional<Message> Next(NetworkSession* side, std::uint32_t player) {
        std::optional<Message> message;
        Eventually([&] {
            message = side->Receive(player, kRoom);
            return message.has_value();
        });
        return message;
    }

    Guid application_{};
    CRunningSession game_;
    std::unique_ptr<NetworkSession> host_ = NewSide();
    std::unique_ptr<NetworkSession> guest_ = NewSide();
    std::uint32_t host_player_ = 0;
    std::uint32_t guest_player_ = 0;
};

TEST_F(NetworkSessions, ASearchFindsASessionAsItsHostDescribesIt) {
    host_->Host(game_, "");
    host_->CreatePlayer("Host", "Long name", {}, nullptr);

    ASSERT_TRUE(Eventually([&] {
        const auto found = Found(guest_.get());
        return found.size() == 1 && found[0].current_players == 1;
    }));
    const CRunningSession found = Found(guest_.get())[0];
    EXPECT_EQ(found, host_->Description());
    EXPECT_EQ(found.name, "The game");
    EXPECT_EQ(found.max_players, 4u);
    EXPECT_EQ(found.build[0], 7u);
    EXPECT_EQ(found.build[1], 8u);
    EXPECT_EQ(found.version, 160u);
    EXPECT_EQ(found.options, 1u);

    const std::vector<Player> players = guest_->PlayersOf(found.instance);
    ASSERT_EQ(players.size(), 1u);
    EXPECT_EQ(players[0].short_name, "Host");
    EXPECT_EQ(players[0].long_name, "Long name");

    guest_->StopSearching();
    EXPECT_TRUE(Eventually([&] { return Found(guest_.get()).size() == 1; }));  // (the search begins again)
}

TEST_F(NetworkSessions, AnotherProgramsSessionIsNotFound) {
    host_->Host(game_, "");
    Guid other{};
    NewUniqueNumber(&other);
    EXPECT_TRUE(guest_->FindSessions(other, "", false).empty());
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    EXPECT_TRUE(guest_->FindSessions(other, "", false).empty());
}

TEST_F(NetworkSessions, ASessionWithAPasswordShowsOnlyWithIt) {
    host_->Host(game_, "secret");
    const Guid instance = host_->Description().instance;

    ASSERT_TRUE(Eventually([&] { return Found(guest_.get(), "secret").size() == 1; }));
    guest_->StopSearching();
    Found(guest_.get(), "wrong");
    EXPECT_TRUE(Eventually([&] { return ErrorOf([&] { guest_->PlayersOf(instance); }) == NetworkError::kNone; }));
    EXPECT_TRUE(Found(guest_.get(), "wrong").empty());

    EXPECT_EQ(ErrorOf([&] { guest_->Join(application_, instance, "wrong"); }), NetworkError::kInvalidPassword);
    guest_->Join(application_, instance, "secret");
    EXPECT_EQ(guest_->Description().name, "The game");
}

TEST_F(NetworkSessions, AClosedSessionIsListedOnlyOnDemandAndRefuses) {
    host_->Host(game_, "");
    CRunningSession closed = host_->Description();
    closed.flags |= game::framework::session_flags::kSessionJoinDisabled;
    host_->Change(closed);

    ASSERT_TRUE(Eventually([&] { return Found(guest_.get(), "", false).size() == 1; }));
    guest_->StopSearching();
    Found(guest_.get(), "", true);
    EXPECT_TRUE(
        Eventually([&] { return ErrorOf([&] { guest_->PlayersOf(closed.instance); }) == NetworkError::kNone; }));
    EXPECT_TRUE(Found(guest_.get(), "", true).empty());
    EXPECT_EQ(ErrorOf([&] { guest_->Join(application_, closed.instance, ""); }), NetworkError::kClosedToNewPlayers);
}

TEST_F(NetworkSessions, AFullSessionRefusesPlayers) {
    game_.max_players = 1;
    host_->Host(game_, "");
    host_->CreatePlayer("Host", "", {}, nullptr);
    EXPECT_EQ(ErrorOf([&] { host_->CreatePlayer("Second", "", {}, nullptr); }), NetworkError::kSessionFull);
    EXPECT_EQ(ErrorOf([&] { guest_->Join(application_, host_->Description().instance, ""); }),
              NetworkError::kClosedToNewPlayers);

    CRunningSession smaller = host_->Description();
    smaller.max_players = 2;
    host_->Change(smaller);
    host_->CreatePlayer("Second", "", {}, nullptr);
    smaller.max_players = 1;  // fewer than there are
    EXPECT_EQ(ErrorOf([&] { host_->Change(smaller); }), NetworkError::kInvalidParameters);
}

TEST_F(NetworkSessions, PlayersSeeEachOther) {
    host_->Host(game_, "");
    const std::uint32_t host = host_->CreatePlayer("Host", "", BytesOf("of the host"), nullptr);
    guest_->Join(application_, host_->Description().instance, "");

    // The guest knows who is there when Join returns; of its own player the host gets a message.
    std::vector<Player> players = guest_->Players();
    ASSERT_EQ(players.size(), 1u);
    EXPECT_EQ(players[0].id, host);
    EXPECT_EQ(players[0].short_name, "Host");
    EXPECT_EQ(guest_->PlayerData(host), BytesOf("of the host"));

    const std::uint32_t guest = guest_->CreatePlayer("Guest", "Long", BytesOf("of the guest"), nullptr);
    EXPECT_NE(guest, host);
    const std::optional<Message> created = Next(host_.get(), host);
    ASSERT_TRUE(created);
    EXPECT_EQ(created->kind, Kind::kPlayerCreated);
    EXPECT_EQ(created->player.id, guest);
    EXPECT_EQ(created->player.short_name, "Guest");
    EXPECT_EQ(created->player.long_name, "Long");
    EXPECT_EQ(created->player.data, BytesOf("of the guest"));
    EXPECT_EQ(host_->Players().size(), 2u);
    EXPECT_EQ(guest_->MessageCount(guest), 0u);  // (not about itself)
}

TEST_F(NetworkSessions, MessagesArriveInOrderAndOnce) {
    HostAndJoin();
    constexpr int kMessages = 200;
    for (int i = 0; i < kMessages; ++i) {
        const Bytes text = BytesOf(std::to_string(i));
        guest_->Send(guest_player_, i % 2 == 0 ? host_player_ : NetworkSession::kAllPlayers, text);
    }
    for (int i = 0; i < kMessages; ++i) {
        const std::optional<Message> message = Next(host_.get(), host_player_);
        ASSERT_TRUE(message);
        EXPECT_EQ(message->kind, Kind::kFromPlayer);
        EXPECT_EQ(message->from, guest_player_);
        EXPECT_EQ(message->data, BytesOf(std::to_string(i)));
    }
    EXPECT_EQ(host_->MessageCount(host_player_), 0u);
    EXPECT_EQ(guest_->MessageCount(guest_player_), 0u);  // (not to the sender)
}

TEST_F(NetworkSessions, AMessageTooLongForTheRoomStays) {
    HostAndJoin();
    host_->Send(host_player_, guest_player_, BytesOf("0123456789"));
    ASSERT_TRUE(Eventually([&] { return guest_->MessageCount(guest_player_) == 1; }));
    EXPECT_EQ(ErrorOf([&] { guest_->Receive(guest_player_, 9); }), NetworkError::kBufferTooSmall);
    EXPECT_EQ(guest_->MessageCount(guest_player_), 1u);
    const std::optional<Message> message = guest_->Receive(guest_player_, 10);
    ASSERT_TRUE(message);
    EXPECT_EQ(message->data, BytesOf("0123456789"));
}

TEST_F(NetworkSessions, WhatCannotBeSent) {
    HostAndJoin();
    const Bytes text = BytesOf("x");
    EXPECT_EQ(ErrorOf([&] { host_->Send(host_player_, guest_player_, {}); }), NetworkError::kInvalidParameters);
    EXPECT_EQ(ErrorOf([&] { host_->Send(host_player_, kNobody, text); }),
              NetworkError::kInvalidParameters);
    EXPECT_EQ(ErrorOf([&] { host_->Send(kNobody, guest_player_, text); }), NetworkError::kUnknownPlayer);
    EXPECT_EQ(ErrorOf([&] { host_->Send(guest_player_, host_player_, text); }), NetworkError::kAccessDenied);
    host_->Send(host_player_, host_player_, text);  // no error, but nothing arrives
    EXPECT_EQ(host_->MessageCount(host_player_), 0u);
}

TEST_F(NetworkSessions, APlayersDataReachEverybody) {
    HostAndJoin();
    guest_->SetPlayerData(guest_player_, BytesOf("new"));
    for (const auto& [side, player] : {std::pair{host_.get(), host_player_}, std::pair{guest_.get(), guest_player_}}) {
        const std::optional<Message> message = Next(side, player);
        ASSERT_TRUE(message);
        EXPECT_EQ(message->kind, Kind::kPlayerDataChanged);
        EXPECT_EQ(message->player.id, guest_player_);
        EXPECT_EQ(side->PlayerData(guest_player_), BytesOf("new"));
    }
    EXPECT_EQ(ErrorOf([&] { host_->SetPlayerData(guest_player_, {}); }), NetworkError::kAccessDenied);
    EXPECT_EQ(ErrorOf([&] { host_->PlayerData(kNobody); }), NetworkError::kUnknownPlayer);
}

TEST_F(NetworkSessions, TheHostChangesTheDescription) {
    HostAndJoin();
    CRunningSession changed = host_->Description();
    EXPECT_EQ(changed.current_players, 2u);
    changed.max_players = 3;
    host_->Change(changed);
    const std::optional<Message> message = Next(guest_.get(), guest_player_);
    ASSERT_TRUE(message);
    EXPECT_EQ(message->kind, Kind::kSessionChanged);
    EXPECT_EQ(guest_->Description().max_players, 3u);
    EXPECT_EQ(ErrorOf([&] { guest_->Change(changed); }), NetworkError::kAccessDenied);
}

TEST_F(NetworkSessions, TheHostThrowsAPlayerOut) {
    HostAndJoin();
    EXPECT_EQ(ErrorOf([&] { guest_->DestroyPlayer(host_player_); }), NetworkError::kAccessDenied);
    host_->DestroyPlayer(guest_player_);
    std::optional<Message> message = Next(host_.get(), host_player_);
    ASSERT_TRUE(message);
    EXPECT_EQ(message->kind, Kind::kPlayerLeft);
    EXPECT_EQ(message->player.id, guest_player_);

    message = Next(guest_.get(), guest_player_);  // the player's own last message
    ASSERT_TRUE(message);
    EXPECT_EQ(message->kind, Kind::kPlayerLeft);
    EXPECT_EQ(message->player.id, guest_player_);
    EXPECT_EQ(ErrorOf([&] { guest_->DestroyPlayer(guest_player_); }), NetworkError::kUnknownPlayer);
}

TEST_F(NetworkSessions, AGuestTakesOverWhenTheHostLeaves) {
    HostAndJoin();
    host_->Close();
    std::optional<Message> message = Next(guest_.get(), guest_player_);
    ASSERT_TRUE(message);
    EXPECT_EQ(message->kind, Kind::kPlayerLeft);
    EXPECT_EQ(message->player.id, host_player_);
    message = Next(guest_.get(), guest_player_);
    ASSERT_TRUE(message);
    EXPECT_EQ(message->kind, Kind::kHost);

    // It can be found and joined as before.
    host_ = NewSide();
    host_->Join(application_, guest_->Description().instance, "");
    EXPECT_EQ(host_->Players().size(), 1u);
}

TEST_F(NetworkSessions, WithoutMigrationTheSessionIsLostWithItsHost) {
    game_.flags = 0;
    HostAndJoin();
    host_.reset();
    std::optional<Message> message = Next(guest_.get(), guest_player_);
    ASSERT_TRUE(message);
    EXPECT_EQ(message->kind, Kind::kPlayerLeft);
    message = Next(guest_.get(), guest_player_);
    ASSERT_TRUE(message);
    EXPECT_EQ(message->kind, Kind::kSessionLost);
}

TEST_F(NetworkSessions, ThreeComputersAreAllConnected) {
    HostAndJoin();
    const std::unique_ptr<NetworkSession> third = NewSide();
    third->Join(application_, host_->Description().instance, "");
    EXPECT_EQ(third->Players().size(), 2u);
    const std::uint32_t player = third->CreatePlayer("Third", "", {}, nullptr);
    third->Send(player, NetworkSession::kAllPlayers, BytesOf("hello"));
    for (const auto& [side, receiver] :
         {std::pair{host_.get(), host_player_}, std::pair{guest_.get(), guest_player_}}) {
        std::optional<Message> message = Next(side, receiver);
        ASSERT_TRUE(message);
        EXPECT_EQ(message->kind, Kind::kPlayerCreated);
        message = Next(side, receiver);
        ASSERT_TRUE(message);
        EXPECT_EQ(message->from, player);
        EXPECT_EQ(message->data, BytesOf("hello"));
    }
}

TEST_F(NetworkSessions, CallsWithoutASessionFail) {
    EXPECT_EQ(ErrorOf([&] { guest_->Close(); }), NetworkError::kNoSessions);
    EXPECT_EQ(ErrorOf([&] { guest_->Description(); }), NetworkError::kNoSessions);
    EXPECT_EQ(ErrorOf([&] { guest_->Players(); }), NetworkError::kNoSessions);
    EXPECT_EQ(ErrorOf([&] { guest_->CreatePlayer("Guest", "", {}, nullptr); }), NetworkError::kInvalidParameters);
    EXPECT_EQ(ErrorOf([&] { guest_->MessageCount(1); }), NetworkError::kUnknownPlayer);
    Guid nobody{};
    NewUniqueNumber(&nobody);
    EXPECT_EQ(ErrorOf([&] { guest_->Join(application_, nobody, ""); }), NetworkError::kNoSessions);

    host_->Host(game_, "");
    EXPECT_EQ(ErrorOf([&] { host_->Host(game_, ""); }), NetworkError::kAlreadyOpen);
    host_->Close();
    host_->Host(game_, "");  // the same object again
    EXPECT_EQ(host_->Description().name, "The game");
}

}  // namespace

}  // namespace s3re::host
