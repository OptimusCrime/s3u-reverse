#pragma once

// Watcom's iterators over pointer lists (WCPtrSList<T>, watcom/value_slist.h)
// as C++ classes (docs/virtual_containers_plan.md), used on the stack:
//
//   WCPtrConstSListIter<CSurface> iterator(list);
//   while (iterator.Advance(1) != nullptr) { iterator.Current()... }
//
// Their one slot is the destructor (0x4993d0 for all of them; _purecall in
// the bases). The original's instances and vtables: re/classes.json.

#include "watcom/error_hook.h"
#include "watcom/value_slist.h"

namespace s3re::watcom {

// The iterator over a value list (WCValListIterBase<T, List, Link>).
template <typename T>
struct WCValListIterBase : IsvSListIter {
    explicit WCValListIterBase(IsvSList* walked) : IsvSListIter(walked) { StoreOriginalVtable(this); }
    ~WCValListIterBase() noexcept(false) override = 0;
};
template <typename T>
WCValListIterBase<T>::~WCValListIterBase() noexcept(false) {}

template <typename T>
struct WCPtrSListIter : WCValListIterBase<T*> {
    explicit WCPtrSListIter(IsvSList* walked) : WCValListIterBase<T*>(walked) { StoreOriginalVtable(this); }
    ~WCPtrSListIter() noexcept(false) override {}

    // The object the iterator stands on; without a list or a current link
    // the library's error hook and null.
    T* Current() const {
        if (this->list != nullptr && this->current != nullptr) {
            return static_cast<T*>(this->current->element);
        }
        ErrorHook(this);
        return nullptr;
    }
};

template <typename T>
struct WCPtrConstSListIter : WCPtrSListIter<T> {
    explicit WCPtrConstSListIter(IsvSList* walked) : WCPtrSListIter<T>(walked) { StoreOriginalVtable(this); }
    ~WCPtrConstSListIter() noexcept(false) override {}
};

// The original's vtables; an instance without one there stores nothing
// (watcom/value_slist_vtables.h).

// game::framework::CWin32Waitable
template <>
inline void StoreOriginalVtable(WCValListIterBase<game::framework::CWin32Waitable*>*) {}
template <>
inline void StoreOriginalVtable(WCPtrSListIter<game::framework::CWin32Waitable>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCPtrSListIter_CWin32Waitable);
}
template <>
inline void StoreOriginalVtable(WCPtrConstSListIter<game::framework::CWin32Waitable>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCPtrConstSListIter_CWin32Waitable);
}

// game::framework::CGameThread
template <>
inline void StoreOriginalVtable(WCValListIterBase<game::framework::CGameThread*>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCValListIterBase_CGameThreadP);
}
template <>
inline void StoreOriginalVtable(WCPtrSListIter<game::framework::CGameThread>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCPtrSListIter_CGameThread);
}
template <>
inline void StoreOriginalVtable(WCPtrConstSListIter<game::framework::CGameThread>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCPtrConstSListIter_CGameThread);
}

// game::framework::CSurface
template <>
inline void StoreOriginalVtable(WCValListIterBase<game::framework::CSurface*>*) {}
template <>
inline void StoreOriginalVtable(WCPtrSListIter<game::framework::CSurface>*) {}
template <>
inline void StoreOriginalVtable(WCPtrConstSListIter<game::framework::CSurface>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCPtrConstSListIter_CSurface);
}

// game::framework::CPalette
template <>
inline void StoreOriginalVtable(WCValListIterBase<game::framework::CPalette*>*) {}
template <>
inline void StoreOriginalVtable(WCPtrSListIter<game::framework::CPalette>*) {}
template <>
inline void StoreOriginalVtable(WCPtrConstSListIter<game::framework::CPalette>* self) {
    S3RE_ORIGINAL_VTABLE(self, kWCPtrConstSListIter_CPalette);
}

static_assert(sizeof(void*) != 4 || sizeof(WCPtrConstSListIter<game::framework::CWin32Waitable>) == 0x14);

}  // namespace s3re::watcom
