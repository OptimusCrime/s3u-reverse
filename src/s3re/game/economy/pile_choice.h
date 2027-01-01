#pragma once

#include "game/enums/piles.h"
#include "game/replacements.h"
#include "game/world.h"

#include <cstdint>

namespace s3re::game {

struct PileChoice {
    std::uint32_t pile = 0;  // 0: none
    std::uint32_t score = 0xffffffffu;
};

// The pile of an area from which a building should get a unit of `good`: the lowest score among those with units no carrier
// has taken yet. A building's output pile scores its distance, every other pile twice the sum of the distance and the units
// left beyond the next one, five tiles each (so that small piles go first).
inline PileChoice BestPileFor(const CGameData* world, const layout::Area& area, std::uint32_t good,
                              const layout::Building& building) {
    PileChoice best;
    for (std::uint32_t number = area.piles_by_goods[good]; number != 0; number = world->piles[number].next) {
        const layout::Pile& pile = world->piles[number];
        if (pile.amount == pile.leaving) {
            continue;
        }
        std::uint32_t score = TileDistance(building.x, building.y, pile.x, pile.y);
        if (pile.art != PileKind::Output) {
            score =
                2 * (score + 5 * std::uint32_t{pile.amount}) - 10 * (std::uint32_t{pile.leaving} + 1);  // (may wrap)
        }
        if (score < best.score) {
            best = {number, score};
        }
    }
    return best;
}

}  // namespace s3re::game
