#pragma once

// Watcom's vector templates as C++ classes (docs/history/virtual_containers_plan.md),
// with the library's names and bases (RTTI, re/classes.json):
//
//   WCExcept <- WCBareVectorBase<T>            the block: data, capacity, filled
//            <- WCVectorBase<T>                length, grow
//            <- WCOrderedVectorBase<T>         finds the next equal element
//               <- WCValOrderedVector<T>
//               <- WCPtrVectorBase<T, WCOrderedVectorBase<void*>> <- WCPtrOrderedVector<T>
//            <- WCSortedVectorBase<T>          finds by binary search
//               <- WCValSortedVector<T>
//               <- WCPtrVectorBase<T, WCSortedVectorBase<void*>> <- WCPtrSortedVector<T>
//
// Slots (`-`: _purecall):
//
//   class                  0 (deleting ~)  1 InitUpTo  2 Equivalent  3 Find  4 LessThan
//   WCBareVectorBase       -               own
//   WCVectorBase           -               ^           -             -
//   WCOrderedVectorBase    -               ^           -             own
//   WCSortedVectorBase     -               ^           -             own     -
//   WCPtrVectorBase        -               ^           -             ^       (-)
//   WCVal..., WCPtr...     own             ^           own           ^       (own)
//
// How an element is constructed, destroyed, copied and compared is its
// VectorElement<T> (watcom/vector_elements.h).
//
// The plain structs (watcom/vector_base.h: PtrVector, VectorBase,
// ValueVector<T>) are the same bytes for code that isn't converted yet and
// for the functions the original's linker folded for several element types;
// Plain() is the way from a vector to them.

#include "msvc6/game_heap.h"
#include "watcom/error_hook.h"
#include "watcom/except.h"
#include "watcom/same_container.h"
#include "watcom/vector_base.h"
#include "watcom/vector_elements.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

namespace s3re::watcom {

// How Find looks for an element (its second argument). An ordered vector
// ignores it.
enum class FindMode : std::int32_t {
    First = 0,      // the first equal element (what the game passes for it)
    Any = 1,        // an equal element
    AtIndex = 2,    // only the element at *index
    AfterLast = 3,  // behind the last equal one: where to insert the element
};

template <typename T>
struct WCBareVectorBase : WCExcept {
    using Element = T;

    explicit WCBareVectorBase(std::uint32_t initialCapacity);
    // The original's copy: the block has the source's capacity.
    explicit WCBareVectorBase(const WCBareVectorBase& from);
    ~WCBareVectorBase() noexcept(false) override = 0;
    // Constructs the elements filled..last in place; filled = last + 1.
    // slot 1: 0x40a1d0, 0x414650, 0x414b10, 0x428e50, 0x429040, 0x4293d0, 0x44d050, 0x44d460, 0x44d960, 0x44dc90,
    // 0x44dee0, 0x462d70, 0x463350, 0x463960, 0x541710, 0x5b8040, 0x5b82f0, 0x5bdc70, 0x5de4f0, 0x5deae0, 0x5df410,
    // 0x5dff30, 0x60a0f0, 0x60a7e0, 0x60ad90
    virtual void InitUpTo(std::int32_t last);

    T* Elements() const { return data; }
    void SetElements(T* elements) { data = elements; }
    // No check, unlike the library's operator[].
    T& operator[](std::uint32_t index) const { return data[index]; }

    T* data;                 // +0x08 the element block (null: none)
    std::uint32_t capacity;  // +0x0c
    std::int32_t filled;     // +0x10 the elements constructed in the block
};

template <typename T>
struct WCVectorBase : WCBareVectorBase<T> {
    WCVectorBase(std::uint32_t initialCapacity, std::uint32_t growBy)
        : WCBareVectorBase<T>(initialCapacity), length(0), grow(growBy) {
    }
    explicit WCVectorBase(const WCVectorBase& from)
        : WCBareVectorBase<T>(from), length(this->data != nullptr ? from.length : 0), grow(from.grow) {
    }
    ~WCVectorBase() noexcept(false) override = 0;
    // Whether *a == *b (not 0), by the elements' addresses.
    virtual std::uint32_t Equivalent(const T* a, const T* b) const = 0;  // slot 2
    // Not 0: found, and its index is in *index.
    virtual std::uint32_t Find(const T* value, FindMode mode, std::int32_t* index) const = 0;  // slot 3

