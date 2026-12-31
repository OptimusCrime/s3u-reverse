#pragma once

namespace s3re::msvc6 {

// The errors of the original's standard library.
[[noreturn]] void ThrowBitsetPosition();  // std::out_of_range("invalid bitset<N> position")
[[noreturn]] void Std_Xlen();             // std::length_error("string too long")
[[noreturn]] void Std_Xran();             // std::out_of_range("invalid string position")

}  // namespace s3re::msvc6
