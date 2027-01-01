// The network game's lockstep (game/net/net_thread_*.cpp): a command is requested from the host, announced for a step that
// every computer can still reach, acknowledged, and executed by all at that step. Without a connection: the messages are
// handed to the thread as if they had come.

#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/net_help_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/ui/game_settings_layout.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <vector>

namespace s3re::game {

// net_thread_command_message.cpp, net_thread_request.cpp, net_thread_announce.cpp
std::uint32_t CNetThread_OnLogicRequest(net::NetThread* self, const std::uint8_t* message);
std::uint32_t CNetThread_OnNetRequest(net::NetThread* self, const std::uint8_t* message, std::uint32_t player);
std::uint32_t CNetThread_OnNetAnnounce(net::NetThread* self, const std::uint8_t* packet);

namespace net {
namespace {

using Bytes = std::vector<std::uint8_t>;

constexpr std::uint32_t kNetworkPlayer = 1;  // DirkPlayer::type
constexpr std::uint8_t kCommand = 0x2a;      // any

// Three players at their computers; this is player 0's.
class Lockstep : public testing::Test {
protected:
    Lockstep() {
        std::construct_at(&g_gameSettings);
        thread.from_net_queue = &to_logic;
        thread.now = 100000;
        thread.step_changed = 0;
        for (std::uint32_t* const counter :
             {&thread.requests, &thread.announces, &thread.acknowledges, &thread.duplicates, &thread.misses,
              &thread.unmatched, &thread.late_ticks, &thread.tick_count}) {
            *counter = 0;
        }
        std::fill(std::begin(thread.player_active), std::end(thread.player_active), std::uint8_t{0});
        std::fill(std::begin(thread.player_times), std::end(thread.player_times), thread.now);
        std::fill(std::begin(thread.player_misses), std::end(thread.player_misses), 0u);
        for (std::uint32_t id = 0; id < 3; ++id) {
            DirkPlayer player;
            player.type = kNetworkPlayer;
            player.player_id = id;
            g_gameSettings->player_setups.Append(player);
            thread.player_active[id] = 1;
        }
        thread.local_index = 0;
        thread.last_overdue = thread.now;
    }
    ~Lockstep() noexcept override { std::destroy_at(&g_gameSettings); }

    void BeHost() {
        thread.is_host = 1;
        thread.host_index = 0;
    }
    void BeGuestOf(std::uint32_t host) {
        thread.is_host = 0;
        thread.host_index = host;
    }
    void SetSteps(std::uint32_t a, std::uint32_t b, std::uint32_t c) {
        thread.player_steps[0] = a;
        thread.player_steps[1] = b;
        thread.player_steps[2] = c;
    }
    // The local player gives a command with four bytes of contents.
    void GiveCommand(std::uint8_t contents) {
        const std::uint8_t message[] = {0x21, kCommand, 8, 0, contents, 0, 0, 0};
        CNetThread_OnLogicRequest(&thread, message);
    }
    // What the host sends round for a command: its sender and number, the step, the contents from byte 12 on.
    static Bytes Announce(std::uint8_t sender, std::uint8_t sequence, std::uint8_t step, std::uint8_t contents) {
        return {0x12, kCommand, 16, 0, sender, sequence, step, 0, 0, 0, 0, 0, contents, 0, 0, 0};
    }
    void Acknowledge(std::uint8_t sender, std::uint8_t sequence, std::uint32_t by) {
        const std::uint8_t message[] = {0x13, 0, 8, 0, sender, sequence, 0, 0};
        thread.OnNetAcknowledge(message, by);
    }
    std::vector<std::uint32_t> ToLogic() {
        std::vector<std::uint32_t> words;
        while (to_logic.count > 0) {
            words.push_back(*to_logic.Pop());
        }
        return words;
    }

