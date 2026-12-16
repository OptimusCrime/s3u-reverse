#pragma once

// The inlined members of Win32::CWin32WaitableBag<Win32::CWin32Waitable>
// (the objects a thread's loop waits for, CWaitableBag in
// framework_layout.h): the compiler put its constructor, its append and its
// destructor into each thread class. The out-of-line destructor is
// 0x00463020 (win32_app_destructors.cpp).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/vtables.h"
#include "msvc6/game_heap.h"
#include "watcom/isv_slist.h"

#include <cstdint>

namespace s3re::watcom {
struct IsvListBase;
// Our replacements called here (S3RE_CALL, game/call.h).
SLink* __fastcall WCIsvSListBase_Get(IsvSList* self, void*, std::int32_t index);  // watcom/isv_slist.cpp
std::uint32_t __fastcall WCIsvSListBase_ClearAndDestroy(IsvSList* self, void*);   // watcom/isv_slist.cpp
IsvListBase* __fastcall IsvListConstructor_53ea60(IsvListBase* self, void*);      // watcom/list_iterators.cpp
}  // namespace s3re::watcom

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
void __cdecl NoOp();                                                                 // ai/ai_constant_slots.cpp
std::uint32_t __fastcall WCIsvListBase_Destroy(void* self, void*);                   // framework/framework_small.cpp
std::uint32_t __fastcall WCIsvList_Insert(void* self, void* edx, std::uint32_t node);  // framework/framework_small.cpp
void* __fastcall Win32_CObject_Construct(void* self, void* edx);                     // framework/win32_classes.cpp
void __fastcall Win32_CObject_Destroy(void* self, void* edx);                        // framework/win32_classes.cpp
}  // namespace s3re::game

namespace s3re::game::framework {

// A link of the bag's list.
struct WaitableLink {
    WaitableLink* next;
    CWaitable* waitable;
};
static_assert(sizeof(WaitableLink) == 8);

// The list as the Watcom base classes' functions take it.
inline watcom::IsvSList* AsIsvList(PtrSList* list) {
    return reinterpret_cast<watcom::IsvSList*>(list);
}

// The bag's own part, after its CObject base (0x610320) was constructed.
inline void ConstructWaitableList(CWaitableBag* bag) {
    constexpr std::uint32_t kListGrowth = 0x7f;  // (as WCPtrSList's constructor sets it)
    PtrSList* const list = &bag->waitables;
    S3RE_CALL(0x0053ea60, watcom::IsvListConstructor_53ea60)(reinterpret_cast<watcom::IsvListBase*>(list), nullptr);
    list->allocator = nullptr;
    list->deallocator = nullptr;
    list->vtable = vtables::kWaitablePtrSListBase;
    bag->vtable = vtables::kCWin32WaitableBag;
    list->vtable = vtables::kWaitablePtrSList;
    list->unk04 = kListGrowth;
}

// WCPtrSList::append. Without memory for the link: the containers' empty
// error hook.
inline void AppendWaitable(PtrSList* list, CWaitable* waitable) {
    WaitableLink* link;
    if (list->allocator != nullptr) {
        using AllocatorFn = WaitableLink*(__fastcall*)(std::uint32_t size);
        link = reinterpret_cast<AllocatorFn>(list->allocator)(sizeof(WaitableLink));
    } else {
        link = static_cast<WaitableLink*>(msvc6::GameOperatorNew(sizeof(WaitableLink)));
    }
    if (link == nullptr) {
        S3RE_CALL_AS(0x0059f200, NoOp, std::uint32_t(__fastcall*)(void*, void*))(list, nullptr);
        return;
    }
    link->next = nullptr;
    link->waitable = waitable;
    S3RE_CALL(0x0060b430, WCIsvList_Insert)(list, nullptr, reinterpret_cast<std::uint32_t>(link));
    list->last = link;
}

// A Watcom list base's destructor as the compiler inlines it: the value
// list's vtable (entries left: the error hook and clearAndDestroy), then
// the intrusive list's vtable and ~WCIsvListBase.
template <typename List>
void DestroyListBases(List* list, std::uint32_t valueVtable, std::uint32_t isvVtable) {
    list->vtable = valueVtable;
    if (list->last != nullptr) {
        S3RE_CALL_AS(0x0059f200, NoOp, std::uint32_t(__fastcall*)(void*, void*))(list, nullptr);
        S3RE_CALL(0x0060b560, watcom::WCIsvSListBase_ClearAndDestroy)(reinterpret_cast<watcom::IsvSList*>(list),
                                                                     nullptr);
    }
    list->vtable = isvVtable;
    S3RE_CALL(0x0060b5a0, WCIsvListBase_Destroy)(list, nullptr);
}

// ~CWin32WaitableBag: deletes the objects the thread waited for.
inline void DestroyWaitableBag(CWaitableBag* bag) {
    using Member1 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
    constexpr int kSlotDestroyLink = 1;
    PtrSList* const list = &bag->waitables;
    bag->vtable = vtables::kCWin32WaitableBag;
    list->vtable = vtables::kWaitablePtrSList;
    while (list->last != nullptr) {
        const auto* const link = reinterpret_cast<const WaitableLink*>(
            S3RE_CALL(0x0060b500, watcom::WCIsvSListBase_Get)(AsIsvList(list), nullptr, 0));
        if (link == nullptr) {
            continue;
        }
        CWaitable* const waitable = link->waitable;
        const auto* const listVtable = reinterpret_cast<const Member1*>(static_cast<std::uintptr_t>(list->vtable));
        listVtable[kSlotDestroyLink](list, nullptr, reinterpret_cast<std::uint32_t>(link));
        if (waitable != nullptr) {
            // The deleting destructor, through the handle part's vtable.
            const auto* const vtable =
                reinterpret_cast<const Member1*>(static_cast<std::uintptr_t>(waitable->handle.vtable));
            vtable[0](&waitable->handle, nullptr, 1);
        }
    }
    S3RE_CALL(0x0060b560, watcom::WCIsvSListBase_ClearAndDestroy)(AsIsvList(list), nullptr);
    DestroyListBases(list, vtables::kWaitableValListBase, vtables::kWaitableIsvSListBase);
    S3RE_CALL(0x00610330, Win32_CObject_Destroy)(bag, nullptr);
}

}  // namespace s3re::game::framework
