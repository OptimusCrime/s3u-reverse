// Players meet for a network game (game/net/net_session_*.cpp): what the host sends a new player, and what the player's
// computer makes of it. Without a network: what one side sends is handed to the other.

#include "game/fileformats/map_file.h"
#include "game/framework/local_player.h"
#include "game/globals.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/net_session_layout.h"
#include "game/ui/game_settings_layout.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <deque>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace s3re::game::net {
namespace {

using Bytes = std::vector<std::uint8_t>;

constexpr std::uint32_t kHostId = 101;  // in the session
constexpr std::uint32_t kGuestId = 102;
constexpr std::uint32_t kOther = 103;
// What ReceiveSetupMessage tells the menu.
constexpr std::uint32_t kThrownOut = 3;
constexpr std::uint32_t kSetupRefused = 4;
constexpr std::uint32_t kGameFull = 7;

// A player whose choices are not known yet.
class OtherPlayer : public framework::CGameRemotePlayer {
public:
    using CGameRemotePlayer::CGameRemotePlayer;
    Bytes GetPlayerData() override {
        const std::string clan;
        lobby::CLMPlayerdata message(0, 0, 0xff, 0xffffffff, 0, 0, 0, &clan);
        const std::uint8_t* const bytes = message.GetData()->GetData();
        return {bytes, bytes + message.GetSize()};
    }
};

// This computer's player.
class OwnPlayer : public framework::CGameLocalPlayer {
public:
    ~OwnPlayer() noexcept(false) override { id = 0; }  // (there is no session to take it out of)
    void Clear() override { id = 0; }
    Bytes GetPlayerData() override { return {}; }
    void Send(const framework::CPlayer* to, std::span<const std::uint8_t> data) override {
        sent_to = to != nullptr ? to->id : 0;
        sent.emplace_back(data.begin(), data.end());
    }
    std::uint32_t GetMessageCount() override { return static_cast<std::uint32_t>(inbox.size()); }
    std::optional<host::Message> Receive(std::size_t) override {
        if (inbox.empty()) {
            return std::nullopt;
        }
        host::Message message = inbox.front();
        inbox.pop_front();
        return message;
    }

    std::uint32_t sent_to = 0;  // the last one's; 0: everybody
    std::vector<Bytes> sent;
    std::deque<host::Message> inbox;
};

class Session : public NetSession {
public:
    explicit Session(std::uint32_t ownId) {
        player.id = ownId;
        player.player_name = "Me";
        player.session = this;
        local_player = &player;
        playerIndex.Insert({ownId, &player});
    }
    framework::CPlayer* CreateRemotePlayer(const host::Player& who) override {
        return others.emplace_back(std::make_unique<OtherPlayer>(who)).get();
    }
    void Join(std::uint32_t id, const std::string& name) { OnCreatePlayer({id, name, "", {}}); }
    std::uint32_t Receive(std::uint32_t from, const Bytes& data) {
        host::Message message;
        message.from = from;
        message.data = data;
        player.inbox.push_back(message);
        return ReceiveSetupMessage();
    }

    OwnPlayer player;
    std::vector<std::unique_ptr<OtherPlayer>> others;
};

// Three places in two teams: the host's, an open one, a computer player's.
class SessionSetup : public testing::Test {
protected:
    SessionSetup() {
        std::construct_at(&g_gameSettings);
        BeHost();
    }
    ~SessionSetup() noexcept override { std::destroy_at(&g_gameSettings); }