    MessageQueue to_logic{1024};
    NetThread thread;
};

// ---------------------------------------------------------------- the host

TEST_F(Lockstep, TheHostPlansACommandForAStepEverybodyCanReach) {
    BeHost();
    SetSteps(50, 40, 45);
    thread.last_step = 42;
    thread.ping_steps22c = 7;
    GiveCommand(0x77);  // the slowest is at 40, 7 steps ahead is 47
    ASSERT_EQ(1u, thread.pending.size());
    const std::uint8_t* const announce = thread.pending[0].data.get();
    EXPECT_EQ(Announce(0, 0, 47, 0x77)[0], announce[0]);
    EXPECT_EQ(kCommand, announce[1]);
    EXPECT_EQ(16, announce[2]);
    EXPECT_EQ(47, announce[6]);
    EXPECT_EQ(0x77, announce[12]);
    ASSERT_NE(nullptr, thread.execute_types.Find(47));

    thread.last_step = 60;  // the others may already be told to run to 60: not before 61
    GiveCommand(0x78);
    ASSERT_EQ(2u, thread.pending.size());
    EXPECT_EQ(61, thread.pending[1].data[6]);
    EXPECT_EQ(1, thread.pending[1].data[5]);  // the next number
}

TEST_F(Lockstep, AnAnnounceIsSentUntilEverybodyHasIt) {
    BeHost();
    SetSteps(10, 10, 10);
    GiveCommand(1);
    thread.now += 80;
    Acknowledge(0, 0, 1);
    EXPECT_EQ(1u, thread.pending.size());
    EXPECT_EQ(80u, thread.average_ping[1]);  // the time it took
    Acknowledge(0, 0, 1);                    // twice, as every packet is sent twice: measured once
    EXPECT_EQ(1u, thread.ping_count[1]);
    Acknowledge(0, 9, 2);  // another number
    EXPECT_EQ(1u, thread.unmatched);
    Acknowledge(0, 0, 2);
    EXPECT_EQ(0u, thread.pending.size());
}

TEST_F(Lockstep, ARepeatedRequestIsAnnouncedOnce) {
    BeHost();
    SetSteps(10, 10, 10);
    const std::uint8_t request[] = {0x21, kCommand, 12, 0, 2, 5, 0, 0, 0x33, 0, 0, 0};
    CNetThread_OnNetRequest(&thread, request, 2);
    CNetThread_OnNetRequest(&thread, request, 2);
    EXPECT_EQ(1u, thread.pending.size());
    EXPECT_EQ(1u, thread.duplicates);
}

TEST_F(Lockstep, PlayersWhoLeftHoldNobodyUp) {
    SetSteps(50, 20, 45);
    EXPECT_EQ(20u, thread.MinActivePlayerStep());
    thread.player_active[1] = 0;
    EXPECT_EQ(45u, thread.MinActivePlayerStep());
    thread.player_active[0] = thread.player_active[2] = 0;
    EXPECT_EQ(0xffffffffu, thread.MinActivePlayerStep());
}

TEST_F(Lockstep, SilentPlayersAreReportedOncePerTimeout) {
    BeHost();
    thread.silence_timeout = 20000;
    thread.player_times[2] = thread.now - 20001;
    thread.player_times[1] = thread.now - 20000;  // just in time
    thread.ReportSilentPlayers();
    EXPECT_EQ((std::vector<std::uint32_t>{0x00080203, 20001}), ToLogic());  // type 3, player 2, 8 bytes
    thread.now += 20000;
    thread.player_times[1] = thread.now;
    thread.ReportSilentPlayers();
    EXPECT_TRUE(ToLogic().empty());
    thread.now += 1;
    thread.ReportSilentPlayers();
    EXPECT_EQ((std::vector<std::uint32_t>{0x00080203, 40002}), ToLogic());
}

// Somebody may send and yet not get anything: an announce without answer for ten seconds more than the timeout counts too.
TEST_F(Lockstep, APlayerWhoDoesNotAcknowledgeIsSilentToo) {
    BeHost();
    SetSteps(10, 10, 10);
    thread.silence_timeout = 20000;
    GiveCommand(1);
    Acknowledge(0, 0, 1);
    thread.now += 30000;
    std::fill(std::begin(thread.player_times), std::end(thread.player_times), thread.now);
    thread.ReportSilentPlayers();
    EXPECT_TRUE(ToLogic().empty());
    thread.now += 1;
    thread.ReportSilentPlayers();
    EXPECT_EQ((std::vector<std::uint32_t>{0x00080203, 1}), ToLogic());
}

TEST_F(Lockstep, AnOverduePlayerIsNoticedEveryFiveSeconds) {
    BeHost();
    thread.now += 5001;
    EXPECT_TRUE(thread.CheckPlayersOverdue());
    EXPECT_FALSE(thread.CheckPlayersOverdue());
    thread.now += 5000;
    EXPECT_FALSE(thread.CheckPlayersOverdue());
    thread.now += 1;
    EXPECT_TRUE(thread.CheckPlayersOverdue());
    // With everybody there it still happens every half a minute.
    const auto everybodyIsThere = [&] {
        std::fill(std::begin(thread.player_times), std::end(thread.player_times), thread.now);
    };
    thread.now += 29999;
    everybodyIsThere();
    EXPECT_FALSE(thread.CheckPlayersOverdue());
    thread.now += 1;
    everybodyIsThere();
    EXPECT_TRUE(thread.CheckPlayersOverdue());
}

// ---------------------------------------------------------------- a guest

TEST_F(Lockstep, AGuestsCommandGoesToTheHostAndComesBack) {
    BeGuestOf(1);
    thread.last_step = 10;
    GiveCommand(0x55);
    ASSERT_EQ(1u, thread.outgoing.size());
    const Bytes request(thread.outgoing[0].packet.get(), thread.outgoing[0].packet.get() + 12);
    EXPECT_EQ((Bytes{0x21, kCommand, 12, 0, 0, 0}), Bytes(request.begin(), request.begin() + 6));
    EXPECT_EQ(0x55, request[8]);
    EXPECT_EQ(0u, thread.execute_types.size());  // not before the host says when

    thread.now += 120;
    CNetThread_OnNetAnnounce(&thread, Announce(0, 0, 14, 0x55).data());
    EXPECT_EQ(0u, thread.outgoing.size());
    EXPECT_EQ(1u, thread.requests_sorted.size());  // kept until the step is sure
    EXPECT_EQ(120u, thread.average_ping[1]);
    ASSERT_EQ(1u, thread.acknowledge_vector.size());
    const std::uint8_t* const acknowledge = thread.acknowledge_vector[0].packet.get();
    EXPECT_EQ(0x13, acknowledge[0]);
    EXPECT_EQ(8, acknowledge[2]);
    EXPECT_EQ(0, acknowledge[4]);
    EXPECT_EQ(0, acknowledge[5]);

    // The acknowledge is repeated until the host lets the game run to that step: then it has it.
    const ExecuteToMessage before{{0x11, 0, 8, 0}, 13};
    thread.OnNetExecuteTo(&before);
    EXPECT_EQ(1u, thread.acknowledge_vector.size());
    const ExecuteToMessage reached{{0x11, 0, 8, 0}, 14};
    thread.OnNetExecuteTo(&reached);
    EXPECT_EQ(0u, thread.acknowledge_vector.size());
    EXPECT_EQ(0u, thread.requests_sorted.size());
    thread.OnNetExecuteTo(&before);  // late: the game doesn't go back
    EXPECT_EQ(14u, thread.last_step);
}

TEST_F(Lockstep, CommandsReachTheLogicAtTheirStepInTheSameOrderEverywhere) {
    BeGuestOf(1);
    thread.last_step = 20;
    thread.playing = 0;
    CNetThread_OnNetAnnounce(&thread, Announce(2, 1, 12, 0xc1).data());
    CNetThread_OnNetAnnounce(&thread, Announce(1, 4, 12, 0xb4).data());
    CNetThread_OnNetAnnounce(&thread, Announce(1, 3, 12, 0xb3).data());
    CNetThread_OnNetAnnounce(&thread, Announce(1, 3, 12, 0xb3).data());  // repeated
    EXPECT_EQ(1u, thread.misses);

    const TickMessage at10{0x20, 0, 8, 0, 10};
    thread.OnLogicCurrentStep(&at10);
    const std::uint32_t done = 0x01080002;  // type 2, 8 bytes: run on to ...
    EXPECT_EQ((std::vector<std::uint32_t>{done, 20}), ToLogic());
    const TickMessage at11{0x20, 0, 8, 0, 11};
    thread.OnLogicCurrentStep(&at11);
    const std::uint32_t command = 0x00080001 | kCommand << 8;  // type 1, the command, 8 bytes
    EXPECT_EQ((std::vector<std::uint32_t>{command, 0xb3, command, 0xb4, command, 0xc1, done, 20}), ToLogic());
    EXPECT_EQ(nullptr, thread.execute_types.Find(12));
    EXPECT_EQ(11u, thread.player_steps[0]);
}

// After a change of hosts the new one says from which step on everything is planned anew.
TEST_F(Lockstep, WhatTheOldHostPlannedIsAskedForAgain) {
    BeGuestOf(1);
    thread.last_step = 10;
    GiveCommand(0x55);
    CNetThread_OnNetAnnounce(&thread, Announce(0, 0, 14, 0x55).data());
    CNetThread_OnNetAnnounce(&thread, Announce(2, 0, 12, 0x66).data());
    thread.ttp_refused = 1;
    CNetThread_OnNetAnnounce(&thread, Announce(2, 1, 12, 0x67).data());  // the old host's are not taken now
    const ExecuteToMessage message{{0x15, 0, 8, 0}, 12};
    thread.CorrectExecuteTo(&message);
    EXPECT_EQ(0, thread.ttp_refused);
    EXPECT_EQ(12u, thread.last_step);
    ASSERT_NE(nullptr, thread.execute_types.Find(12));
    EXPECT_EQ(1u, thread.execute_types.Find(12)->size());
    EXPECT_EQ(nullptr, thread.execute_types.Find(14));
    ASSERT_EQ(1u, thread.outgoing.size());  // ours was for step 14
    EXPECT_EQ(0x55, thread.outgoing[0].packet[8]);
    EXPECT_EQ(0u, thread.acknowledge_vector.size());
}

// ---------------------------------------------------------------- the times

// Below ten measurements the plain average, then that of the last ten in size without the two longest (0x46ec90).
TEST_F(Lockstep, ThePingIsATrimmedAverage) {
    BeHost();
    thread.OnPingTimeReceived(1, 100);
    thread.OnPingTimeReceived(1, 201);
    EXPECT_EQ(150u, thread.average_ping[1]);
    for (const std::uint32_t ping : {90u, 20u, 110u, 30u, 70u, 120u, 50u, 10u, 60u, 40u, 100u, 80u}) {
        thread.OnPingTimeReceived(2, ping);
    }
    EXPECT_EQ(65u, thread.average_ping[2]);  // 30 to 100
    EXPECT_EQ(150u, thread.ping);            // the slowest player's counts
}

TEST_F(Lockstep, OnlyTheLastThirtyPingsCount) {
    BeHost();
    for (int i = 0; i < 30; ++i) {
        thread.OnPingTimeReceived(1, 900);
    }
    for (int i = 0; i < 20; ++i) {
        thread.OnPingTimeReceived(1, 40);
    }
    EXPECT_EQ(900u, thread.average_ping[1]);  // ten of them are still there, and the longest ten count
    for (int i = 0; i < 10; ++i) {
        thread.OnPingTimeReceived(1, 40);
    }
    EXPECT_EQ(40u, thread.average_ping[1]);
    EXPECT_EQ(30u * 40u, thread.ping_sum[1]);
}

// Steps of 68 ms: 2.5 and 2.4 times the ping ahead, 500 ms at least, 7000 and 6500 at most; transfers every 0.7 pings, between
// 150 and 1000 ms (0x46f100). The 0.7 is a `float` just below, so 1000 ms give 699.
TEST_F(Lockstep, TheLeadFollowsThePing) {
    struct Case {
        std::uint32_t ping;
        std::int32_t longLead, shortLead, interval, shortest;
    };
    for (const Case& c : {Case{20, 7, 7, 150, 20}, Case{1000, 36, 35, 699, 100}, Case{5000, 102, 95, 1000, 100}}) {
        thread.ping = c.ping;
        thread.SetTimesFromPing();
        EXPECT_EQ(c.longLead, thread.ping_steps22c) << c.ping;
        EXPECT_EQ(c.shortLead, thread.ping_steps228) << c.ping;
        EXPECT_EQ(c.interval, thread.transfer_interval) << c.ping;
        EXPECT_EQ(c.shortest, thread.transfer_min) << c.ping;
    }
}

}  // namespace
}  // namespace net
}  // namespace s3re::game
