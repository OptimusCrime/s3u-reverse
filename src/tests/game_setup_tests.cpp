// Setting up a game: player slots, teams and who the local player is (ui/game_settings_*.cpp, ui/game_team_slots.cpp).

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/lobby_message_classes.h"
#include "game/ui/game_settings_layout.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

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
    ~GameSetup() noexcept override { std::destroy_at(&g_gameSettings); }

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

// What a player at another computer chose, as its computer sends it.
struct Choice {
    bool ready = false;
    std::uint32_t race = 0xff;
    std::uint32_t party = 0xffffffff;
    std::uint32_t stamp = 0;
    std::uint32_t clan = 0;
};

class RemotePlayer : public framework::CPlayer {
public:
    RemotePlayer(std::uint32_t playerId, const std::string& playerName, const Choice& chosen = {})
        : CPlayer(playerId, playerName, ""), choice(chosen) {}
    std::vector<std::uint8_t> GetPlayerData() override {
        const std::string clanText;
        lobby::CLMPlayerdata message(choice.ready ? 1 : 0, 0, choice.race, choice.party, choice.stamp, 0, choice.clan,
                                     &clanText);
        const auto* const bytes = static_cast<const std::uint8_t*>(message.GetData()->GetData());
        return {bytes, bytes + message.GetSize()};
    }
    Choice choice;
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

// ---------------------------------------------------------------- players ask for another team

TEST_F(GameSetup, TheOldestRequestGetsTheLastSlot) {
    AddTeam({kLocal, kLocal});
    AddTeam({kLocal, kPerson});
    auto& setups = g_gameSettings->player_setups;
    for (std::uint32_t k = 0; k < 3; ++k) {
        setups[k].player_id = 10 + k;
    }
    setups[0].requested_party = 1;
    setups[0].request_stamp = 2;
    setups[1].requested_party = 1;
    setups[1].request_stamp = 1;
    g_gameSettings->ResolveTeamRequests();
    EXPECT_EQ(10u, setups[0].player_id);
    EXPECT_EQ(kPerson, setups[1].type);
    EXPECT_EQ(11u, setups[3].player_id);
    EXPECT_EQ(kLocal, setups[3].type);
    EXPECT_TRUE(g_gameSettings->AreSlotInfosRequested());
}

TEST_F(GameSetup, TwoPlayersOfFullTeamsChangePlaces) {
    AddTeam({kLocal});
    AddTeam({kLocal});
    auto& setups = g_gameSettings->player_setups;
    setups[0].player_id = 10;
    setups[1].player_id = 11;
    setups[0].requested_party = 1;
    setups[0].request_stamp = 1;
    g_gameSettings->ResolveTeamRequests();  // full as long as the other one stays
    EXPECT_EQ(10u, setups[0].player_id);
    EXPECT_FALSE(g_gameSettings->AreSlotInfosRequested());

    setups[1].requested_party = 0;
    setups[1].request_stamp = 2;
    g_gameSettings->ResolveTeamRequests();
    EXPECT_EQ(11u, setups[0].player_id);
    EXPECT_EQ(10u, setups[1].player_id);
    EXPECT_EQ(0u, setups[0].party);  // the slots stay in their teams
    EXPECT_EQ(1u, setups[1].party);
}

// ---------------------------------------------------------------- players of other computers

TEST_F(GameSetup, APlayerWhoJoinsGetsTheFirstOpenSlot) {
    AddTeam({kLocal, kComputer});
    AddTeam({kPerson});
    auto& setups = g_gameSettings->player_setups;
    setups[0].player_id = 0;
    RemotePlayer player(0x55, "Anna");
    EXPECT_TRUE(g_gameSettings->AddNetPlayer(&player, 0));
    EXPECT_EQ(kLocal, setups[2].type);  // the kind of everybody who is there
    EXPECT_EQ(0, setups[2].is_local);
    EXPECT_EQ(1u, setups[2].player_id);
    EXPECT_EQ("Anna", setups[2].name);
    EXPECT_EQ(1u, g_gameSettings->NetIdOfPlayer(0x55));
    EXPECT_EQ(0xffffffffu, g_gameSettings->NetIdOfPlayer(0x56));
    RemotePlayer another(0x56, "Ben");
    EXPECT_FALSE(g_gameSettings->AddNetPlayer(&another, 0));
}

TEST_F(GameSetup, AClansPlayerJoinsTheClansTeam) {
    AddTeam({kPerson});
    AddTeam({kLocal, kPerson});
    auto& setups = g_gameSettings->player_setups;
    setups[1].clan = 7;
    g_gameSettings->by_clan = 1;
    RemotePlayer player(0x55, "Anna", {.clan = 7});
    EXPECT_TRUE(g_gameSettings->AddNetPlayer(&player, 0));
    EXPECT_EQ(kPerson, setups[0].type);
    EXPECT_EQ("Anna", setups[2].name);
    EXPECT_EQ(7u, setups[2].clan);
}

TEST_F(GameSetup, ASavedGameKeepsThePlayersSlots) {
    AddTeam({kPerson, kPerson});
    g_gameSettings->is_savegame = 1;
    g_gameSettings->net_ids.Append(4);
    g_gameSettings->net_ids.Append(6);
    RemotePlayer player(0x55, "Anna");
    EXPECT_FALSE(g_gameSettings->AddNetPlayer(&player, 5));
    EXPECT_TRUE(g_gameSettings->AddNetPlayer(&player, 6));
    EXPECT_EQ("Anna", g_gameSettings->player_setups[1].name);
}

TEST_F(GameSetup, TheHostFollowsAPlayersChoices) {
    AddTeam({kPerson});
    AddTeam({kPerson});
    auto& setups = g_gameSettings->player_setups;
    g_gameSettings->is_host = 1;
    RemotePlayer player(0x55, "Anna");
    ASSERT_TRUE(g_gameSettings->AddNetPlayer(&player, 0));
    player.choice = {.ready = true, .race = 2, .party = 1, .stamp = 1};
    g_gameSettings->UpdatePlayerFromNet(0);
    EXPECT_EQ(kPerson, setups[0].type);
    EXPECT_EQ("Anna", setups[1].name);
    EXPECT_EQ(2u, setups[1].race);
    EXPECT_TRUE(setups[1].IsReady());
}

TEST_F(GameSetup, WhoLeavesFreesTheSlotOrKeepsItAsLeft) {
    AddTeam({kPerson, kPerson});
    auto& setups = g_gameSettings->player_setups;
    RemotePlayer anna(0x55, "Anna");
    RemotePlayer ben(0x56, "Ben");
    g_gameSettings->AddNetPlayer(&anna, 0);
    g_gameSettings->AddNetPlayer(&ben, 0);
    g_gameSettings->DestroyPlayer(0, 0);
    EXPECT_EQ(kPerson, setups[0].type);
    EXPECT_EQ("", setups[0].name);
    g_gameSettings->DestroyPlayer(1, 1);
    EXPECT_EQ(3u, setups[1].type);
    EXPECT_EQ("Ben", setups[1].name);  // still told who it was
}

TEST_F(GameSetup, TheHostsSlotInfoMakesTheTeams) {
    g_gameSettings->player_setups.Append(DirkPlayer());
    g_gameSettings->player_setups.Append(DirkPlayer());
    SlotInfo info{};
    info.netId = 0x55;
    info.id = 4;
    info.slot = 1;
    info.party = 2;
    info.type = kLocal;
    info.race = 3;
    info.colour = 6;
    g_gameSettings->ApplySlotInfo(info, nullptr, 1);
    ASSERT_EQ(3u, g_gameSettings->teams.size());
    EXPECT_EQ(0u, g_gameSettings->teams[1].player_ids.size());
    ASSERT_EQ(1u, g_gameSettings->teams[2].player_ids.size());
    EXPECT_EQ(1, g_gameSettings->teams[2].player_ids[0]);
    EXPECT_EQ(3u, g_gameSettings->player_setups[1].race);
    EXPECT_EQ(6u, g_gameSettings->player_setups[1].Colour());
    EXPECT_EQ(4u, g_gameSettings->local_player_id);
    g_gameSettings->ApplySlotInfo(info, nullptr, 0);  // again: in the team only once
    EXPECT_EQ(1u, g_gameSettings->teams[2].player_ids.size());
}

}  // namespace s3re::game
