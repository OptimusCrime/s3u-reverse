#pragma once

// What Watcom's vector templates (watcom/value_vector.h) do with their elements: the class's own constructors,
// destructor and comparisons. PointedElement<T> compares the objects behind a WCPtr...Vector's pointers.

#include <cstdint>
#include <new>
#include <type_traits>

namespace s3re::watcom {

template <typename T>
struct VectorElement {
    static constexpr bool kTrivialDestructor = std::is_trivially_destructible_v<T>;
    // (A class without a default constructor: no index outside its vector is ever asked for.)
    static void Construct(T* element) {
        if constexpr (std::is_default_constructible_v<T>) {
            ::new (element) T();
        }
    }
    static void Destroy(T* element) { element->~T(); }
    static void Copy(T* to, const T& from) { ::new (to) T(from); }
    // Not 0 for true. Without a < there is no sorted vector of them.
    static std::uint32_t Equal(const T* a, const T* b) { return *a == *b ? 1 : 0; }
    static std::uint32_t Less(const T* a, const T* b) { return *a < *b ? 1 : 0; }
};

template <typename T>
struct PointedElement {
    static std::uint32_t Equal(const T* a, const T* b) { return *a == *b ? 1 : 0; }
    static std::uint32_t Less(const T* a, const T* b) { return *a < *b ? 1 : 0; }
};

}  // namespace s3re::watcom
