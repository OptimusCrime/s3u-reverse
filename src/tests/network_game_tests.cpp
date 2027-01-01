// A whole network game of three computers (game/net/net_thread_*.cpp), without the system's network: their threads send each
// other real packets through a wire of the test's, with a clock of its own. Whatever happens on the wire, every computer must
// carry out the same commands at the same steps.

#include "game/framework/local_player.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/net_help_layout.h"
#include "game/net/net_session_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "tests/game_settings.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <deque>
#include <iterator>
#include <memory>
#include <optional>
#include <random>
#include <span>
#include <utility>
#include <vector>

namespace s3re::game::net {
namespace {

constexpr std::uint32_t kComputers = 3;
constexpr std::uint32_t kFirstId = 1000;      // of the players in the session
constexpr std::uint32_t kStepTime = 68;       // ms, a step of the game
constexpr std::uint32_t kRoundTime = 10;      // ms, of the test's clock
constexpr std::uint8_t kLogicStep = 0x20;     // logic to net: the step it is at
constexpr std::uint8_t kLogicRequest = 0x21;  // logic to net: a command of the player
constexpr std::uint8_t kCommand = 0x2a;       // any

struct Packet {
    std::uint32_t arrives;
    host::Message message;
};

// What a computer did: the step and the command's number.
using Done = std::vector<std::pair<std::uint32_t, std::uint32_t>>;

struct Wire;

class WirePlayer : public framework::CGameLocalPlayer {
public:
    ~WirePlayer() noexcept(false) override { id = 0; }  // (there is no session to take it out of)
    void Clear() override { id = 0; }
    void Send(const framework::CPlayer* to, std::span<const std::uint8_t> data) override;
    std::uint32_t GetMessageCount() override;
    std::optional<host::Message> Receive(std::size_t room) override;

    Wire* wire = nullptr;
    std::deque<Packet> inbox;
};

struct Computer {
    MessageQueue to_net{4096};
    MessageQueue to_logic{4096};
    WirePlayer player;
    NetThread thread;
    std::uint32_t step = 0;  // the game's
    std::uint32_t next_step_time = 0;
    Done done;
    bool present = true;
};

struct Wire {
    std::uint32_t now = 1000000;
    std::uint32_t delay = 30;
    std::uint32_t lost_percent = 0;
    std::mt19937 random{1};
    std::vector<Computer*> computers;
};

void WirePlayer::Send(const framework::CPlayer* to, std::span<const std::uint8_t> data) {
    for (Computer* const computer : wire->computers) {
        if (!computer->present || &computer->player == this || (to != nullptr && to != &computer->player) ||
            wire->random() % 100 < wire->lost_percent) {
            continue;
        }
        host::Message message;
        message.from = id;
        message.data.assign(data.begin(), data.end());
        computer->player.inbox.push_back({wire->now + wire->delay, std::move(message)});
    }
}

std::uint32_t WirePlayer::GetMessageCount() {
    return static_cast<std::uint32_t>(std::count_if(
        inbox.begin(), inbox.end(), [this](const Packet& packet) { return packet.arrives <= wire->now; }));
}

std::optional<host::Message> WirePlayer::Receive(std::size_t) {
    host::Message message = std::move(inbox.front().message);
    inbox.pop_front();
    return message;
}

class NetworkGame : public testing::Test {
protected:
    NetworkGame() {
        RenewGameSettings();
        session = std::make_unique<NetSession>();
        for (std::uint32_t k = 0; k < kComputers; ++k) {
            Computer& computer = *computers.emplace_back(std::make_unique<Computer>());
            computer.player.wire = &wire;
            computer.player.id = kFirstId + k;
            computer.player.session = session.get();
            wire.computers.push_back(&computer);
            session->playerIndex.Insert({computer.player.id, &computer.player});
            DirkPlayer setup;
            setup.type = 1;  // somebody at a computer
            setup.player_id = k;
            setup.net_player = &computer.player;
            setup.id04 = computer.player.id;
            g_gameSettings.player_setups.Append(setup);
            Start(computer.thread, k);
        }
    }
    ~NetworkGame() noexcept override {
        computers.clear();
        session.reset();
        RenewGameSettings();
    }

