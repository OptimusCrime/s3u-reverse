#pragma once

// The game's lists in one block of memory: a std::vector with the few operations the original's library
// (Watcom's WCValOrderedVector, WCValSortedVector and their pointer versions) had besides.
//
// The original's behaviour that is kept, as somebody can see it:
// - An index outside the list means the nearest element; an empty list gets one first (At).
// - A full list grows by five. Some elements are not the same after a copy (DirkPlayer loses its typed keys, a
//   PlayerIndex clones its protocol), so it matters when they are moved to a new block.
// - A sorted list is searched by halves without a check that its order holds: CPlayer's `<` is no strict order.

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

namespace s3re::containers {

// How a list compares its elements: by their own == and <.
struct ByValue {
    template <typename T>
    static bool Equal(const T& a, const T& b) {
        return a == b;
    }
    template <typename T>
    static bool Less(const T& a, const T& b) {
        return a < b;
    }
};

// A list of pointers: by == and < of what they point to.
struct ByPointee {
    template <typename T>
    static bool Equal(const T* a, const T* b) {
        return *a == *b;
    }
    template <typename T>
    static bool Less(const T* a, const T* b) {
        return *a < *b;
    }
};

inline constexpr std::int32_t kNotFound = -1;

template <typename T, typename Compare = ByValue>
class Vector : private std::vector<T> {
    using Base = std::vector<T>;

public:
    using value_type = T;
    using Base::back;
    using Base::begin;
    using Base::data;
    using Base::empty;
    using Base::end;
    using Base::front;

    static constexpr std::uint32_t kFirstCapacity = 10;
    static constexpr std::uint32_t kGrowth = 5;

    explicit Vector(std::uint32_t capacity = kFirstCapacity) { Base::reserve(capacity); }
    Vector(const Vector& other) : Base() {
        Base::reserve(other.capacity());
        Base::insert(Base::end(), other.begin(), other.end());
    }
    Vector(Vector&& other) noexcept = default;
    Vector& operator=(const Vector& other) {
        Vector copy(other);
        Base::swap(copy);
        return *this;
    }
    Vector& operator=(Vector&& other) noexcept = default;
    ~Vector() = default;

    std::uint32_t size() const { return static_cast<std::uint32_t>(Base::size()); }

    // No check, unlike At.
    T& operator[](std::uint32_t index) { return Base::operator[](index); }
    const T& operator[](std::uint32_t index) const { return Base::operator[](index); }

    // The element at `index`, else the nearest one; an empty list gets one first.
    T& At(std::int32_t index) {
        if (empty()) {
            if (Base::capacity() == 0) {
                Base::reserve(1);
            }
            Base::emplace_back();
        }
        return Base::operator[](Nearest(index));
    }
    // A copy of it, or a new one if the list is empty.
    T ValueAt(std::int32_t index) const { return empty() ? T() : Base::operator[](Nearest(index)); }

    // The first element equal to `value` from `start` on, or kNotFound.
    std::int32_t IndexOf(const T& value, std::int32_t start = 0) const {
        for (std::int32_t i = start; i < Count(); ++i) {
            if (Compare::Equal(Base::operator[](i), value)) {
                return i;
            }
        }
        return kNotFound;
    }
    bool Contains(const T& value) const { return IndexOf(value) != kNotFound; }

    // (`value` is none of the list's own elements: the list may move to a new block first.)
    void Append(const T& value) { Put(Count(), value); }
    void Append(T&& value) { Put(Count(), std::move(value)); }
    // Before the element at `index`; before the first one: at the start, behind the last one: at the end.
    void InsertAt(std::int32_t index, const T& value) { Put(index, value); }
    void InsertAt(std::int32_t index, T&& value) { Put(index, std::move(value)); }
    // The element at `index`, or the nearest one; nothing in an empty list.
    void RemoveAt(std::int32_t index) {
        if (!empty()) {
            Base::erase(Base::begin() + Nearest(index));
        }
    }
    // Only the first `count` elements stay.
    void Shorten(std::uint32_t count) {
        while (size() > count) {
            Base::pop_back();
        }
    }
    // Empty, without its memory.
    void Clear() { Base().swap(*this); }

protected:
    std::int32_t Count() const { return static_cast<std::int32_t>(Base::size()); }

private:
    std::uint32_t Nearest(std::int32_t index) const {
        return static_cast<std::uint32_t>(std::clamp(index, 0, Count() - 1));
    }
    // By hand and not by std::vector's insert, which may copy the value once more.
    template <typename Value>
    void Put(std::int32_t index, Value&& value) {
        if (Base::size() == Base::capacity()) {
            Base::reserve(Base::capacity() + kGrowth);
        }
        const std::int32_t at = std::clamp(index, 0, Count());
        if (at == Count()) {
            Base::push_back(std::forward<Value>(value));
        } else {
            Base::push_back(std::move(Base::back()));
            std::move_backward(Base::begin() + at, Base::end() - 2, Base::end() - 1);
            Base::operator[](at) = std::forward<Value>(value);
        }
    }
};

// A list in the order of its elements' <; equal ones in the order they came. (InsertAt and Append put an element
// where they are told, as the original's do.)
template <typename T, typename Compare = ByValue>
class SortedVector : public Vector<T, Compare> {
public:
    using Vector<T, Compare>::Vector;

    // An element equal to `value`, or kNotFound.
    std::int32_t IndexOf(const T& value) const {
        if (this->empty()) {
            return kNotFound;
        }
        const std::int32_t at = Search(value);
        return Compare::Equal(value, (*this)[at]) ? at : kNotFound;
    }
    bool Contains(const T& value) const { return IndexOf(value) != kNotFound; }

    // At its place, behind the equal ones; returns the place.
    std::int32_t Insert(const T& value) {
        const std::int32_t at = InsertPosition(value);
        this->InsertAt(at, value);
        return at;
    }
    std::int32_t Insert(T&& value) {
        const std::int32_t at = InsertPosition(value);
        this->InsertAt(at, std::move(value));
        return at;
    }

private:
    // The first element that is not less than `value`; the last one if all are.
    std::int32_t Search(const T& value) const {
        std::int32_t low = 0;
        std::int32_t high = this->Count() - 1;
        while (low < high) {
            const std::int32_t middle = low + (high - low) / 2;
            if (Compare::Less((*this)[middle], value)) {
                low = middle + 1;
            } else {
                high = middle;
            }
        }
        return low;
    }
    std::int32_t InsertPosition(const T& value) const {
        if (this->empty()) {
            return 0;
        }
        std::int32_t at = Search(value);
        if (Compare::Equal(value, (*this)[at])) {
            while (at < this->Count() && Compare::Equal((*this)[at], value)) {
                ++at;
            }
        } else if (Compare::Less((*this)[at], value)) {
            ++at;
        }
        return at;
    }
};

// Lists of pointers to objects, compared by the objects. They don't own them.
template <typename T>
using PointerVector = Vector<T*, ByPointee>;
template <typename T>
using SortedPointerVector = SortedVector<T*, ByPointee>;

// Deletes the objects of a list that owns them, from the first on. Each is taken out before it goes: what its
// destructor does finds only the others in the list.
template <typename T>
void DeleteAll(Vector<T*>& list) {
    while (!list.empty()) {
        T* const first = list.front();
        list.RemoveAt(0);
        delete first;
    }
}

}  // namespace s3re::containers
