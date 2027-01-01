#pragma once

// S3.EXE's constant tables (game/tables.h) are empty without the game's files: a test writes the entries its code reads.

#include "game/global_access.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <type_traits>

namespace s3re::game {

// Writes `values` into the table, from element `first` on (counted in the table's innermost elements).
template <typename T, std::uint8_t* Bytes, std::uintptr_t Address>
void SetTable(const GameConstant<T, Bytes, Address>& /*table*/, std::size_t first,
              std::initializer_list<std::remove_cv_t<std::remove_all_extents_t<T>>> values) {
    std::uint8_t* to = Bytes + kConstantMargin + first * sizeof(*values.begin());
    for (const auto& value : values) {
        std::memcpy(to, &value, sizeof(value));
        to += sizeof(value);
    }
}

}  // namespace s3re::game