    static void BeHost() {
        g_gameSettings->is_host = 1;
        g_gameSettings->multiplayer = 1;
        g_gameSettings->map_name = "\\Random";
        g_gameSettings->start_goods = 2;
        g_gameSettings->silence_choice = 5;
        g_gameSettings->ngo_timeout = 30;
        g_gameSettings->option2a = 1;
        g_gameSettings->map_file = std::make_unique<fileformats::CMapFile>(0);
        g_gameSettings->map_file->SetMemoryOnly();
        fileformats::RandomMapChunk chunk{};
        chunk.key = fileformats::ChunkKey(5, 0);
        chunk.size = sizeof(chunk);
        chunk.map_size = 448;
        chunk.symmetry = 1;
        chunk.seed = 4711;
        g_gameSettings->map_file->AddChunk(5, 0, &chunk);
        for (std::uint32_t k = 0; k < 3; ++k) {
            DirkPlayer setup;
            setup.party = k / 2;
            setup.type = k == 0 ? 1 : k == 1 ? 0 : 2;
            setup.race = k;
            setup.colour = 7 - k;
            g_gameSettings->player_setups.Append(setup);
        }
        for (std::int32_t team = 0; team < 2; ++team) {
            CTeam one(team);
            one.AddPlayerId(team == 0 ? 0 : 2);
            g_gameSettings->teams.Insert(one);
        }
        g_gameSettings->player_setups[0].player_id = 0;
        g_gameSettings->player_setups[0].id04 = kHostId;
        g_gameSettings->local_player_id = 0;
    }
    // From here on the settings are the guest's.
    static void BeGuest() {
        std::destroy_at(&g_gameSettings);
        std::construct_at(&g_gameSettings);
    }
};

TEST_F(SessionSetup, AGuestGetsTheGameAndItsPlace) {
    Session host(kHostId);
    g_gameSettings->player_setups[0].net_player = &host.player;
    host.Join(kGuestId, "Anna");
    EXPECT_EQ("Anna", g_gameSettings->player_setups[1].name);
    EXPECT_EQ(1u, g_gameSettings->player_setups[1].player_id);
    ASSERT_EQ(1u, host.player.sent.size());
    EXPECT_EQ(kGuestId, host.player.sent_to);
    EXPECT_EQ(0x19, host.player.sent[0][0]);
    EXPECT_EQ(0x13bu, host.player.sent[0].size());
    host.ReceiveSetupMessage();  // nothing came, but the places have changed
    ASSERT_EQ(2u, host.player.sent.size());
    EXPECT_EQ(0u, host.player.sent_to);
    EXPECT_EQ(0x1a, host.player.sent[1][0]);
    host.ReceiveSetupMessage();
    EXPECT_EQ(2u, host.player.sent.size());  // told once

    BeGuest();
    Session guest(kGuestId);
    guest.Join(kHostId, "Host");
    EXPECT_EQ(0u, guest.Receive(kHostId, host.player.sent[0]));
    EXPECT_FALSE(g_gameSettings->IsHost());
    EXPECT_EQ(3u, g_gameSettings->player_setups.size());
    EXPECT_EQ(2u, g_gameSettings->start_goods);
    EXPECT_EQ(5u, g_gameSettings->silence_choice);
    EXPECT_EQ(30u, g_gameSettings->ngo_timeout);
    EXPECT_EQ(1, g_gameSettings->option2a);
    EXPECT_EQ(448u, g_gameSettings->RandomMapParams().map_size);
    EXPECT_EQ(4711u, g_gameSettings->RandomMapParams().map_seed);

    EXPECT_EQ(0u, guest.Receive(kHostId, host.player.sent[1]));
    const auto& setups = g_gameSettings->player_setups;
    EXPECT_EQ("Host", setups[0].name);
    EXPECT_EQ("Me", setups[1].name);
    EXPECT_EQ(1, setups[1].is_local);
    EXPECT_EQ(1u, g_gameSettings->local_player_id);
    EXPECT_EQ(2u, setups[2].type);
    EXPECT_EQ(2u, setups[2].race);
    EXPECT_EQ(5u, setups[2].colour);
    EXPECT_EQ(2u, g_gameSettings->teams.size());
    EXPECT_EQ(0u, guest.CombinedSyncFlags());  // knows everybody the host knows
}

TEST_F(SessionSetup, WhoComesWithoutAPlaceIsThrownOut) {
    Session host(kHostId);
    host.Join(kGuestId, "Anna");
    host.player.sent.clear();
    host.Join(kOther, "Ben");
    ASSERT_EQ(1u, host.player.sent.size());
    EXPECT_EQ(kOther, host.player.sent_to);
    const Bytes message = host.player.sent[0];

    BeGuest();
    Session guest(kOther);
    guest.Join(kHostId, "Host");
    EXPECT_EQ(kGameFull, guest.Receive(kHostId, message));
}

TEST_F(SessionSetup, AfterTheStartNobodyComesIn) {
    Session host(kHostId);
    host.closed = 1;
    host.Join(kGuestId, "Anna");
    EXPECT_EQ(0u, g_gameSettings->player_setups[1].type);
    ASSERT_EQ(1u, host.player.sent.size());
    BeGuest();
    Session guest(kGuestId);
    guest.Join(kHostId, "Host");
    EXPECT_EQ(kThrownOut, guest.Receive(kHostId, host.player.sent[0]));
}

TEST_F(SessionSetup, AGuestWithoutTheMapSaysSo) {
    std::construct_at(&g_gameFolder, "no such folder/");
    g_gameSettings->map_name = "Missing.map";
    Session host(kHostId);
    host.Join(kGuestId, "Anna");
    BeGuest();
    Session guest(kGuestId);
    guest.Join(kHostId, "Host");
    EXPECT_EQ(kSetupRefused, guest.Receive(kHostId, host.player.sent.at(0)));
    std::destroy_at(&g_gameFolder);
}

TEST_F(SessionSetup, TypedKeysShowInTheOthersLine) {
    Session host(kHostId);
    host.Join(kGuestId, "Anna");
    containers::Vector<unsigned short> keys;
    for (const char16_t key : {u'H', u'o', u'\b', u'i', u'!'}) {
        keys.Append(key);
    }
    Session guest(kGuestId);
    guest.SendTypedKeys(keys);
    host.Receive(kGuestId, guest.player.sent.at(0));
    EXPECT_EQ(u"Hi!", g_gameSettings->player_setups[1].ChatLine());
    EXPECT_EQ(u"", g_gameSettings->player_setups[0].ChatLine());
}

}  // namespace
}  // namespace s3re::game::net
