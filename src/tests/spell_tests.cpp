// What each spell does (spells/, Volker\GodlyEvents.cpp; the numbers: enums/spells.h, re/enums.md).

#include "game/enums/goods.h"
#include "game/enums/objects.h"
#include "game/enums/piles.h"
#include "game/enums/settler_types.h"
#include "game/enums/spells.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "tests/job_world.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <iterator>

namespace s3re::game {
namespace {

constexpr std::uint32_t kX = 30;  // where the spells are cast
constexpr std::uint32_t kY = 30;
constexpr std::int32_t kCost = 10;
constexpr std::int32_t kDearer = 13;  // the next time: a quarter more, rounded up
constexpr std::int32_t kMana = 100;
constexpr std::uint32_t kMage = 50;

// The caster knows the spell, which reaches the tile itself and the six around it and changes two things at most.
class Spells : public JobWorld {
protected:
    Spells() {
        world->map_effects.SetMapSize(kSize, 200);
        layout::Player& caster = world->players[kPlayer];
        caster.race = Race::Roman;
        world->players[kEnemy].race = Race::Asian;
        caster.mana = kMana;
        PutSettler(kMage, SettlerType::Mage, kPlayer, 10, 10, SettlerJob::UnitIdle);
        SetTable(g_soldierSpellTicks, 0, {375, 375, 375, 375, 375, 375});
    }
    void Cast(Spell spell, std::uint32_t x = kX, std::uint32_t y = kY) {
        SetTable(g_raceSpells, 0, {Value(spell)});
        SetTable(g_spellRingCounts, Value(spell), {7});
        SetTable(g_spellMaxObjects, Value(spell), {2});
        world->players[kPlayer].spell_mana[0] = kCost;
        world->players[kPlayer].mana = mana;
        world->ExecuteSpell(kPlayer, static_cast<std::int32_t>(x), static_cast<std::int32_t>(y), kMage, Value(spell));
    }
    testing::AssertionResult Paid() const {
        const layout::Player& caster = world->players[kPlayer];
        if (caster.mana == mana - kCost && caster.spell_mana[0] == kDearer) {
            return testing::AssertionSuccess();
        }
        return testing::AssertionFailure() << "mana " << caster.mana << ", next cost " << caster.spell_mana[0];
    }
    layout::Settler& Put(std::uint32_t number, SettlerType type, std::uint8_t owner, std::uint32_t x, std::uint32_t y) {
        return PutSettler(number, type, owner, x, y, SettlerJob::UnitIdle);
    }
    layout::Tile& Tile(std::uint32_t x = kX, std::uint32_t y = kY) const { return world->tiles[x][y]; }
    std::uint32_t OnGround(Good good) const {
        std::uint32_t amount = 0;
        for (const layout::Pile& pile : world->piles) {
            amount += pile.good == good ? pile.amount : 0;
        }
        return amount;
    }