    // (as NetThread::OnStart, which needs the program's threads)
    void Start(NetThread& thread, std::uint32_t k) {
        Computer& computer = *computers[k];
        thread.SetConnections(session.get(), &computer.to_net, &computer.to_logic, 0);
        thread.InitCrcTable();
        thread.local_player = &computer.player;
        thread.local_index = k;
        thread.is_host = k == 0 ? 1 : 0;
        thread.host_index = 0;
        thread.host_player = k == 0 ? nullptr : &computers[0]->player;
        for (std::uint32_t* const counter :
             {&thread.packets_received, &thread.bytes_received, &thread.bytes_sent, &thread.bad_packets,
              &thread.bundles_sent, &thread.requests, &thread.announces, &thread.acknowledges, &thread.duplicates,
              &thread.misses, &thread.unmatched, &thread.late_ticks, &thread.tick_count}) {
            *counter = 0;
        }
        std::fill(std::begin(thread.player_active), std::end(thread.player_active), std::uint8_t{0});
        std::fill_n(std::begin(thread.player_active), kComputers, std::uint8_t{1});
        std::fill(std::begin(thread.player_marks), std::end(thread.player_marks), std::uint8_t{0});
        std::fill(std::begin(thread.player_times), std::end(thread.player_times), wire.now);
        std::fill(std::begin(thread.player_misses), std::end(thread.player_misses), 0u);
        std::fill(std::begin(thread.bad_packet_times), std::end(thread.bad_packet_times), 0u);
        thread.now = wire.now;
        thread.last_transfer = wire.now;
        thread.last_overdue = wire.now;
        thread.silence_timeout = 60000;
    }

    // The game on one computer: the commands for its next step and how far it may run, then that step.
    void RunLogic(Computer& computer) {
        if (wire.now < computer.next_step_time) {
            return;
        }
        computer.next_step_time = wire.now + kStepTime;
        const TickMessage at{kLogicStep, 0, 8, 0, computer.step};
        computer.thread.OnLogicCurrentStep(&at);
        computer.thread.step_changed = 1;
        std::uint32_t run_to = computer.step;
        std::vector<std::uint32_t> commands;
        while (computer.to_logic.count > 0) {
            const std::uint32_t head = *computer.to_logic.Pop();
            std::vector<std::uint32_t> body((head >> 16 & 0xff) / 4 - 1);
            for (std::uint32_t& word : body) {
                word = *computer.to_logic.Pop();
            }
            if ((head & 0xff) == 1) {
                commands.push_back(body[0]);
            } else if ((head & 0xff) == 2) {
                run_to = body[0];
            }
        }
        if (run_to > computer.step) {
            ++computer.step;
            for (const std::uint32_t command : commands) {
                computer.done.emplace_back(computer.step, command);
            }
        } else {
            EXPECT_TRUE(commands.empty()) << "commands for a step that may not run";
        }
    }

    // NetThread::Step with the test's clock.
    void RunNet(std::uint32_t k) {
        NetThread& thread = computers[k]->thread;
        g_gameSettings.is_host = k == host ? 1 : 0;  // (the settings are every computer's own)
        thread.now = wire.now;
        thread.ReceivePackets();
        thread.ProcessLogicMessages();
        thread.ReportSilentPlayers();
        thread.UpdatePlayerPresence();
        const auto since = static_cast<std::int32_t>(thread.now - thread.last_transfer);
        if ((since >= thread.transfer_interval || (thread.step_changed != 0 && since >= thread.transfer_min)) &&
            (thread.is_host != 0 || thread.host_player != nullptr)) {
            thread.SendStepMessages();
            thread.last_transfer = thread.now;
        }
        thread.step_changed = 0;
    }

    void GiveCommand(std::uint32_t k) {
        const std::uint32_t message[] = {0x00080000u | kCommand << 8 | kLogicRequest, ++commands};
        computers[k]->to_net.Push(message, 2, false);
    }

