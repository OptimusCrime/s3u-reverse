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
#include "watcom/error_hook.h"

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
std::uint32_t __fastcall WCIsvListBase_Destroy(s3re::watcom::IsvSList* self, void*);                   // framework/framework_small.cpp
std::uint32_t __fastcall WCIsvList_Insert(s3re::watcom::IsvSList* self, void* edx, std::uint32_t node);  // framework/framework_small.cpp
s3re::game::framework::CObject* __fastcall Win32_CObject_Construct(s3re::game::framework::CObject* self, void* edx);                     // framework/win32_classes.cpp
void __fastcall Win32_CObject_Destroy(s3re::game::framework::CObject* self, void* edx);                        // framework/win32_classes.cpp
}  // namespace s3re::game

namespace s3re::game::framework {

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

// Memory for a link, from the list's own allocator if it has one.
inline watcom::SLink* AllocateLink(PtrSList* list) {
    if (list->allocator != nullptr) {
        using AllocatorFn = watcom::SLink*(__fastcall*)(std::uint32_t size);
        return reinterpret_cast<AllocatorFn>(list->allocator)(sizeof(watcom::SLink));
    }
    return static_cast<watcom::SLink*>(msvc6::GameOperatorNew(sizeof(watcom::SLink)));
}

// The end of WCPtrSList::append. Without memory for the link: the
// containers' empty error hook.
inline void AppendLink(PtrSList* list, watcom::SLink* link) {
    if (link == nullptr) {
        watcom::ErrorHook(list);
        return;
    }
    list->Insert(reinterpret_cast<std::uint32_t>(link));
    list->last = link;  // (insert puts it first; as the new last link it is an append)
}

// WCPtrSList::append.
inline void AppendWaitable(PtrSList* list, CWaitable* waitable) {
    watcom::SLink* const link = AllocateLink(list);
    if (link != nullptr) {
        link->next = nullptr;
        link->element = waitable;
    }
    AppendLink(list, link);
}

// A Watcom list base's destructor as the compiler inlines it: the value
// list's vtable (entries left: the error hook and clearAndDestroy), then
// the intrusive list's vtable and ~WCIsvListBase.
template <typename List>
void DestroyListBases(List* list, std::uint32_t valueVtable, std::uint32_t isvVtable) {
    list->vtable = valueVtable;
    if (list->last != nullptr) {
        watcom::ErrorHook(list);
        reinterpret_cast<watcom::IsvSList*>(list)->ClearAndDestroy();
    }
    list->vtable = isvVtable;
    reinterpret_cast<watcom::IsvSList*>(list)->Destroy();
}

// ~CWin32WaitableBag: deletes the objects the thread waited for.
inline void DestroyWaitableBag(CWaitableBag* bag) {
    using Member1 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
    constexpr int kSlotDestroyLink = 1;
    PtrSList* const list = &bag->waitables;
    bag->vtable = vtables::kCWin32WaitableBag;
    list->vtable = vtables::kWaitablePtrSList;
    while (list->last != nullptr) {
        const watcom::SLink* const link = list->Get(0);
        if (link == nullptr) {
            continue;
        }
        auto* const waitable = static_cast<CWaitable*>(link->element);
        const auto* const listVtable = reinterpret_cast<const Member1*>(static_cast<std::uintptr_t>(list->vtable));
        listVtable[kSlotDestroyLink](list, nullptr, reinterpret_cast<std::uint32_t>(link));
        if (waitable != nullptr) {
            // The deleting destructor, through the handle part's vtable.
            const auto* const vtable =
                reinterpret_cast<const Member1*>(static_cast<std::uintptr_t>(waitable->handle.vtable));
            vtable[0](&waitable->handle, nullptr, 1);
        }
    }
    list->ClearAndDestroy();
    DestroyListBases(list, vtables::kWaitableValListBase, vtables::kWaitableIsvSListBase);
    reinterpret_cast<CObject*>(bag)->Destroy();
}

}  // namespace s3re::game::framework
