// The menus' network thread (net/menu_net_thread_sessions.cpp, _leave.cpp): the lists of games and players it keeps for
// the dialogs, and how it leaves a session. The games are on this computer's own address (127.0.0.1).

#include "game/framework/local_player.h"
#include "game/framework/network_error.h"
#include "game/globals.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "host/network_session.h"
#include "system/program.h"
#include "tests/game_settings.h"
#include "tests/game_tables.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <thread>

namespace s3re::game {
namespace {

using framework::CRunningSession;
using framework::Guid;
using framework::NetworkError;

constexpr std::uint32_t kTextError = 0x90010;   // raw-ok: text ids
constexpr std::uint32_t kTextLost = 0x90012;    // raw-ok
constexpr std::uint32_t kTextListed = 0x90013;  // raw-ok

// Every session of this process stays on this computer.
void StayOnThisComputer() {
#ifdef _WIN32
    _putenv_s("S3RE_NETWORK_LOOPBACK", "1");
#else
    setenv("S3RE_NETWORK_LOOPBACK", "1", 1);
#endif
}

class MenuNetwork : public testing::Test {
protected:
    MenuNetwork() {
        StayOnThisComputer();
        RenewGameSettings();
        Guid application{};  // (so that no other game is found)
        NewUniqueNumber(&application);
        SetTable(g_applicationGuid, 0, {application});
        session_ = std::make_unique<net::NetSession>();
        shared_ = std::make_unique<MenuSharedData>(nullptr, nullptr);
        thread_ = std::make_unique<menus::CNetThread>(session_.get(), shared_.get());
        game_.application = application;
        game_.name = "The game";
        game_.max_players = 4;
    }
    ~MenuNetwork() noexcept override {
        thread_.reset();
        shared_.reset();
        session_.reset();
        SetTable(g_applicationGuid, 0, {Guid{}});
        RenewGameSettings();
    }

    void SetUp() override { ASSERT_TRUE(host::NetworkOptionsOfLauncher().loopback_only); }

    void SetState(MenuNetState state) const {
        shared_->net_state = static_cast<std::int32_t>(state);
        shared_->requested_state = static_cast<std::int32_t>(state);
    }
    MenuNetState State() const { return static_cast<MenuNetState>(shared_->net_state); }
    MenuNetState Requested() const { return static_cast<MenuNetState>(shared_->requested_state); }

