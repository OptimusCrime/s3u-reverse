// The game setup's dialog (ui/game_setup_*.cpp): the teams each setup gives, which kinds of game stay possible when the
// teams change, and what the OK button refuses with which text.

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "tests/fixed_font.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace s3re::game {
namespace {

using Teams = std::vector<int>;
using Texts = std::vector<std::uint32_t>;

// The kinds of team setup, and the variant the player makes by hand.
constexpr std::uint32_t kFromTheMap = 0;
constexpr std::uint32_t kNoTeams = 1;
constexpr std::uint32_t kTeams = 2;
constexpr std::uint32_t kByHand = 4;

// The texts of the refusals (raw-ok: text ids).
constexpr std::uint32_t kTooManyPlayers = 0x9002a;          // raw-ok
constexpr std::uint32_t kNoName = 0x9002b;                  // raw-ok
constexpr std::uint32_t kPresetName = 0x90035;              // raw-ok
constexpr std::uint32_t kNoTeamSetups = 0x90095;            // raw-ok
constexpr std::uint32_t kLadderNeedsItsMap = 0x90134;       // raw-ok
constexpr std::uint32_t kLadderNeedsTwoTeams = 0x90135;     // raw-ok
constexpr std::uint32_t kLadderNeedsEvenTeams = 0x90136;    // raw-ok
constexpr std::uint32_t kLadderWithoutComputers = 0x90137;  // raw-ok
constexpr std::uint32_t kClansNeedTwoPlayers = 0x90153;     // raw-ok
constexpr std::uint32_t kNoEconomicWar = 0x9016a;           // raw-ok
constexpr std::uint32_t kNeedsAmazons = 0x9016f;            // raw-ok

// The game's texts, each of them its own number, and pictures that are never drawn.
class NumberedTexts {
public:
    NumberedTexts() {
        constexpr std::uint32_t kGroup = 9;
        constexpr std::uint32_t kTexts = 0x200;
        constexpr std::size_t kLength = 8;
        constexpr std::size_t kHeader = offsetof(gfx::TextTable, offsets);
        texts_.resize((kHeader + kTexts * (4 + kLength)) / sizeof(std::uint32_t));
        auto* const table = reinterpret_cast<gfx::TextTable*>(texts_.data());
        table->textsPerLanguage = kTexts;
        table->languages = 1;
        for (std::uint32_t i = 0; i < kTexts; ++i) {
            const std::size_t at = kHeader + kTexts * 4 + i * kLength;
            const auto place = static_cast<std::uint32_t>(at);
            std::memcpy(reinterpret_cast<std::uint8_t*>(texts_.data()) + kHeader + i * 4, &place, sizeof(place));
            const std::string text = std::to_string(kGroup << 16 | i);
            std::memcpy(reinterpret_cast<char*>(texts_.data()) + at, text.c_str(), text.size() + 1);
        }
        for (std::size_t group = 0; group < gfx::kGroups; ++group) {
            graphics.textTables[group] = table;
            graphics.views[group] = reinterpret_cast<std::uint8_t*>(texts_.data());
            graphics.guiImageTables[group] = reinterpret_cast<const gfx::OffsetTable*>(pictures_.data());
        }
    }
    ~NumberedTexts() {
        for (std::uint8_t*& view : graphics.views) {
            view = nullptr;  // (nothing to unmap)
        }
    }

    gfx::CGraphicsData graphics;

private:
    std::vector<std::uint32_t> texts_;
    std::vector<std::uint32_t> pictures_ = std::vector<std::uint32_t>(0x100);
};

// The menus' thread: a message box is noted and closed at once.
class Menus : public menus::CDrawThread {
public:
    Menus(MenuSharedData* sharedData, gfx::CGraphicsData* texts) : CDrawThread(nullptr, nullptr, sharedData, 0) {
        graphics.reset(texts);
        current_screen = std::make_unique<ui::CDialog>(PixelRect{0, 0, 800, 600}, gfx::GfxDword{});
    }
    ~Menus() noexcept(false) override { static_cast<void>(graphics.release()); }  // (the test's)
    std::uint32_t Main() override {
        shown.push_back(static_cast<std::uint32_t>(std::stoul(message_box->text_control->text)));
        return 1;
    }

    Texts shown;
};

class GameSetupDialogs : public FixedFontTest {
protected:
    GameSetupDialogs() {
        std::construct_at(&g_gameSettings);
        std::construct_at(&g_config);
        g_dialogGraphicsData = &texts_.graphics;
        shared_ = std::make_unique<MenuSharedData>(nullptr, nullptr);
        menus_ = std::make_unique<Menus>(shared_.get(), &texts_.graphics);
        Open(false);
    }
    ~GameSetupDialogs() noexcept override {
        dialog_.reset();
        menus_.reset();
        shared_.reset();
        g_dialogGraphicsData = nullptr;
        std::destroy_at(&g_config);
        std::destroy_at(&g_gameSettings);
    }

