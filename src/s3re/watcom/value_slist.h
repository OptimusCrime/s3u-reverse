#pragma once

// Watcom's singly linked list templates as C++ classes
// (docs/virtual_containers_plan.md). The bases and names are the library's
// (RTTI, re/classes.json); the original's folded code for all instances is
// in IsvSList (watcom/isv_slist.h). Slots:
//
//   class                       0 (deleting ~)   1 DestroyLink        2 Equivalent
//   WCIsvSListBase<link<T>>     _purecall        0x428300             -
//   WCValListBase<T, ...>       _purecall        0x5b7ff0 (8-byte     _purecall
//                                                links), 0x429000,
//                                                0x5dfe40
//   WCValSList<T>, WCStack<T>,  own              WCValListBase's      T's ==
//   WCQueue<T>
//   WCPtrListBase<T>            _purecall        WCValListBase's      WCValSList<T*>'s
//   WCPtrSList<T>               own              WCValListBase's      the objects' ==

#include "game/call.h"
#include "game/debug_log.h"
#include "msvc6/game_heap.h"
#include "watcom/error_hook.h"
#include "watcom/isv_slist.h"

#include <cstdint>
#include <cstring>
#include <memory>
#include <type_traits>

namespace s3re::watcom {

// A link of a value list (WCNIsvSLink<T>): the next link, then the value.
template <typename T>
struct ValueLink : SLinkBase {
    T value;
};

// Whether two objects of a pointer list are the same (their operator==,
// Win32::CWin32Waitable's 0x60c500: the same address). A class with another
// one has a specialization next to it (CGameThread, thread_layout.h).
template <typename T>
struct ListedObject {
    static bool Same(T& a, T& b) { return std::addressof(a) == std::addressof(b); }
};

// T: the element. (Watcom's parameter is the link class, WCNIsvSLink<T>.)
template <typename T>
struct WCIsvSListBase : IsvSList {
    WCIsvSListBase() { StoreOriginalVtable(this); }
    ~WCIsvSListBase() noexcept(false) override = 0;
    std::uint32_t DestroyLink(SLink* link) override;  // slot 1: 0x428300 (never the final overrider)
};

template <typename T>
struct WCValListBase : WCIsvSListBase<T> {
    WCValListBase(IsvSList::Allocator allocate, IsvSList::Deallocator deallocate) {
        this->allocator = allocate;
        this->deallocator = deallocate;
        StoreOriginalVtable(this);
    }
    ~WCValListBase() noexcept(false) override = 0;
    std::uint32_t DestroyLink(SLink* link) override;                   // slot 1: 0x5b7ff0, 0x429000, 0x5dfe40
    virtual std::uint32_t Equivalent(const T* a, const T* b) = 0;      // slot 2

    // The value in a link of this list.
    static T& ValueOf(SLink* link) {
        SLinkBase& base = *link;
        return static_cast<ValueLink<T>&>(base).value;
    }
};

template <typename T>
struct WCValSList : WCValListBase<T> {
    explicit WCValSList(IsvSList::Allocator allocate = nullptr, IsvSList::Deallocator deallocate = nullptr)
        : WCValListBase<T>(allocate, deallocate) {
        StoreOriginalVtable(this);
    }
    ~WCValSList() noexcept(false) override { StoreOriginalVtable(this); }
    // slot 2: 0x427f80, 0x427fa0, 0x44ca80 (4-byte values), 0x44cc80 (CStatusMessage:
    // 0x5dc840 compares its three dwords)
    std::uint32_t Equivalent(const T* a, const T* b) override;
};

// A list of pointers to T.
template <typename T>
struct WCPtrListBase : WCValSList<T*> {
    explicit WCPtrListBase(IsvSList::Allocator allocate, IsvSList::Deallocator deallocate)
        : WCValSList<T*>(allocate, deallocate) {
        StoreOriginalVtable(this);
    }
    ~WCPtrListBase() noexcept(false) override = 0;
};

template <typename T>
struct WCPtrSList : WCPtrListBase<T> {
    explicit WCPtrSList(IsvSList::Allocator allocate = nullptr, IsvSList::Deallocator deallocate = nullptr)
        : WCPtrListBase<T>(allocate, deallocate) {
        StoreOriginalVtable(this);
    }
    ~WCPtrSList() noexcept(false) override { StoreOriginalVtable(this); }
    // slot 2: 0x4628d0, 0x5b7930 (CGameThread: CThread::operator== 0x60ec00)
    std::uint32_t Equivalent(T* const* a, T* const* b) override {
        return ListedObject<T>::Same(**a, **b) ? 1 : 0;
    }
};

// A stack (the last pushed comes first) and a queue on a value list.
template <typename T>
struct WCStack : WCValSList<T> {
    WCStack() { StoreOriginalVtable(this); }
    ~WCStack() noexcept(false) override { StoreOriginalVtable(this); }
};
template <typename T>
struct WCQueue : WCValSList<T> {
    WCQueue() { StoreOriginalVtable(this); }
    ~WCQueue() noexcept(false) override { StoreOriginalVtable(this); }
};

template <typename T>
WCIsvSListBase<T>::~WCIsvSListBase() noexcept(false) {
    StoreOriginalVtable(this);
    // ~WCIsvListBase 0x60b5a0, out of line in the original. Called here and
    // not in ~IsvListBase, where the object would already hold the
    // compiler's vtable of that class.
    this->Destroy();
}

template <typename T>
std::uint32_t WCIsvSListBase<T>::DestroyLink(SLink* link) {
    if (link == nullptr) {
        return 0;
    }
    S3RE_CALL(0x00428720, game::EmptyDestructor)(link, nullptr);
    return msvc6::GameOperatorDelete(link);
}

// Links left: the library's error ("not empty", an empty hook here), and
// they are destroyed through the list's own slot 1.
template <typename T>
WCValListBase<T>::~WCValListBase() noexcept(false) {
    StoreOriginalVtable(this);
    if (this->last != nullptr) {
        ErrorHook(this);
        this->ClearAndDestroy();
    }
}

template <typename T>
std::uint32_t WCValListBase<T>::DestroyLink(SLink* link) {
    if (link == nullptr) {
        return 0;  // (the original leaves the caller's EAX; not used)
    }
    S3RE_CALL(0x00428720, game::EmptyDestructor)(link, nullptr);  // ~T: nothing to do for every T
    if (this->deallocator != nullptr) {
        return this->deallocator(link, sizeof(ValueLink<T>));
    }
    return msvc6::GameOperatorDelete(link);
}

template <typename T>
std::uint32_t WCValSList<T>::Equivalent(const T* a, const T* b) {
    if constexpr (std::is_class_v<T>) {  // (records of plain dwords)
        return std::memcmp(a, b, sizeof(T)) == 0 ? 1 : 0;
    } else {
        return *a == *b ? 1 : 0;
    }
}

template <typename T>
WCPtrListBase<T>::~WCPtrListBase() noexcept(false) {
    StoreOriginalVtable(this);
}

static_assert(sizeof(void*) != 4 || sizeof(ValueLink<bool>) == 8);

}  // namespace s3re::watcom

#include "watcom/value_slist_vtables.h"
