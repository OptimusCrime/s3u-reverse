#pragma once

namespace s3re::msvc6 {

// The error of the original's standard library.
[[noreturn]] void ThrowBitsetPosition();  // std::out_of_range("invalid bitset<N> position")

}  // namespace s3re::msvc6