    void Open(bool singlePlayer) {
        dialog_.reset();
        dialog_ =
            std::make_unique<CGameSetupDialog>(&texts_.graphics, menus_.get(), shared_.get(), singlePlayer ? 1 : 0);
        dialog_->max_players = 8;
        dialog_->map_folder = "";
        dialog_->map_name = "Random";  // (the random map, which every kind of game may use)
        dialog_->game_name = "The game";
    }
    void Choose(std::uint32_t setup, std::uint32_t variant) {
        dialog_->team_setup = setup;
        dialog_->team_variant = variant;
        dialog_->ApplyTeamSetup();
    }
    void SetTeams(const Teams& humans, const Teams& computers) {
        dialog_->team_setup = kTeams;
        dialog_->team_variant = kByHand;
        dialog_->team_count = static_cast<std::int32_t>(humans.size());
        dialog_->humans_per_team.Clear();
        dialog_->computers_per_team.Clear();
        for (std::size_t team = 0; team < humans.size(); ++team) {
            dialog_->humans_per_team.Append(humans[team]);
            dialog_->computers_per_team.Append(computers[team]);
        }
    }
    Teams Humans() const { return {dialog_->humans_per_team.begin(), dialog_->humans_per_team.end()}; }
    Teams Computers() const { return {dialog_->computers_per_team.begin(), dialog_->computers_per_team.end()}; }

    // The texts the OK button shows with the dialog as it is; none: the game may start.
    Texts Refusals() {
        dialog_->UpdateControls();
        menus_->shown.clear();
        const bool valid = dialog_->Validate();
        EXPECT_EQ(valid, menus_->shown.empty());
        return menus_->shown;
    }