    // Refreshes the lists until it is so, for a few seconds.
    bool RefreshUntil(const std::function<bool()>& condition) const {
        const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(15);
        while (std::chrono::steady_clock::now() < end) {
            thread_->RefreshSessionLists();
            if (condition()) {
                return true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        return false;
    }
    // Another computer's game with one player.
    std::unique_ptr<host::NetworkSession> OtherGame() const {
        auto other = std::make_unique<host::NetworkSession>("", host::NetworkOptions{.loopback_only = true});
        other->Host(game_, "");
        other->CreatePlayer("Other", "", {}, nullptr);
        return other;
    }

    CRunningSession game_;
    std::unique_ptr<net::NetSession> session_;
    std::unique_ptr<MenuSharedData> shared_;
    std::unique_ptr<menus::CNetThread> thread_;
};

TEST_F(MenuNetwork, TheOpenGamesAreListed) {
    const auto other = OtherGame();
    session_->Connect("");
    SetState(MenuNetState::kConnectionOpen);
    ASSERT_TRUE(RefreshUntil([&] { return shared_->sessions.size() == 1; }));
    EXPECT_EQ(shared_->sessions[0].name, "The game");
    EXPECT_EQ(shared_->last_error, NetworkError::kNone);
    EXPECT_EQ(shared_->status_text, kTextListed);
    EXPECT_EQ(shared_->players.size(), 0u);  // no game is chosen
    EXPECT_EQ(State(), MenuNetState::kConnectionOpen);
}

TEST_F(MenuNetwork, OfflineNothingIsLookedFor) {
    const auto other = OtherGame();
    session_->Connect("");
    SetState(MenuNetState::kIdle);
    EXPECT_FALSE(shared_->error_flag);
    thread_->RefreshSessionLists();
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    thread_->RefreshSessionLists();
    EXPECT_EQ(shared_->sessions.size(), 0u);
    EXPECT_EQ(State(), MenuNetState::kIdle);
}

TEST_F(MenuNetwork, TheChosenGamesPlayersAreListedUntilItIsGone) {
    auto other = OtherGame();
    session_->Connect("");
    SetState(MenuNetState::kConnectionOpen);
    ASSERT_TRUE(RefreshUntil([&] { return shared_->sessions.size() == 1; }));
    shared_->session = shared_->sessions[0];
    SetState(MenuNetState::kSessionSelected);
    ASSERT_TRUE(RefreshUntil([&] { return shared_->players.size() == 1; }));
    EXPECT_EQ(shared_->players[0]->player_name, "Other");
    EXPECT_EQ(State(), MenuNetState::kSessionSelected);

    other->Close();
    ASSERT_TRUE(RefreshUntil([&] { return State() != MenuNetState::kSessionSelected; }));
    EXPECT_EQ(State(), MenuNetState::kConnectionOpen);
    EXPECT_TRUE(shared_->session.IsNone());
    EXPECT_EQ(shared_->last_error, NetworkError::kSessionLost);
    EXPECT_EQ(shared_->status_text, kTextLost);
    thread_->RefreshSessionLists();
    EXPECT_EQ(shared_->players.size(), 0u);
}

TEST_F(MenuNetwork, AFailedSearchGoesBackToTheStartWithItsError) {
    SetState(MenuNetState::kConnectionOpen);  // (without a connection)
    thread_->RefreshSessionLists();
    EXPECT_EQ(State(), MenuNetState::kIdle);
    EXPECT_EQ(Requested(), MenuNetState::kIdle);
    EXPECT_TRUE(shared_->error_flag);
    EXPECT_EQ(shared_->last_error, NetworkError::kNotConnected);
    EXPECT_EQ(shared_->status_text, kTextError);
    EXPECT_EQ(shared_->sessions.size(), 0u);
}

// Our own game with its player, as the thread leaves it after creating one.
class OwnGame : public MenuNetwork {
protected:
    ~OwnGame() noexcept override = default;

    void SetUp() override {
        MenuNetwork::SetUp();
        session_->Connect("");
        session_->Host(game_, "");
        const std::string name = "Me";
        std::string text;
        auto* const player = session_->CreateLocalPlayer(&name, 0, &text);
        thread_->local_player = player;
        thread_->waits.Append(framework::CLocalPlayer::WaitableOf(player));
        shared_->local_player = player;
        shared_->players = session_->Players();
        SetState(MenuNetState::kConnected);
        ASSERT_EQ(shared_->players.size(), 1u);
    }
};

TEST_F(OwnGame, LeavingItForgetsThePlayerAndClosesTheGame) {
    host::NetworkSession guest("", {.loopback_only = true});
    const Guid instance = session_->GetSessionDesc().instance;
    guest.Join(game_.application, instance, "");
    ASSERT_EQ(guest.Players().size(), 1u);

    thread_->LeaveSession(static_cast<std::uint32_t>(MenuNetState::kConnectionOpen), true);

    EXPECT_EQ(State(), MenuNetState::kConnectionOpen);
    EXPECT_EQ(Requested(), MenuNetState::kConnectionOpen);
    EXPECT_EQ(thread_->waits.size(), 0u);
    EXPECT_EQ(thread_->local_player, nullptr);
    EXPECT_EQ(shared_->local_player, nullptr);
    EXPECT_EQ(shared_->players.size(), 0u);
    EXPECT_EQ(shared_->last_error, NetworkError::kNone);
    EXPECT_EQ(shared_->status_text, kTextListed);
    EXPECT_EQ(shared_->busy, 0);
    EXPECT_EQ(session_->Players().size(), 0u);
    for (int i = 0; i < 500 && !guest.Players().empty(); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    EXPECT_EQ(guest.Players().size(), 0u);  // the others saw us go
}

TEST_F(OwnGame, AnotherRequestMeanwhileIsKept) {
    shared_->requested_state = static_cast<std::int32_t>(MenuNetState::kCreate);
    thread_->LeaveSession(static_cast<std::uint32_t>(MenuNetState::kIdle), false);
    EXPECT_EQ(State(), MenuNetState::kIdle);
    EXPECT_EQ(Requested(), MenuNetState::kCreate);
    EXPECT_FALSE(shared_->IsRequestSuperseded());
}

// A session that counts how often each of the other players' records is deleted.
class CountingSession : public framework::CGameNetSession {
public:
    using CGameNetSession::CGameNetSession;
    ~CountingSession() noexcept override = default;

    framework::CPlayer* CreateRemotePlayer(const host::Player& player) override { return new Record(player, deleted); }

    std::map<std::uint32_t, int> deleted;

private:
    struct Record : framework::CRemotePlayer {
        Record(const host::Player& player, std::map<std::uint32_t, int>& counts)
            : CRemotePlayer(player), deleted(counts), number(player.id) {}
        ~Record() noexcept override { ++deleted[number]; }

        std::map<std::uint32_t, int>& deleted;
        std::uint32_t number;
    };
};

// The local player takes itself out of the index while the records are deleted.
TEST_F(MenuNetwork, ClosingDeletesEveryPlayerOnce) {
    CountingSession session(game_.application);
    session.Connect("");
    session.Host(game_, "");
    auto* const local = new framework::CGameLocalPlayer;
    local->SetSession(&session);
    local->Create("Me", "", {});
    const std::uint32_t id = local->id;
    for (const std::uint32_t other : {id - 1, id + 1, id + 2, id + 3}) {
        session.OnCreatePlayer({.id = other, .short_name = "Other", .long_name = "", .data = {}});
    }
    ASSERT_EQ(session.playerIndex.size(), 5u);

    session.DPClose();

    EXPECT_EQ(session.playerIndex.size(), 0u);
    const std::map<std::uint32_t, int> once{{id - 1, 1}, {id + 1, 1}, {id + 2, 1}, {id + 3, 1}};
    EXPECT_EQ(session.deleted, once);
}

}  // namespace
}  // namespace s3re::game