    // Lets the game run; now and then somebody gives a command, if `playing`.
    void Run(std::uint32_t milliseconds, bool playing) {
        for (const std::uint32_t end = wire.now + milliseconds; wire.now < end; wire.now += kRoundTime) {
            for (std::uint32_t k = 0; k < kComputers; ++k) {
                if (!computers[k]->present) {
                    continue;
                }
                if (playing && wire.random() % 40 == 0) {
                    GiveCommand(k);
                }
                RunLogic(*computers[k]);
                RunNet(k);
            }
        }
    }

    // The player's computer is gone, as the session tells all others.
    void Leave(std::uint32_t k) {
        computers[k]->present = false;
        g_gameSettings.player_setups[k].type = 0;
        g_gameSettings.player_setups[k].player_id = 0xffffffff;
    }

    void ExpectTheSameGame(std::uint32_t a, std::uint32_t b) const {
        EXPECT_EQ(computers[a]->done, computers[b]->done);
    }

    Wire wire;
    std::unique_ptr<NetSession> session;
    std::vector<std::unique_ptr<Computer>> computers;
    std::uint32_t host = 0;
    std::uint32_t commands = 0;  // given so far; each one's number
};

TEST_F(NetworkGame, EveryoneDoesTheSameAtTheSameSteps) {
    Run(60000, true);
    Run(3000, false);
    EXPECT_GT(commands, 300u);
    EXPECT_EQ(commands, computers[0]->done.size());
    ExpectTheSameGame(0, 1);
    ExpectTheSameGame(0, 2);
    EXPECT_GT(computers[0]->step, 63000 / kStepTime * 9 / 10);  // and hardly ever had to wait
    EXPECT_EQ(0u, computers[0]->thread.pending.size());
    EXPECT_EQ(0u, computers[1]->thread.outgoing.size());
    EXPECT_EQ(0u, computers[1]->thread.bad_packets);
}

TEST_F(NetworkGame, LostPacketsChangeNothing) {
    wire.lost_percent = 40;
    Run(60000, true);
    wire.lost_percent = 0;
    Run(10000, false);
    EXPECT_EQ(commands, computers[0]->done.size());  // each one once
    ExpectTheSameGame(0, 1);
    ExpectTheSameGame(0, 2);
}

TEST_F(NetworkGame, ADamagedPacketIsNotRead) {
    Run(1000, false);
    computers[0]->player.inbox.clear();
    host::Message message;
    message.from = kFirstId + 1;
    message.data = {1, 2, 3, 4, 0x20, 0, 8, 1, 0xff, 0, 0, 0};  // "I am at step 255" with a wrong sum
    computers[0]->player.inbox.push_back({wire.now, std::move(message)});
    computers[0]->thread.now = wire.now;
    const std::uint32_t step = computers[0]->thread.player_steps[1];
    computers[0]->thread.ReceivePackets();
    EXPECT_EQ(1u, computers[0]->thread.bad_packets);
    EXPECT_EQ(step, computers[0]->thread.player_steps[1]);
}

TEST_F(NetworkGame, ItGoesOnWithoutAPlayer) {
    Run(20000, true);
    Leave(2);
    Run(20000, true);
    Run(3000, false);
    EXPECT_GT(computers[0]->step, 43000 / kStepTime * 9 / 10);
    ExpectTheSameGame(0, 1);
}

// The host goes: another computer takes its place, all tell it how far they may run, and what wasn't planned for sure is asked
// for again.
TEST_F(NetworkGame, ItGoesOnWithoutTheHost) {
    Run(20000, true);
    Leave(0);
    host = 1;
    const auto before = computers[1]->step;
    Run(20000, true);
    Run(3000, false);
    EXPECT_EQ(1, computers[1]->thread.is_host);
    EXPECT_EQ(1u, computers[2]->thread.host_index);
    EXPECT_GT(computers[1]->step, before + 23000 / kStepTime * 9 / 10);
    ExpectTheSameGame(1, 2);
    EXPECT_EQ(0u, computers[2]->thread.outgoing.size());
}

}  // namespace
}  // namespace s3re::game::net
