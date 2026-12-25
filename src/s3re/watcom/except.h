#pragma once

// WCExcept and WCIterExcept, the root classes of Watcom's containers and of
// their iterators, and what every container template shares
// (docs/virtual_containers_plan.md). The original inlines their
// constructors and destructors nearly everywhere.

#include "common/word_size.h"
#include "game/vtables.h"
#include "msvc6/virtual_class.h"

#include <type_traits>
#include <cstdint>

namespace s3re::watcom {

// The original's `long` and `unsigned long` as elements: 4 bytes on every system. Its containers of
// int and of long are different classes with vtables of their own, so they have to be different types
// in a 32-bit build. Where the compiler's long has 8 bytes the two are one class: nothing asks there.
using Long = std::conditional_t<sizeof(long) == 4, long, std::int32_t>;
using UnsignedLong = std::conditional_t<sizeof(unsigned long) == 4, unsigned long, std::uint32_t>;

// WCExcept (vtable 0x655438): the base of every container.
struct WCExcept {
    S3RE_GAME_HEAP_OPERATORS

    WCExcept() : exceptions(0) { S3RE_ORIGINAL_VTABLE(this, kWCExcept); }
    virtual ~WCExcept() noexcept(false) { S3RE_ORIGINAL_VTABLE(this, kWCExcept); }  // slot 0: 0x405360

    WCExcept(const WCExcept&) = delete;
    WCExcept& operator=(const WCExcept&) = delete;

    std::int32_t exceptions;  // +0x04 which errors throw (the error hook 0x59f200 is empty: none do)
};

// WCIterExcept (vtable 0x656a38): the base of every iterator, laid out alike.
struct WCIterExcept {
    S3RE_GAME_HEAP_OPERATORS

    WCIterExcept() : exceptions(0) { S3RE_ORIGINAL_VTABLE(this, kWCIterExcept); }
    // slot 0: 0x4281d0. The derived iterators' destructors are this one
    // (0x499620): they store no vtable of their own.
    virtual ~WCIterExcept() noexcept(false) { S3RE_ORIGINAL_VTABLE(this, kWCIterExcept); }

    WCIterExcept(const WCIterExcept&) = delete;
    WCIterExcept& operator=(const WCIterExcept&) = delete;

    std::int32_t exceptions;  // +0x04
};
static_assert(sizeof(void*) != 4 || (sizeof(WCExcept) == 8 && sizeof(WCIterExcept) == 8));

// S3RE_ORIGINAL_VTABLE for the container templates: their constructors and
// destructors call it, and every instance in the original has a
// specialization with its own vtable constant (the lists:
// watcom/value_slist_vtables.h). An instance without one doesn't compile.
// (In a 64-bit build the objects hold the compiler's vtables: nothing to store.)
template <typename Container>
#if S3RE_64BIT()
void StoreOriginalVtable(Container*) {}
#else
void StoreOriginalVtable(Container* self) = delete;
#endif

// The destructor of an object whose memory belongs to something else (a
// member that is msvc6::ObjectBytes, a hooked destructor): a direct call,
// never a virtual one (docs/virtual_classes_plan.md, section 1).
template <typename Container>
void DestroyInPlace(Container* container) {
    // (A ValueVector is only the bytes of a vector: DestroyVectorOf, watcom/vector_lifetime.h.)
    static_assert(!std::is_trivially_destructible_v<Container>, "this destructor does nothing");
    container->Container::~Container();
}

}  // namespace s3re::watcom