    std::int32_t mana = kMana;
};

TEST_F(Spells, WithoutEnoughManaNothingHappens) {
    Tile().object = kObjectGrainSown;
    mana = kCost - 1;
    Cast(Spell::GrowCrops);
    EXPECT_EQ(kObjectGrainSown, Tile().object);
    EXPECT_EQ(kCost - 1, world->players[kPlayer].mana);
    mana = kCost;
    Cast(Spell::GrowCrops);
    EXPECT_NE(kObjectGrainSown, Tile().object);
    EXPECT_TRUE(Paid());
}

TEST_F(Spells, CropsGrowThreeStagesButNotBeyondTheLast) {
    Tile().object = kObjectGrainSown;
    Tile(31, 30).object = kObjectVineDone - 1;
    Tile(33, 30).object = kObjectGrainSown;  // too far
    Cast(Spell::GrowCrops);
    EXPECT_EQ(kObjectGrainSown + 3, Tile().object);
    EXPECT_EQ(kObjectVineDone, Tile(31, 30).object);
    EXPECT_EQ(kObjectGrainSown, Tile(33, 30).object);
    EXPECT_TRUE(Paid());
}

TEST_F(Spells, WhatFindsNothingCostsNothing) {
    for (const Spell spell : {Spell::GrowCrops, Spell::BurnTrees, Spell::AddFish, Spell::ConvertEnemies,
                              Spell::DisarmBowmen, Spell::DoubleDamage, Spell::ConvertGoodsRoman, Spell::GoodsBan}) {
        Cast(spell);
        EXPECT_EQ(kMana, world->players[kPlayer].mana) << Value(spell);
    }
}

TEST_F(Spells, TheLastKindsOfTreesDontBurn) {
    Tile().object = kObjectFirstTree;
    Tile(31, 30).object = 0x51;
    Tile(30, 31).object = 0x52;
    Cast(Spell::BurnTrees);
    EXPECT_EQ(kObjectFireStart, Tile().object);
    EXPECT_EQ(kObjectFireStart, Tile(31, 30).object);
    EXPECT_EQ(0x52, Tile(30, 31).object);
}

TEST_F(Spells, FishOnlyInTheWaterAndFifteenAtMost) {
    Tile().terrain = kWater;
    Tile().resources = 15;
    Tile(31, 30).terrain = kWater;
    Cast(Spell::AddFish);
    EXPECT_EQ(15, Tile().resources);
    EXPECT_GE(Tile(31, 30).resources, 1);
    EXPECT_LE(Tile(31, 30).resources, 4);
    EXPECT_EQ(0, Tile(30, 31).resources);
}

TEST_F(Spells, ResourcesAreHalvedAndKeepTheirKind) {
    Tile().resources = 0x2f;
    Tile(31, 30).resources = 0x31;
    Cast(Spell::HalveResources);
    EXPECT_EQ(0x27, Tile().resources);
    EXPECT_EQ(0x30, Tile(31, 30).resources);
    EXPECT_TRUE(Paid());
}

// --- the battle spells

TEST_F(Spells, TwoEnemySoldiersAreWeakenedForAWhile) {
    const layout::Settler& own = Put(1, SettlerType::Swordsman1, kPlayer, 30, 30);
    const layout::Settler& carrier = Put(2, SettlerType::Carrier, kEnemy, 31, 30);
    const layout::Settler* const enemies[] = {&Put(3, SettlerType::Swordsman1, kEnemy, 31, 31),
                                              &Put(4, SettlerType::Bowman1, kEnemy, 30, 31),
                                              &Put(5, SettlerType::Swordsman1, kEnemy, 29, 30)};
    Cast(Spell::HalfDamage);
    EXPECT_EQ(0, own.flags);
    EXPECT_EQ(0, carrier.flags);
    EXPECT_EQ(2, std::count_if(std::begin(enemies), std::end(enemies), [](const layout::Settler* enemy) {
                  return enemy->flags == layout::kSettlerHalfDamage;
              }));
    EXPECT_TRUE(Paid());
    const auto timers =
        std::count_if(std::begin(world->timers), std::end(world->timers), [](const layout::Timer& timer) {
            return timer.type == layout::TimerType::SettlerFlags && timer.countdown == 375;
        });
    EXPECT_EQ(2, timers);
}

TEST_F(Spells, TheTeamsSoldiersAreStrengthened) {
    world->players[3].team = world->players[kPlayer].team;
    const layout::Settler& own = Put(1, SettlerType::Swordsman1, kPlayer, 30, 30);
    const layout::Settler& friendly = Put(2, SettlerType::Swordsman1, 3, 31, 30);
    const layout::Settler& enemy = Put(3, SettlerType::Swordsman1, kEnemy, 30, 31);
    Cast(Spell::DoubleDamage);
    EXPECT_EQ(layout::kSettlerDoubleDamage, own.flags);
    EXPECT_EQ(layout::kSettlerDoubleDamage, friendly.flags);
    EXPECT_EQ(0, enemy.flags);
}

TEST_F(Spells, EnemiesChangeSidesAndRace) {
    const layout::Settler& enemy = Put(1, SettlerType::Swordsman1, kEnemy, 30, 30);
    Cast(Spell::ConvertEnemies);
    EXPECT_EQ(kPlayer, enemy.owner);
    EXPECT_EQ(Race::Roman, enemy.race);
    EXPECT_TRUE(Paid());
}

TEST_F(Spells, BowmenLoseTheirBows) {
    const layout::Settler& bowman = Put(1, SettlerType::Bowman1, kEnemy, 30, 30);
    const layout::Settler& swordsman = Put(2, SettlerType::Swordsman1, kEnemy, 31, 30);
    const layout::Settler& own = Put(3, SettlerType::Bowman1, kPlayer, 30, 31);
    Cast(Spell::DisarmBowmen);
    EXPECT_EQ(SettlerType::Pioneer, bowman.art);
    EXPECT_EQ(kEnemy, bowman.owner);
    EXPECT_EQ(SettlerType::Swordsman1, swordsman.art);
    EXPECT_EQ(SettlerType::Bowman1, own.art);
}

TEST_F(Spells, EnemiesAroundTheMageAreSentAway) {
    const layout::Settler& enemy = Put(1, SettlerType::Swordsman1, kEnemy, 11, 10);
    Cast(Spell::TeleportEnemies);
    EXPECT_LE(TileDistance(enemy.x, enemy.y, kX, kY), 2);
    EXPECT_EQ(0, Tile(11, 10).settler);
    EXPECT_EQ(1, Tile(enemy.x, enemy.y).settler);
    EXPECT_EQ(10, world->settlers[kMage].x);
}

TEST_F(Spells, TheOwnGatherAtTheMage) {
    const layout::Settler& own = Put(1, SettlerType::Swordsman1, kPlayer, kX, kY);
    const layout::Settler& enemy = Put(2, SettlerType::Swordsman1, kEnemy, kX + 1, kY);
    Cast(Spell::GatherUnits);
    EXPECT_LE(TileDistance(own.x, own.y, 10, 10), 2);
    EXPECT_EQ(kX + 1, enemy.x);
}

// --- goods

TEST_F(Spells, GoodsBecomeMoreValuable) {
    SetTable(g_convertGoodsFrom, Value(Race::Roman), {Value(Good::Iron)});
    SetTable(g_convertGoodsTo, Value(Race::Roman), {Value(Good::Gold)});
    PutPile(kX, kY, Good::Iron, 5, PileKind::Dropped);
    PutPile(kX + 1, kY, Good::Log, 5, PileKind::Dropped);
    Cast(Spell::ConvertGoodsRoman);
    EXPECT_EQ(3u, OnGround(Good::Iron));  // two at most
    EXPECT_EQ(2u, OnGround(Good::Gold));
    EXPECT_EQ(5u, OnGround(Good::Log));
    EXPECT_EQ(3u, Owned(Good::Iron));
    EXPECT_EQ(2u, Owned(Good::Gold));
    EXPECT_TRUE(Paid());
}

TEST_F(Spells, GoodsAreSentFromTheMageAndFetchedToIt) {
    PutPile(10, 11, Good::Log, 5, PileKind::Dropped);
    Cast(Spell::GoodsBan);
    const auto logsNear = [this](std::uint32_t x, std::uint32_t y) {
        std::uint32_t amount = 0;
        for (const layout::Pile& pile : world->piles) {
            if (pile.amount != 0 && pile.good == Good::Log && TileDistance(pile.x, pile.y, x, y) <= 4) {
                amount += pile.amount;
            }
        }
        return amount;
    };
    EXPECT_EQ(3u, logsNear(10, 10));
    EXPECT_EQ(2u, logsNear(kX, kY));
    EXPECT_EQ(5u, Owned(Good::Log));

    PutPile(40, 40, Good::Log, 1, PileKind::Dropped);
    Cast(Spell::GoodsSummon, 40, 40);
    EXPECT_EQ(4u, logsNear(10, 10));
    PutPile(40, 40, Good::Log, 1, PileKind::Dropped);
    Tile(40, 40).owner = kEnemy;  // not the caster's
    Cast(Spell::GoodsSummon, 40, 40);
    EXPECT_EQ(4u, logsNear(10, 10));
    EXPECT_EQ(kMana, world->players[kPlayer].mana);
}

// --- seeing

TEST_F(Spells, ASpotIsSeenForAWhileByTheCasterOnly) {
    Cast(Spell::RevealSpot);
    EXPECT_TRUE(Paid());
    EXPECT_EQ(0, world->reveal_points[0].active);  // another computer's player
    world->local_player = kPlayer;
    Cast(Spell::RevealSpot);
    EXPECT_EQ(1, world->reveal_points[0].active);
    EXPECT_EQ(static_cast<std::int32_t>(kX), world->reveal_points[0].x);
    EXPECT_EQ(250, world->reveal_points[0].countdown);
}

TEST_F(Spells, TheWholeMapIsRevealed) {
    world->local_player = kPlayer;
    g_revealMap = 0;
    g_gameTick = 777;
    Cast(Spell::RevealMap);
    EXPECT_EQ(1, g_revealMap);
    EXPECT_EQ(1, world->players[kPlayer].map_revealed);
    EXPECT_EQ(777, world->players[kPlayer].map_revealed_tick);
    g_revealMap = 0;
    g_gameTick = 0;
}

}  // namespace
}  // namespace s3re::game
