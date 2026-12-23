#pragma once

// WCPtrSList::append as the original has it inlined where a thread puts an
// object into its Win32::CWin32WaitableBag (game/framework/thread_layout.h).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/vtables.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "watcom/value_slist.h"
#include "watcom/error_hook.h"

#include <cstdint>

namespace s3re::game::framework {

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
inline void AppendWaitable(watcom::IsvSList* list, CWin32Waitable* waitable) {
    watcom::SLink* const link = AllocateLink(list);
    if (link != nullptr) {
        link->next = nullptr;
        link->element = waitable;
    }
    AppendLink(list, link);
}

}  // namespace s3re::game::framework