    NumberedTexts texts_;
    std::unique_ptr<MenuSharedData> shared_;
    std::unique_ptr<Menus> menus_;
    std::unique_ptr<CGameSetupDialog> dialog_;
};

// --- The teams of a setup

TEST_F(GameSetupDialogs, EverySetupHasItsTeams) {
    Choose(kTeams, 0);
    EXPECT_EQ(Humans(), (Teams{2, 2}));
    EXPECT_EQ(Computers(), (Teams{0, 0}));
    Choose(kTeams, 1);
    EXPECT_EQ(Humans(), (Teams{3, 3}));
    Choose(kTeams, 2);
    EXPECT_EQ(Humans(), (Teams{4, 4}));
    Choose(kTeams, 3);
    EXPECT_EQ(Humans(), (Teams{2, 2, 2}));
    EXPECT_EQ(dialog_->team_count, 3);
    Choose(kNoTeams, 3);
    EXPECT_EQ(Humans(), (Teams{1}));
    dialog_->team_count = 5;
    Choose(kNoTeams, 1);
    EXPECT_EQ(Humans(), (Teams{1, 1, 1, 1, 1}));
    EXPECT_EQ(Computers(), (Teams{0, 0, 0, 0, 0}));
}

TEST_F(GameSetupDialogs, OneAgainstOneIsALadderGameAmongPlayersOnly) {
    dialog_->by_clan = 1;
    Choose(kNoTeams, 0);
    EXPECT_EQ(Humans(), (Teams{1, 1}));
    EXPECT_EQ(dialog_->ladder, 1);
    EXPECT_EQ(dialog_->by_clan, 0);
    Choose(kTeams, 0);
    EXPECT_EQ(dialog_->ladder, 0);

    Open(true);
    Choose(kNoTeams, 0);
    EXPECT_EQ(dialog_->ladder, 0);
}

TEST_F(GameSetupDialogs, ASinglePlayerHasComputersInEveryOtherPlace) {
    Open(true);
    EXPECT_EQ(Humans(), (Teams{1, 1}));
    EXPECT_EQ(Computers(), (Teams{0, 1}));
    Choose(kTeams, 1);
    EXPECT_EQ(Humans(), (Teams{3, 3}));
    EXPECT_EQ(Computers(), (Teams{2, 3}));
}

// --- The kind of game when the teams change

TEST_F(GameSetupDialogs, ADuelStaysOneWithOnePlayerEach) {
    const auto staysLadder = [this](const Teams& humans, const Teams& computers) {
        SetTeams(humans, computers);
        dialog_->ladder = 1;
        dialog_->by_clan = 0;
        dialog_->UpdateGameTypeOptions();
        EXPECT_EQ(Humans(), humans);  // the teams themselves stay
        return dialog_->ladder == 1;
    };
    EXPECT_TRUE(staysLadder({1, 1}, {0, 0}));
    EXPECT_FALSE(staysLadder({2, 2}, {0, 0}));
    EXPECT_FALSE(staysLadder({1, 2}, {0, 0}));
    EXPECT_FALSE(staysLadder({1, 1}, {0, 1}));
    EXPECT_FALSE(staysLadder({1, 1, 1}, {0, 0, 0}));
}

TEST_F(GameSetupDialogs, AClanGameStaysOneWithTwoEqualTeamsOfTwoOrMore) {
    const auto staysClans = [this](const Teams& humans, const Teams& computers) {
        SetTeams(humans, computers);
        dialog_->ladder = 1;
        dialog_->by_clan = 1;
        dialog_->UpdateGameTypeOptions();
        EXPECT_EQ(dialog_->ladder, dialog_->by_clan);
        return dialog_->by_clan == 1;
    };
    EXPECT_TRUE(staysClans({2, 2}, {0, 0}));
    EXPECT_TRUE(staysClans({4, 4}, {0, 0}));
    EXPECT_FALSE(staysClans({1, 1}, {0, 0}));
    EXPECT_FALSE(staysClans({3, 2}, {0, 0}));
    EXPECT_FALSE(staysClans({2, 2}, {1, 0}));
}

TEST_F(GameSetupDialogs, AnEconomicWarStaysOneWithTwoEqualTeams) {
    const auto staysEconomicWar = [this](const Teams& humans, const Teams& computers) {
        SetTeams(humans, computers);
        dialog_->ladder = 0;
        dialog_->goods_objective = 1;
        dialog_->UpdateGameTypeOptions();
        return dialog_->goods_objective == 1;
    };
    EXPECT_TRUE(staysEconomicWar({1, 1}, {0, 0}));
    EXPECT_TRUE(staysEconomicWar({3, 3}, {0, 0}));
    EXPECT_FALSE(staysEconomicWar({3, 2}, {0, 0}));
    EXPECT_FALSE(staysEconomicWar({3, 3}, {0, 2}));
    EXPECT_FALSE(staysEconomicWar({2, 2, 2}, {0, 0, 0}));
}

// --- The OK button

TEST_F(GameSetupDialogs, AnOrdinaryGameMayStart) {
    SetTeams({2, 3}, {1, 0});
    EXPECT_EQ(Refusals(), Texts{});
    EXPECT_EQ(Humans(), (Teams{2, 3}));  // (read back from the controls)
    EXPECT_EQ(Computers(), (Teams{1, 0}));
}

TEST_F(GameSetupDialogs, AGameNeedsANameOfItsOwn) {
    SetTeams({1, 1}, {0, 0});
    dialog_->game_name = "";
    EXPECT_EQ(Refusals(), Texts{kNoName});
    dialog_->game_name = std::to_string(kPresetName);  // the field's own text
    EXPECT_EQ(Refusals(), Texts{kNoName});
}

TEST_F(GameSetupDialogs, TheMapLimitsThePlayers) {
    dialog_->max_players = 4;
    SetTeams({2, 2}, {0, 0});
    EXPECT_EQ(Refusals(), Texts{});
    SetTeams({3, 2}, {0, 0});
    EXPECT_EQ(Refusals(), Texts{kTooManyPlayers});
}

TEST_F(GameSetupDialogs, EveryFaultIsTold) {
    SetTeams({1, 1}, {0, 0});
    dialog_->map_needs_s3 = 1;
    dialog_->random_amazons = 0;
    dialog_->team_setup = kFromTheMap;  // the map has none
    dialog_->team_variant = 0;
    dialog_->game_name = "";
    EXPECT_EQ(Refusals(), (Texts{kNeedsAmazons, kNoTeamSetups, kNoName}));
}

TEST_F(GameSetupDialogs, ALadderGameHasItsRules) {
    const auto refusals = [this](const Teams& humans, const Teams& computers, bool clans) {
        SetTeams(humans, computers);
        dialog_->ladder = 1;
        dialog_->by_clan = clans ? 1 : 0;
        return Refusals();
    };
    EXPECT_EQ(refusals({1, 1}, {0, 0}, false), Texts{});
    EXPECT_EQ(refusals({2, 2}, {0, 0}, true), Texts{});
    EXPECT_EQ(refusals({1, 1, 1}, {0, 0, 0}, false), Texts{kLadderNeedsTwoTeams});
    EXPECT_EQ(refusals({1, 2}, {0, 0}, false), Texts{kLadderNeedsEvenTeams});
    EXPECT_EQ(refusals({2, 2}, {1, 1}, false), Texts{kLadderWithoutComputers});
    EXPECT_EQ(refusals({1, 1}, {0, 0}, true), Texts{kClansNeedTwoPlayers});

    dialog_->map_folder = "User";
    dialog_->map_name = "My own map";
    EXPECT_EQ(refusals({1, 1}, {0, 0}, false), Texts{kLadderNeedsItsMap});
    dialog_->map_folder = g_mapDirSavedMulti;  // a saved game goes on as it is
    EXPECT_EQ(refusals({1, 2}, {0, 0}, false), Texts{});
}

TEST_F(GameSetupDialogs, AnEconomicWarNeedsTwoEqualTeamsOfPlayers) {
    const auto refusals = [this](const Teams& humans, const Teams& computers) {
        SetTeams(humans, computers);
        dialog_->goods_objective = 1;
        return Refusals();
    };
    EXPECT_EQ(refusals({2, 2}, {0, 0}), Texts{});
    EXPECT_EQ(refusals({2, 1}, {0, 0}), Texts{kNoEconomicWar});
    EXPECT_EQ(refusals({2, 2}, {0, 1}), Texts{kNoEconomicWar});
    EXPECT_EQ(refusals({2, 2, 2}, {0, 0, 0}), Texts{kNoEconomicWar});
}

}  // namespace
}  // namespace s3re::game
