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
#include "msvc6/virtual_class.h"
#include "watcom/value_slist.h"
#include "watcom/error_hook.h"

#include <cstdint>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
SLink* __fastcall WCIsvSListBase_Get(IsvSList* self, void*, std::int32_t index);  // watcom/isv_slist.cpp
std::uint32_t __fastcall WCIsvSListBase_ClearAndDestroy(IsvSList* self, void*);   // watcom/isv_slist.cpp
}  // namespace s3re::watcom

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
void __cdecl NoOp();                                                                 // ai/ai_constant_slots.cpp
std::uint32_t __fastcall WCIsvListBase_Destroy(s3re::watcom::IsvSList* self, void*);                   // framework/framework_small.cpp
std::uint32_t __fastcall WCIsvList_Insert(s3re::watcom::IsvSList* self, void* edx, s3re::watcom::SLink* node);  // framework/framework_small.cpp
s3re::game::framework::CObject* __fastcall Win32_CObject_Construct(s3re::game::framework::CObject* self, void* edx);                     // framework/win32_classes.cpp
void __fastcall Win32_CObject_Destroy(s3re::game::framework::CObject* self, void* edx);                        // framework/win32_classes.cpp
}  // namespace s3re::game

namespace s3re::game::framework {

// The bag's own part, after its CObject base (0x610320) was constructed.
inline void ConstructWaitableList(CWaitableBag* bag) {
    constexpr std::int32_t kExceptions = 0x7f;  // (every error throws; the error hook is empty here)
    watcom::WCPtrSList<CWaitable>* const list = ::new (bag->waitables.get()) watcom::WCPtrSList<CWaitable>();
    msvc6::StoreVtableWord(bag, vtables::kCWin32WaitableBag);
    msvc6::StoreVtableWord(list, vtables::kWaitablePtrSList);  // the bag's second vtable
    list->exceptions = kExceptions;
}

// Memory for a link, from the list's own allocator if it has one.
inline watcom::SLink* AllocateLink(watcom::IsvSList* list) {
    if (list->allocator != nullptr) {
        return static_cast<watcom::SLink*>(list->allocator(sizeof(watcom::SLink)));
    }
    return static_cast<watcom::SLink*>(msvc6::GameOperatorNew(sizeof(watcom::SLink)));
}

// The end of WCPtrSList::append. Without memory for the link: the
// containers' empty error hook.
inline void AppendLink(watcom::IsvSList* list, watcom::SLink* link) {
    if (link == nullptr) {
        watcom::ErrorHook(list);
        return;
    }
    list->Insert(link);
    list->last = link;  // (insert puts it first; as the new last link it is an append)
}

// WCPtrSList::append.
inline void AppendWaitable(watcom::IsvSList* list, CWaitable* waitable) {
    watcom::SLink* const link = AllocateLink(list);
    if (link != nullptr) {
        link->next = nullptr;
        link->element = waitable;
    }
    AppendLink(list, link);
}

// ~CWin32WaitableBag: deletes the objects the thread waited for.
inline void DestroyWaitableBag(CWaitableBag* bag) {
    watcom::WCPtrSList<CWaitable>* const list = bag->waitables.get();
    msvc6::StoreVtableWord(bag, vtables::kCWin32WaitableBag);
    msvc6::StoreVtableWord(list, vtables::kWaitablePtrSList);
    while (list->last != nullptr) {
        watcom::SLink* const link = list->Get(0);
        if (link == nullptr) {
            continue;
        }
        auto* const waitable = static_cast<CWaitable*>(link->element);
        list->DestroyLink(link);  // slot 1 (+0x04)
        if (waitable != nullptr) {
            waitable->handle.Virtual().DeletingDestructor(1);
        }
    }
    list->ClearAndDestroy();
    watcom::DestroyInPlace(list);
    bag->Destroy();
}

}  // namespace s3re::game::framework
