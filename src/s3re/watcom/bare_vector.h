#pragma once

// The hooked constructors of WCBareVectorBase<T> alone: the original's
// compiler calls them out of line and inlines the derived constructors around
// them. The class is abstract, so C++ builds it only as a part of a derived
// one: BareVectorPart<T> adds nothing and leaves the base's vtable.

#include "system/compiler.h"
#include "watcom/value_vector.h"

#include <cstddef>
#include <cstdint>
#include <new>

namespace s3re::watcom {

template <typename T>
struct S3RE_NO_VTABLE BareVectorPart : WCBareVectorBase<T> {
    using WCBareVectorBase<T>::WCBareVectorBase;
    ~BareVectorPart() noexcept(false) override {}
};

// Only the fields of WCBareVectorBase<T> are written (length and grow, which
// a VectorBase has behind them, stay).
template <typename T>
VectorBase* ConstructBareVectorOf(VectorBase* self, std::uint32_t capacity) {
    static_assert(sizeof(BareVectorPart<T>) == offsetof(VectorBase, length));
    ::new (static_cast<void*>(self)) BareVectorPart<T>(capacity);
    return self;
}

}  // namespace s3re::watcom
