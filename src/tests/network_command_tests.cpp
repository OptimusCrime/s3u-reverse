// The commands with which the computers of a network game watch each other (logic/commands/execute_commands_net.cpp; their
// contents: re/execute_commands.md), and the list of players that a game's host sends round.

#include "game/enums/commands.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/logic/commands/execute_commands.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/net_session_layout.h"
#include "game/ui/game_settings_layout.h"
#include "tests/job_world.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

namespace s3re::game {
namespace {

using commands::FrameLocals;
using Bytes = std::vector<std::uint8_t>;

class NetworkCommands : public JobWorld {
protected:
    NetworkCommands() {
        std::construct_at(&g_gameSettings);
        g_gameSettings->player_setups.Append(DirkPlayer());
        g_gameSettings->player_setups.Append(DirkPlayer());
        g_gameSettings->player_setups.Append(DirkPlayer());
        g_gameSettings->player_setups[2].name = "Anna";
        thread.world.reset(world.get());
        thread.toNet = &toNet_;
        thread.message_count = 20;
        thread.ClearMessages();
        world->local_player = kPlayer;
        world->players[kPlayer].active = 1;
        world->players[kEnemy].active = 1;
        world->players[kEnemy].net_slot = 9;
        g_gameTick = 5000;
        g_simulationPaused = 0;
        std::memset(&g_syncChecksums.get(), 0, sizeof(g_syncChecksums.get()));

        // every text of group 8 is its number; those about a player name them
        auto* const table = reinterpret_cast<gfx::TextTable*>(table_.data());
        table->textsPerLanguage = kTexts;
        for (std::uint32_t text = 0; text < kTexts; ++text) {
            table->offsets[text] = 8 * text;
            const bool named = text == 0x114 || text == 0x116 || text == 0x117;
            std::snprintf(file_.data() + 8 * text, 8, named ? "%x %%s" : "%x", text);
        }
        graphics_.textTables[8] = table;
        graphics_.views[8] = reinterpret_cast<std::uint8_t*>(file_.data());
        before_ = g_gfxData.get();
        g_gfxData = &graphics_;
    }
    ~NetworkCommands() noexcept override {
        g_gfxData = before_;
        graphics_.views[8] = nullptr;  // (nothing to unmap)
        static_cast<void>(thread.world.release());
        thread.toNet = nullptr;
        g_simulationPaused = 0;
        std::destroy_at(&g_gameSettings);
    }

    void Give(void (&command)(commands::Run&), std::initializer_list<std::uint8_t> contents, std::uint8_t id = 0) {
        FrameLocals frame{};
        frame.message.bytes[1] = id;
        std::copy(contents.begin(), contents.end(), frame.message.bytes + 4);
        commands::Run run{&thread, &frame};
        command(run);
    }
    // The answer, {0x21, id, 8, 0, player ...}: id and player.
    Bytes Answer() {
        if (toNet_.count == 0) {
            return {};
        }
        Bytes bytes(8);
        std::memcpy(bytes.data(), toNet_.Pop(), 4);
        std::memcpy(bytes.data() + 4, toNet_.Pop(), 4);
        return {bytes[1], bytes[4]};
    }
    std::vector<std::u16string> Shown() const {
        std::vector<std::u16string> lines;
        for (std::int32_t at = thread.message_count - 1; at > thread.message_index; --at) {
            lines.push_back(thread.messages[at].text);
        }
        return lines;
    }