    // The same object as the plain struct.
    using PlainVector = typename PlainVectorOf<T>::Type;
    PlainVector* Plain() { return SameContainer<PlainVector>(this); }
    const PlainVector* Plain() const { return const_cast<WCVectorBase*>(this)->Plain(); }

    // Room for `n` elements; those beyond are destroyed.
    void Resize(std::uint32_t n);
    // Behind the last element at most; a full vector that doesn't grow stays
    // as it is.
    void InsertAt(std::int32_t index, const T& value);
    void RemoveAt(std::int32_t index);
    void Append(const T& value) { InsertAt(static_cast<std::int32_t>(length), value); }
    void Clear() {
        Resize(0);
        length = 0;
    }
    bool Contains(const T& value) const {
        std::int32_t index = 0;
        return length != 0 && Find(&value, FindMode::First, &index) != 0;
    }
    // A copy of the element at `index`, or of the nearest one there is; a new
    // one if there is none.
    T Nearest(std::int32_t index) const {
        return length == 0 ? T() : this->data[std::clamp(index, 0, static_cast<std::int32_t>(length) - 1)];
    }
    // Its elements, for a range-based for.
    // The original's operator[]: outside the list the nearest element, an
    // empty list gets one first.
    T& Checked(std::int32_t index) {
        if (length != 0) {
            return this->data[std::clamp(index, 0, static_cast<std::int32_t>(length) - 1)];
        }
        if (this->capacity == 0) {
            Resize(1);
        }
        this->InitUpTo(0);
        length = 1;
        return this->data[0];
    }
    T* begin() const { return this->data; }
    T* end() const { return this->data + length; }

    void Swap(WCVectorBase& other) {
        std::swap(this->data, other.data);
        std::swap(this->capacity, other.capacity);
        std::swap(this->filled, other.filled);
        std::swap(length, other.length);
        std::swap(grow, other.grow);
    }

