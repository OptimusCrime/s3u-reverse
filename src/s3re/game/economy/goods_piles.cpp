// Goods piles: world->piles, numbered from 1 up to world->pile_high_water. Building::piles holds a building's three input
// piles; pile_ring is its output pile or, for a storehouse, its goods type in the low byte.

#include "game/enums/goods.h"
#include "game/enums/piles.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

using layout::kTileHasBuilding;
using layout::Pile;
using layout::Tile;

namespace {

constexpr std::uint32_t kNeighbourCount = 19;  // the first 19 entries of world->offsets (radius 0..2)
constexpr std::uint32_t kPileSlots = 3;        // Building::piles, numbered 1..3 by the callers

constexpr std::uint8_t kNoOwner = 0xff;     // Tile::owner of land nobody owns
constexpr std::uint8_t kNoBuilding = 0xff;  // PileNeighbourBuildingByteE: no building next to the pile

// Piles of kinds 0..8 (storehouse piles are kind 0) and dropped piles count
// towards a player's goods at game start; output, order and trade piles
// don't.
constexpr std::uint8_t kLastCountedPileKind = 8;

}  // namespace

// 0x4df9b0: Whether one of a building's goods piles (its input or output stock) has anything on it. Checked constantly
// by settlers deciding what to do next.
std::uint32_t CGameData::BuildingPileHasGoods(std::uint32_t building, std::uint32_t slot) {
    slot &= 0xff;
    if (slot < 1 || slot > kPileSlots) {
        return 0;
    }
    const std::uint16_t pile = buildings[building].piles[slot - 1];
    return pile != 0 && piles[pile].amount > 0 ? 1 : 0;
}

namespace {

std::uint32_t RecountPlayerGoodsBody(CGameData* world, std::uint8_t lastCountedKind) {
    for (layout::Player& player : world->players) {
        // The original clears the 36 goods words as 18 dwords (same bytes).
        for (std::uint16_t& goods : player.goods) {
            goods = 0;
        }
    }
    std::uint32_t count = world->pile_high_water;
    for (std::uint32_t number = 1; number <= count; ++number) {
        const Pile& pile = world->piles[number];
        const std::uint8_t kind = Value(pile.art);
        const std::uint8_t good = Value(pile.good);
        const bool counted = kind <= lastCountedKind || kind == Value(PileKind::Dropped);
        if (counted && good != Value(Good::Empty)) {
            const std::uint8_t owner = world->tiles[pile.x][pile.y].owner;
            if (owner != kNoOwner) {
                // (neither is range-checked)
                std::uint16_t& counter = world->players[owner].goods[good];
                counter = static_cast<std::uint16_t>(counter + pile.amount);
            }
        }
        count = world->pile_high_water;
    }
    return count;
}

}  // namespace

// 0x4ffa50: Recounts from scratch how much of each kind of goods every player has, by adding up all goods piles on
// their land. Done once at game start.
void CGameData::RecountPlayerGoods() { RecountPlayerGoodsBody(this, kLastCountedPileKind); }

// 0x505fd0: Finds the building next to a goods pile and returns the low byte of its word +0xe: for a storehouse, the
// goods type its piles hold (TakeGoodFromPile gives an emptied storehouse pile that type back).
std::uint32_t CGameData::PileNeighbourBuildingByteE(std::uint32_t pile) {
    const Pile& p = piles[pile];
    std::uint32_t building = 0;
    for (std::uint32_t i = 0; i < kNeighbourCount && building == 0; ++i) {
        const layout::MapOffset& offset = offsets[i];
        const Tile& tile = TileAtOffset(
            this, TileOffset(p.x + static_cast<std::uint32_t>(offset.dx), p.y + static_cast<std::uint32_t>(offset.dy)));
        const std::uint16_t found = tile.object_number;
        if (found != 0 && (tile.flags & kTileHasBuilding) != 0) {
            building = found;
        }
    }
    if (building == 0) {
        return kNoBuilding;
    }
    // The original reads only the low byte of the word +0xe (pile_ring).
    const std::uint8_t byteE = static_cast<std::uint8_t>(buildings[building].pile_ring);
    return ((building * 7) & 0xffffff00u) | byteE;
}

S3RE_METHOD(0x004df9b0, CGameData::BuildingPileHasGoods);
S3RE_METHOD(0x004ffa50, CGameData::RecountPlayerGoods);
S3RE_METHOD(0x00505fd0, CGameData::PileNeighbourBuildingByteE);

}  // namespace s3re::game
