// What happens to a lost building's goods and to the carriers on their way to them (buildings/building_crush.cpp).

#include "tests/job_world.h"

#include <gtest/gtest.h>

#include <cstdint>

namespace s3re::game {
namespace {

using Job = SettlerJob;

class LostBuilding : public JobWorld {
protected:
    static constexpr std::uint32_t kX = 30;
    static constexpr std::uint32_t kY = 31;

    // A carrier of the player's that brings goods to `pile` or, without one, fetches some at (kX, kY).
    layout::Settler& PutCarrier(std::uint32_t number, Job job, std::uint16_t pile) {
        layout::Settler& carrier = PutSettler(number, SettlerType::Carrier, kPlayer, 10 + number, 10, job);
        carrier.building = pile;
        if (pile == 0) {
            world->SetSettlerTarget(number, kX, kY);
        }
        return carrier;
    }
    // The goods lie where the pile was, as a pile that belongs to no building.
    void ExpectDropped(Good good, std::uint32_t amount) const {
        const std::uint16_t number = world->tiles[kX][kY].object_number;
        ASSERT_NE(0, number);
        const layout::Pile& pile = world->piles[number];
        EXPECT_EQ(PileKind::Dropped, pile.art);
        EXPECT_EQ(good, pile.good);
        EXPECT_EQ(amount, pile.amount);
        EXPECT_EQ(0, pile.leaving);
        EXPECT_EQ(0, pile.coming);
        EXPECT_EQ(number, world->areas[kArea].piles_by_goods[Value(good)]);  // carriers find it
        EXPECT_EQ(0, world->areas[kArea].pile_list);                         // no empty one is left
    }
};

TEST_F(LostBuilding, AStorehousesGoodsStayOnTheGround) {
    const std::uint16_t pile = PutPile(kX, kY, Good::Board, 5, PileKind::Storehouse);
    world->piles[pile].coming = 1;
    world->piles[pile].leaving = 1;
    const layout::Settler& bringing = PutCarrier(2, Job::CarrierWalkToTargetPile, pile);
    const layout::Settler& fetching = PutCarrier(3, Job::CarrierWalkToPile, 0);
    const layout::Settler& other = PutCarrier(4, Job::CarrierWalkToTargetPile, static_cast<std::uint16_t>(pile + 1));
    world->DropStoragePile(pile);
    ExpectDropped(Good::Board, 5);
    EXPECT_NE(Job::CarrierWalkToTargetPile, bringing.job);
    EXPECT_NE(Job::CarrierWalkToPile, fetching.job);
    EXPECT_EQ(Job::CarrierWalkToTargetPile, other.job);
}

TEST_F(LostBuilding, AWorkshopsProductsStayOnTheGround) {
    const std::uint16_t pile = PutPile(kX, kY, Good::Board, 3, PileKind::Output);
    world->piles[pile].leaving = 1;
    const layout::Settler& fetching = PutCarrier(2, Job::CarrierWalkToPile, 0);
    world->DropOutputPile(pile);
    ExpectDropped(Good::Board, 3);
    EXPECT_NE(Job::CarrierWalkToPile, fetching.job);
}

TEST_F(LostBuilding, AnEmptyOutputPileIsGone) {
    const std::uint16_t pile = PutPile(kX, kY, Good::Board, 0, PileKind::Output);
    world->DropOutputPile(pile);
    EXPECT_EQ(0, world->tiles[kX][kY].object_number);
    EXPECT_EQ(Good::Nothing, world->piles[pile].good);  // a free record
}

}  // namespace
}  // namespace s3re::game