    CLogicThread thread;

private:
    static constexpr std::uint16_t kTexts = 0x200;
    std::vector<std::uint32_t> table_ = std::vector<std::uint32_t>(3 + kTexts);
    std::vector<char> file_ = std::vector<char>(std::size_t{8} * kTexts);
    gfx::CGraphicsData graphics_;
    gfx::CGraphicsData* before_ = nullptr;
    MessageQueue toNet_{64};
};

constexpr std::uint8_t Byte(CommandId id) { return static_cast<std::uint8_t>(id); }
using Lines = std::vector<std::u16string>;

// --- the checksums

class Checksums : public NetworkCommands {
protected:
    // Player `player` has this fourth checksum at step `step`. (The fourth is the one without records of its own to
    // write into a file when it differs.)
    void Check(std::uint8_t player, std::uint8_t fourth, std::uint8_t step) {
        Give(commands::SyncCheck, {player, 0,  //
                                   0,      0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 1, fourth,
                                   0,      0, 0, 5, 0, 0, 0, 6, 0, 0, 0, 7, 0, 0, 0, step});
    }
    static std::uint32_t Kept(std::uint32_t player, std::uint32_t kind) {
        return (&g_syncChecksums[0][0])[player * 8 + kind];
    }
};

TEST_F(Checksums, TheNewestAreKept) {
    Check(2, 4, 10);
    EXPECT_EQ(1u, Kept(2, 0));
    EXPECT_EQ(0x104u, Kept(2, 3));
    EXPECT_EQ(10u, Kept(2, 7));
    Check(2, 5, 9);  // late
    EXPECT_EQ(0x104u, Kept(2, 3));
    Check(2, 5, 11);
    EXPECT_EQ(0x105u, Kept(2, 3));
    EXPECT_EQ(0, g_simulationPaused);
}

TEST_F(Checksums, ADifferenceAtTheSameStepStopsTheGame) {
    Check(2, 4, 10);
    Check(2, 4, 10);
    EXPECT_EQ(0, g_simulationPaused);
    Check(3, 5, 10);  // another player's are kept apart
    EXPECT_EQ(0, g_simulationPaused);
    Check(2, 5, 10);
    EXPECT_EQ(1, g_simulationPaused);
    Check(2, 6, 10);  // once
    EXPECT_EQ(1, g_simulationPaused);
}

TEST_F(NetworkCommands, AnotherRandomNumberIsADesync) {
    g_syncRandomHistory[7] = 0x0304;
    Give(commands::SyncRandomCheck, {0, 7, 3, 4, kEnemy});
    EXPECT_EQ(0, thread.desync_detected);
    Give(commands::SyncRandomCheck, {0, 7, 3, 5, kPlayer});  // our own
    EXPECT_EQ(0, thread.desync_detected);
    Give(commands::SyncRandomCheck, {0, 7, 3, 5, kEnemy});
    EXPECT_EQ(1, thread.desync_detected);
    EXPECT_EQ((Lines{u"129"}), Shown());
}

// --- saving together

TEST_F(NetworkCommands, OnlyTheAskingComputerStartsTheSave) {
    Give(commands::SaveAllowed, {kEnemy});
    EXPECT_EQ(Bytes{}, Answer());
    EXPECT_EQ((Lines{u"127"}), Shown());
    Give(commands::SaveAllowed, {kPlayer});
    EXPECT_EQ((Bytes{Byte(CommandId::SaveRequest), kPlayer}), Answer());
}

TEST_F(NetworkCommands, TheNextSaveWaitsAMinute) {
    thread.save_request_tick = 5000 - 937;
    Give(commands::SaveAllowed, {kPlayer});
    EXPECT_EQ(Bytes{}, Answer());
    EXPECT_TRUE(Shown().empty());
    thread.save_request_tick = 5000 - 938;
    Give(commands::SaveAllowed, {kPlayer});
    EXPECT_EQ((Bytes{Byte(CommandId::SaveRequest), kPlayer}), Answer());
}

TEST_F(NetworkCommands, ASaveIsDoneWhenAllHaveSaved) {
    Give(commands::SaveDone, {kEnemy});
    EXPECT_EQ(1u, thread.save_acks);
    EXPECT_TRUE(Shown().empty());  // one of two
}

// --- leaving

TEST_F(NetworkCommands, AMissingPlayerIsFoundByTheNetworksNumber) {
    Give(commands::NetKillPlayer, {}, 9);
    EXPECT_EQ((Bytes{Byte(CommandId::PlayerLeft), kEnemy}), Answer());
    Give(commands::NetKillPlayer, {}, 8);  // nobody
    EXPECT_EQ(Bytes{}, Answer());
    world->players[kEnemy].active = 2;  // left already: a computer plays for them
    Give(commands::NetKillPlayer, {}, 9);
    EXPECT_EQ((Bytes{Byte(CommandId::PlayerLeft), kEnemy}), Answer());
}

TEST_F(NetworkCommands, WhoLeavesIsNamedOnce) {
    world->objectives_enabled = 1;  // no computer takes over then
    Give(commands::PlayerLeft, {kEnemy});
    EXPECT_EQ(2, world->players[kEnemy].active);
    EXPECT_EQ((Lines{u"117 Anna"}), Shown());
    Give(commands::PlayerLeft, {kEnemy});
    EXPECT_EQ(1u, Shown().size());
    EXPECT_EQ(nullptr, thread.computer_players[kEnemy]);
}

// --- the host's list of players

class PlayerList : public testing::Test {
protected:
    PlayerList() {
        std::construct_at(&g_gameSettings);
        for (std::uint32_t slot = 0; slot < 3; ++slot) {
            g_gameSettings->player_setups.Append(DirkPlayer());
        }
        g_gameSettings->teams.Insert(CTeam(0));
    }
    ~PlayerList() noexcept override { std::destroy_at(&g_gameSettings); }

    // The list as it comes: a head of 4 bytes, then a record for each slot; 0: nobody there.
    void Receive(std::initializer_list<std::uint32_t> ids) {
        Bytes message(4);
        std::uint8_t slot = 0;
        for (const std::uint32_t id : ids) {
            SlotInfo record{};
            record.netId = id;
            record.id = record.slot = slot++;
            message.resize(message.size() + sizeof(record));
            std::memcpy(message.data() + message.size() - sizeof(record), &record, sizeof(record));
        }
        session.SyncPlayerList(message.data());
    }
    // What is still to be done for a player: 1 appear, 2 go, 0 nothing.
    std::uint32_t Missing(std::uint32_t id) {
        for (const auto& [player, info] : session.sync_list) {
            if (player == id) {
                return info.flags;
            }
        }
        return 0;
    }

    net::NetSession session;
};

TEST_F(PlayerList, WhoIsNewAndWhoIsGone) {
    session.playerIndex.Insert({10, nullptr});
    session.playerIndex.Insert({12, nullptr});
    Receive({10, 11, 0});
    EXPECT_EQ(0u, Missing(10));
    EXPECT_EQ(1u, Missing(11));
    EXPECT_EQ(2u, Missing(12));
    session.playerIndex.Insert({11, nullptr});
    Receive({10, 11, 12});
    EXPECT_EQ(0u, Missing(10) + Missing(11) + Missing(12));
}

TEST_F(PlayerList, ANewPlayerInTheLastSlotHidesWhoIsGone) {
    // Quirk of the original (0x471a60): before a player is noted as gone it looks whether the last slot's player is
    // noted, not this one.
    session.playerIndex.Insert({12, nullptr});
    Receive({0, 0, 11});
    EXPECT_EQ(1u, Missing(11));
    EXPECT_EQ(0u, Missing(12));
}

}  // namespace
}  // namespace s3re::game
