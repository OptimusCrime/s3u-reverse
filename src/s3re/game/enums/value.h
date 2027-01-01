#pragma once

// Value(E): an enum's underlying integer; Truncated<E>(wide): the way back. Part of game/enums.h (the
// umbrella; see its header comment for the conventions of all enums).

#include <initializer_list>
#include <algorithm>
#include <type_traits>

namespace s3re::game {

// The value of an enum as its underlying integer (table indexes, calls of
// original functions, comparisons with raw fields).
template <typename E>
constexpr std::underlying_type_t<E> Value(E value) {
    return static_cast<std::underlying_type_t<E>>(value);
}

// The enum value in the low bits of a wider number: where the original
// stores only the low byte of a register into a category field.
template <typename E, typename Wide>
constexpr E Truncated(Wide value) {
    return static_cast<E>(static_cast<std::underlying_type_t<E>>(value));
}

// Whether the value is one of several.
template <typename T>
constexpr bool IsOneOf(T value, std::initializer_list<std::type_identity_t<T>> values) {
    return std::find(values.begin(), values.end(), value) != values.end();
}

}  // namespace s3re::game
