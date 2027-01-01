// Setting up a game: player slots, teams and who the local player is (ui/game_settings_*.cpp, ui/game_team_slots.cpp).

#include "game/globals.h"
#include "game/ui/game_settings_layout.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <initializer_list>
#include <memory>

namespace s3re::game {
namespace {

// Kinds of player slots.
constexpr std::uint32_t kPerson = 0;
constexpr std::uint32_t kLocal = 1;
constexpr std::uint32_t kComputer = 2;

// The teams look their players up in the program's game settings.
class GameSetup : public testing::Test {
protected:
    GameSetup() { std::construct_at(&g_gameSettings); }
    ~GameSetup() override { std::destroy_at(&g_gameSettings); }

    // Adds a team with players of these kinds.
    static void AddTeam(std::initializer_list<std::uint32_t> kinds) {
        const auto party = static_cast<std::int32_t>(g_gameSettings->teams.size());
        CTeam team(party);
        for (const std::uint32_t kind : kinds) {
            DirkPlayer player;
            player.type = kind;
            player.party = static_cast<std::uint32_t>(party);
            team.AddPlayerId(static_cast<std::int32_t>(g_gameSettings->player_setups.size()));
            g_gameSettings->player_setups.Append(player);
        }
        g_gameSettings->teams.Insert(team);
    }
};

}  // namespace

TEST_F(GameSetup, CountsPeopleAndComputers) {
    AddTeam({kLocal, kComputer});
    AddTeam({kPerson, kComputer, kComputer});
    EXPECT_EQ(2u, g_gameSettings->HumanPlayerCount());
    EXPECT_EQ(3u, g_gameSettings->ComputerPlayerCount());
}

TEST_F(GameSetup, TeamLayouts) {
    EXPECT_EQ(0x2u, g_gameSettings->TeamLayoutKind());  // no teams
    AddTeam({kLocal});
    AddTeam({kPerson});
    EXPECT_EQ(0x4u, g_gameSettings->TeamLayoutKind());  // one against one
    g_gameSettings->option2a = 1;
    EXPECT_EQ(0x1u, g_gameSettings->TeamLayoutKind());
    AddTeam({kPerson});
    EXPECT_EQ(0x2u, g_gameSettings->TeamLayoutKind());  // everyone alone
    AddTeam({kPerson, kPerson});
    EXPECT_EQ(0x40u, g_gameSettings->TeamLayoutKind());  // teams of any size
    AddTeam({kComputer});
    EXPECT_EQ(0x100u, g_gameSettings->TeamLayoutKind());
}

TEST_F(GameSetup, PeopleAgainstComputers) {
    AddTeam({kLocal, kPerson});
    AddTeam({kComputer, kComputer, kComputer});
    EXPECT_EQ(0x80u, g_gameSettings->TeamLayoutKind());
}

TEST_F(GameSetup, TheLowestFreeNetworkId) {
    AddTeam({kPerson, kPerson, kPerson, kPerson});
    auto& setups = g_gameSettings->player_setups;
    EXPECT_EQ(0u, g_gameSettings->LowestFreeNetId());
    setups[0].player_id = 3;
    setups[1].player_id = 0;
    setups[2].player_id = 1;
    EXPECT_EQ(2u, g_gameSettings->LowestFreeNetId());
}

TEST_F(GameSetup, AClanPlaysTogether) {
    AddTeam({kPerson, kPerson});
    AddTeam({kPerson, kPerson});
    auto& setups = g_gameSettings->player_setups;
    setups[1].clan = 7;
    EXPECT_EQ(0u, g_gameSettings->FindTeamForClan(7));
    EXPECT_EQ(1u, g_gameSettings->FindTeamForClan(8));  // the first team without a clan
    setups[2].clan = 9;
    EXPECT_EQ(0xffffffffu, g_gameSettings->FindTeamForClan(8));
}

TEST_F(GameSetup, TheLocalPlayerTakesTheFirstSlotForAPerson) {
    AddTeam({kComputer, kPerson});
    AddTeam({kPerson});
    g_gameSettings->player_setups[2].player_id = 0;
    g_gameSettings->SetupLocalPlayer(nullptr, 0);
    EXPECT_EQ(kLocal, g_gameSettings->player_setups[1].type);
    EXPECT_EQ(1u, g_gameSettings->local_player_id);
    EXPECT_EQ(1u, g_gameSettings->player_setups[1].player_id);
    EXPECT_EQ(kPerson, g_gameSettings->player_setups[2].type);
}

TEST_F(GameSetup, RequestsAreNumberedInTheirOrder) {
    AddTeam({kPerson, kPerson});
    EXPECT_EQ(1u, g_gameSettings->NextRequestStamp());
    g_gameSettings->player_setups[1].request_stamp = 5;
    EXPECT_EQ(6u, g_gameSettings->NextRequestStamp());
}

TEST_F(GameSetup, FreeSlotsOfATeam) {
    AddTeam({kLocal, kPerson, kPerson});
    CTeam& team = g_gameSettings->teams[0];
    EXPECT_EQ(-2, team.MissingFreeSlots());
    for (int i = 0; i < 3; ++i) {
        team.AddWaitingPlayer(&g_gameSettings->player_setups[0]);
    }
    EXPECT_EQ(1, team.MissingFreeSlots());
}

}  // namespace s3re::game
