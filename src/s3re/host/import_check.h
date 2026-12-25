#pragma once

// The game's own declarations of Windows functions (S3RE_IMPORT) against
// Windows' real ones: in a 64-bit build a parameter declared as a 32-bit number
// that is a pointer, a handle or a size there would be cut without a word, so
// every parameter and result must have the same size. (In 32-bit the original's
// stack layout already checks that.)

#include "common/word_size.h"

#include <cstddef>
#include <type_traits>

namespace s3re::host {

#if S3RE_64BIT()
template <typename A, typename B>
constexpr bool SameSize() {
    // (a reference is passed as a pointer)
    constexpr std::size_t a = std::is_reference_v<A> ? sizeof(void*) : sizeof(A);
    constexpr std::size_t b = std::is_reference_v<B> ? sizeof(void*) : sizeof(B);
    return a == b && std::is_floating_point_v<A> == std::is_floating_point_v<B>;
}

// A result may also be a part of a longer number (an LRESULT nobody reads), or
// be declared where Windows returns nothing (never read either).
template <typename A, typename B>
constexpr bool ResultFits() {
    if constexpr (std::is_void_v<A> || std::is_void_v<B>) {
        return true;
    } else {
        return SameSize<A, B>() || (std::is_integral_v<A> && std::is_integral_v<B> && sizeof(A) < sizeof(B));
    }
}

template <typename Ours, typename Real>
struct SameShape : std::false_type {};
template <typename R1, typename... A1, typename R2, typename... A2>
    requires(sizeof...(A1) == sizeof...(A2))
struct SameShape<R1 (*)(A1...), R2 (*)(A2...)>
    : std::bool_constant<ResultFits<R1, R2>() && (SameSize<A1, A2>() && ...)> {};
template <typename R1, typename... A1, typename R2, typename... A2>
    requires(sizeof...(A1) == sizeof...(A2))
struct SameShape<R1 (*)(A1..., ...), R2 (*)(A2..., ...)>
    : std::bool_constant<ResultFits<R1, R2>() && (SameSize<A1, A2>() && ...)> {};
template <typename Real>
struct SameShape<void*, Real> : std::true_type {};  // only its address is used
#endif

template <typename Ours, typename Real>
Ours ImportAs(Real* function) {
#if S3RE_64BIT()
    static_assert(SameShape<Ours, Real*>::value, "a parameter or the result has another size in Windows");
#endif
    return reinterpret_cast<Ours>(function);
}

}  // namespace s3re::host