    std::uint32_t length;  // +0x14
    std::uint32_t grow;    // +0x18 how many elements a full vector grows by (0: it doesn't)
};

template <typename T>
struct WCOrderedVectorBase : WCVectorBase<T> {
    WCOrderedVectorBase(std::uint32_t initialCapacity, std::uint32_t growBy)
        : WCVectorBase<T>(initialCapacity, growBy) {
    }
    explicit WCOrderedVectorBase(const WCOrderedVectorBase& from) : WCVectorBase<T>(from) {
    }
    ~WCOrderedVectorBase() noexcept(false) override = 0;
    // The first element equal to *value from *index on.
    // slot 3: 0x40a220, 0x4295a0, 0x437c30, 0x44dc30, 0x44e2a0, 0x462e60, 0x468550, 0x499b30, 0x499da0, 0x5b8290,
    // 0x5b83e0, 0x5de970, 0x5df140, 0x5df740
    std::uint32_t Find(const T* value, FindMode mode, std::int32_t* index) const override;
};

template <typename T>
struct WCSortedVectorBase : WCVectorBase<T> {
    WCSortedVectorBase(std::uint32_t initialCapacity, std::uint32_t growBy)
        : WCVectorBase<T>(initialCapacity, growBy) {
    }
    explicit WCSortedVectorBase(const WCSortedVectorBase& from) : WCVectorBase<T>(from) {
    }
    ~WCSortedVectorBase() noexcept(false) override = 0;
    // The element equal to *value, by binary search (FindMode); AfterLast
    // sets *index also when there is none.
    // slot 3: 0x437eb0, 0x44d330, 0x44d730, 0x44d850, 0x4585f0, 0x463840, 0x541790, 0x5bdd60, 0x5e0280
    std::uint32_t Find(const T* value, FindMode mode, std::int32_t* index) const override;
    // Whether *a < *b (not 0).
    virtual std::uint32_t LessThan(const T* a, const T* b) const = 0;  // slot 4
    // At its place, behind the equal ones.
    void Insert(const T& value) {
        std::int32_t index = 0;
        if (this->length != 0) {
            Find(&value, FindMode::AfterLast, &index);
        }
        this->InsertAt(index, value);
    }
};

template <typename T>
struct WCValOrderedVector : WCOrderedVectorBase<T> {
    explicit WCValOrderedVector(std::uint32_t initialCapacity = 10, std::uint32_t growBy = 5)
        : WCOrderedVectorBase<T>(initialCapacity, growBy) {
    }
    WCValOrderedVector(WCValOrderedVector&& from) : WCValOrderedVector(0, 0) { this->Swap(from); }
    WCValOrderedVector(const WCValOrderedVector& from) : WCOrderedVectorBase<T>(from) {
    }
    WCValOrderedVector& operator=(const WCValOrderedVector& from) {
        WCValOrderedVector copy(from);
        this->Swap(copy);
        return *this;
    }
    // An empty vector, then copyContents(this, &from): the copies the original
    // makes with the library's assignment instead.
    template <typename CopyContents>
    WCValOrderedVector(const WCValOrderedVector& from, CopyContents copyContents) : WCValOrderedVector(0, 0) {
        copyContents(this->Plain(), from.Plain());
    }
    ~WCValOrderedVector() noexcept(false) override {}
    // slot 2: 0x409bd0, 0x427fc0, 0x437530, 0x44c4a0, 0x44ca80, 0x44cb00, 0x44cbc0, 0x44cc80, 0x462850, 0x4682f0,
    // 0x499050, 0x5b7aa0, 0x5b7bf0, 0x5dd740, 0x5dd880, 0x5ddb60, 0x609920, 0x609ce0
    std::uint32_t Equivalent(const T* a, const T* b) const override { return VectorElement<T>::Equal(a, b); }
};

template <typename T>
struct WCValSortedVector : WCSortedVectorBase<T> {
    explicit WCValSortedVector(std::uint32_t initialCapacity = 10, std::uint32_t growBy = 5)
        : WCSortedVectorBase<T>(initialCapacity, growBy) {
    }
    WCValSortedVector(WCValSortedVector&& from) : WCValSortedVector(0, 0) { this->Swap(from); }
    WCValSortedVector(const WCValSortedVector& from) : WCSortedVectorBase<T>(from) {
    }
    WCValSortedVector& operator=(const WCValSortedVector& from) {
        WCValSortedVector copy(from);
        this->Swap(copy);
        return *this;
    }
    // An empty vector, then copyContents(this, &from): the copies the original
    // makes with the library's assignment instead.
    template <typename CopyContents>
    WCValSortedVector(const WCValSortedVector& from, CopyContents copyContents) : WCValSortedVector(0, 0) {
        copyContents(this->Plain(), from.Plain());
    }
    ~WCValSortedVector() noexcept(false) override {}
    // slot 2: 0x409bd0, 0x427fc0, 0x44c4a0, 0x44ca80, 0x462960, 0x541650, 0x5ddb60
    std::uint32_t Equivalent(const T* a, const T* b) const override { return VectorElement<T>::Equal(a, b); }
    // slot 4: 0x414180, 0x437550, 0x44c4c0, 0x44c910, 0x462980, 0x472420, 0x541670, 0x5bdbb0, 0x5ddb80
    std::uint32_t LessThan(const T* a, const T* b) const override { return VectorElement<T>::Less(a, b); }
};

// Vectors of pointers to T, on the void* vectors. Base:
// WCOrderedVectorBase<void*> or WCSortedVectorBase<void*>.
template <typename T, typename Base>
struct WCPtrVectorBase : Base {
    WCPtrVectorBase(std::uint32_t initialCapacity, std::uint32_t growBy) : Base(initialCapacity, growBy) {
    }
    explicit WCPtrVectorBase(const WCPtrVectorBase& from) : Base(from) {}
    ~WCPtrVectorBase() noexcept(false) override = 0;

