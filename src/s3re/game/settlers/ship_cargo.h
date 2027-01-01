#pragma once

// What a trade ship carries: up to four places of one kind of goods each. The settler's record keeps the kinds in the bytes of
// saved_animation (places 0, 1) and saved_counter (2, 3), the amounts in half bytes.

#include "game/layout.h"

#include <cstdint>

namespace s3re::game {

constexpr std::uint32_t kShipCargoPlaces = 4;

struct ShipCargo {
    std::uint32_t good;
    std::uint32_t amount;  // 0: the place is empty
};

inline ShipCargo ShipCargoAt(const layout::Settler& ship, std::uint32_t place) {
    const std::uint32_t goods = place < 2 ? ship.saved_animation : ship.saved_counter;
    const std::uint32_t amounts = place < 2 ? ship.cargo_amounts01 : ship.cargo_amounts23;
    const bool second = place % 2 != 0;
    return {(second ? goods >> 8 : goods) & 0xff, second ? amounts >> 4 : amounts & 0x0f};
}

// Into a place that is empty (the original adds the bits to what is there); a fifth place does not exist.
inline void AddShipCargo(layout::Settler& ship, std::uint32_t place, Good good, std::uint8_t amount) {
    const bool second = place % 2 != 0;
    const auto goodBits = static_cast<std::uint32_t>(Value(good)) << (second ? 8 : 0);
    const auto amountBits = static_cast<std::uint8_t>(amount << (second ? 4 : 0));
    if (place < 2) {
        ship.saved_animation |= goodBits;
        ship.cargo_amounts01 |= amountBits;
    } else if (place < kShipCargoPlaces) {
        ship.saved_counter |= static_cast<std::uint16_t>(goodBits);
        ship.cargo_amounts23 |= amountBits;
    }
}

inline void ClearShipCargo(layout::Settler& ship) {
    ship.saved_animation = 0;
    ship.cargo_amounts01 = 0;
    ship.saved_counter = 0;
    ship.cargo_amounts23 = 0;
}

}  // namespace s3re::game