    T* At(std::uint32_t index) const { return static_cast<T*>(this->data[index]); }  // (no check)
};

template <typename T>
struct WCPtrOrderedVector : WCPtrVectorBase<T, WCOrderedVectorBase<void*>> {
    explicit WCPtrOrderedVector(std::uint32_t initialCapacity = 10, std::uint32_t growBy = 5)
        : WCPtrVectorBase<T, WCOrderedVectorBase<void*>>(initialCapacity, growBy) {
    }
    WCPtrOrderedVector(const WCPtrOrderedVector& from)
        : WCPtrVectorBase<T, WCOrderedVectorBase<void*>>(from) {
    }
    WCPtrOrderedVector(WCPtrOrderedVector&& from) : WCPtrOrderedVector(0, 0) { this->Swap(from); }
    WCPtrOrderedVector& operator=(const WCPtrOrderedVector& from) {
        WCPtrOrderedVector copy(from);
        this->Swap(copy);
        return *this;
    }
    ~WCPtrOrderedVector() noexcept(false) override {}
    // slot 2: 0x472220, 0x472340
    std::uint32_t Equivalent(void* const* a, void* const* b) const override {
        return PointedElement<T>::Equal(static_cast<T*>(*a), static_cast<T*>(*b));
    }
};

template <typename T>
struct WCPtrSortedVector : WCPtrVectorBase<T, WCSortedVectorBase<void*>> {
    explicit WCPtrSortedVector(std::uint32_t initialCapacity = 10, std::uint32_t growBy = 5)
        : WCPtrVectorBase<T, WCSortedVectorBase<void*>>(initialCapacity, growBy) {
    }
    WCPtrSortedVector(const WCPtrSortedVector& from)
        : WCPtrVectorBase<T, WCSortedVectorBase<void*>>(from) {
    }
    WCPtrSortedVector(WCPtrSortedVector&& from) : WCPtrSortedVector(0, 0) { this->Swap(from); }
    WCPtrSortedVector& operator=(const WCPtrSortedVector& from) {
        WCPtrSortedVector copy(from);
        this->Swap(copy);
        return *this;
    }
    ~WCPtrSortedVector() noexcept(false) override {}
    // slot 2: 0x462ac0, 0x472180, 0x4722a0, 0x5f3da0
    std::uint32_t Equivalent(void* const* a, void* const* b) const override {
        return PointedElement<T>::Equal(static_cast<T*>(*a), static_cast<T*>(*b));
    }
    // slot 4: 0x462ae0, 0x4721a0, 0x4722c0, 0x5f3dc0
    std::uint32_t LessThan(void* const* a, void* const* b) const override {
        return PointedElement<T>::Less(static_cast<T*>(*a), static_cast<T*>(*b));
    }
};

// A plain vector struct (a hooked function's `this`) as its class.
template <typename Vector>
Vector* VectorOf(VectorBase* plain) {
    return SameContainer<Vector>(plain);
}

template <typename T>
WCBareVectorBase<T>::WCBareVectorBase(std::uint32_t initialCapacity)
    : data(nullptr), capacity(initialCapacity), filled(0) {
    if (capacity != 0) {
        data = static_cast<T*>(msvc6::GameOperatorNew(capacity * sizeof(T)));
        if (data == nullptr) {
            capacity = 0;
        }
    }
}

template <typename T>
WCBareVectorBase<T>::WCBareVectorBase(const WCBareVectorBase& from)
    : data(nullptr), capacity(from.capacity), filled(from.filled) {
    this->exceptions = from.exceptions;
    if (static_cast<std::int32_t>(from.capacity) > 0) {
        data = static_cast<T*>(msvc6::GameOperatorNew(from.capacity * sizeof(T)));
        if (data == nullptr) {
            filled = 0;
            capacity = 0;
            ErrorHook(this);
        } else {
            for (std::int32_t i = 0; i < filled; ++i) {
                VectorElement<T>::Copy(data + i, from.data[i]);
            }
        }
    }
}

// (The derived classes' destructors do nothing the original shows: it stores
// their vtables nowhere, only this one's.)
template <typename T>
WCBareVectorBase<T>::~WCBareVectorBase() noexcept(false) {
    if (data != nullptr) {
        ErrorHook(this);
        if constexpr (!VectorElement<T>::kTrivialDestructor) {
            for (std::int32_t i = 0; i < filled; ++i) {
                VectorElement<T>::Destroy(data + i);
            }
        }
        msvc6::GameOperatorDelete(data);
    }
}

template <typename T>
void WCBareVectorBase<T>::InitUpTo(std::int32_t last) {
    if (filled > last) {
        return;
    }
    if constexpr (!VectorElement<T>::kTrivialConstructor) {
        // Counted with wrap-around, as the original's loop.
        auto index = static_cast<std::uint32_t>(filled);
        for (std::uint32_t remaining = static_cast<std::uint32_t>(last) - index + 1; remaining != 0; --remaining, ++index) {
            T* const element = data + index;
            if (element != nullptr) {
                VectorElement<T>::Construct(element, last);
            }
        }
    }
    filled = last + 1;
}

template <typename T>
WCVectorBase<T>::~WCVectorBase() noexcept(false) {
}

template <typename T>
void WCVectorBase<T>::Resize(std::uint32_t n) {
    T* const block = n != 0 ? static_cast<T*>(msvc6::GameOperatorNew(n * sizeof(T))) : nullptr;
    const std::int32_t keep = std::min(this->filled, static_cast<std::int32_t>(n));
    for (std::int32_t i = 0; i < keep; ++i) {
        VectorElement<T>::Copy(block + i, this->data[i]);
    }
    if constexpr (!VectorElement<T>::kTrivialDestructor) {
        for (std::int32_t i = 0; i < this->filled; ++i) {
            VectorElement<T>::Destroy(this->data + i);
        }
    }
    msvc6::GameOperatorDelete(this->data);
    this->data = block;
    this->filled = keep;
    this->capacity = n;
    length = std::min(length, n);
}

template <typename T>
void WCVectorBase<T>::InsertAt(std::int32_t index, const T& value) {
    if (length == this->capacity) {
        if (grow == 0) {
            return;
        }
        Resize(this->capacity + grow);
    }
    const auto count = static_cast<std::int32_t>(length);
    const std::int32_t at = std::clamp(index, 0, count);
    T* const elements = this->data;
    if (at == count) {
        VectorElement<T>::Copy(elements + at, value);
    } else {
        VectorElement<T>::Copy(elements + count, elements[count - 1]);
        std::copy_backward(elements + at, elements + count - 1, elements + count);
        elements[at] = value;
    }
    ++length;
    ++this->filled;
}

template <typename T>
void WCVectorBase<T>::RemoveAt(std::int32_t index) {
    T* const elements = this->data;
    std::move(elements + index + 1, elements + length, elements + index);
    if constexpr (!VectorElement<T>::kTrivialDestructor) {
        VectorElement<T>::Destroy(elements + length - 1);
    }
    --length;
    --this->filled;
}

template <typename T>
WCOrderedVectorBase<T>::~WCOrderedVectorBase() noexcept(false) {
}

template <typename T>
std::uint32_t WCOrderedVectorBase<T>::Find(const T* value, FindMode, std::int32_t* index) const {
    for (std::int32_t i = *index; i < static_cast<std::int32_t>(this->length); ++i) {
        if (this->Equivalent(this->data + i, value) != 0) {
            *index = i;
            return 1;
        }
    }
    return 0;
}

template <typename T>
WCSortedVectorBase<T>::~WCSortedVectorBase() noexcept(false) {
}

template <typename T>
std::uint32_t WCSortedVectorBase<T>::Find(const T* value, FindMode mode, std::int32_t* index) const {
    const auto count = [this] { return static_cast<std::int32_t>(this->length); };
    if (mode == FindMode::AtIndex) {
        const std::int32_t i = *index;
        return i < count() && this->Equivalent(this->data + i, value) != 0 ? 1 : 0;
    }
    std::int32_t lo = 0;
    std::int32_t hi = count() - 1;
    while (lo < hi) {
        const std::int32_t mid = lo + (hi - lo) / 2;
        if (this->LessThan(this->data + mid, value) != 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    // The arguments in this order, and data[0] also of an empty vector.
    if (this->Equivalent(value, this->data + lo) != 0) {
        if (mode == FindMode::AfterLast) {
            while (lo < count() && this->Equivalent(this->data + lo, value) != 0) {
                ++lo;
            }
        }
        *index = lo;
        return 1;
    }
    if (mode == FindMode::AfterLast) {
        if (this->LessThan(this->data + lo, value) != 0) {
            ++lo;
        }
        *index = lo;
    }
    return 0;
}

template <typename T, typename Base>
WCPtrVectorBase<T, Base>::~WCPtrVectorBase() noexcept(false) {
}

}  // namespace s3re::watcom


namespace s3re::watcom {

static_assert(sizeof(WCValOrderedVector<int>) == sizeof(VectorBase));
static_assert(offsetof(WCValOrderedVector<int>, data) == offsetof(VectorBase, data));
static_assert(offsetof(WCValOrderedVector<int>, grow) == offsetof(VectorBase, grow));

}  // namespace s3re::watcom
