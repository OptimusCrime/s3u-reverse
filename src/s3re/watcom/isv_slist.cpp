// Watcom's intrusive singly linked list (WCIsvSListBase, the base of
// WCPtrSList<T> / WCValSList<T>; template-independent code shared by every
// instantiation) and its iterator.
//
// The list: +8 the last link (0: empty), +0xc the count; the links form a
// circle (last->next is the first). A WCPtrSList's links are 8 bytes:
// +0 next, +4 the pointer; +0x10 of the list is an optional allocator
// (fastcall size in ECX). The library's error hook (0x59f200, an empty
// function) is called where the original reports misuse; ours leaves the
// call out (it does nothing).
//
// WCIsvSListBase::base_next (0x0060b400): (link, reset) ret 8: reset: the
//   first link (last->next; 0 when empty); else the link after `link`,
//   0 after the last.
// WCIsvSListBase::base_index_check (0x0060b460): (index) ret 4: the index
//   if 0 <= index < count, else 0 (index < 0) or count - 1.
// WCIsvSListBase::base_bfind (0x0060b4b0): (index) ret 4: the link before
//   the checked index (last advanced index times).
// WCIsvSListBase::get (0x0060b500): (index) ret 4: unlinks and returns the
//   link at index (0 for an empty list).
// WCIsvSListBase::clear (0x0060b550): last = count = 0. EAX = 0.
// WCIsvSListBase::clearAndDestroy (0x0060b560): every link through the
//   list's virtual slot 1 (destroy a link, thiscall(link)), then clear.
// WCIsvSListIter::operator+= (0x0060b5f0): (n) ret 4. Iterator: +8 the
//   list, +0xc the current link (0: before the first), +0x10 state (bit 1:
//   past the end). n < 1 counts as 1. Advances n links; reaching the last
//   link with steps left, or starting at it, ends the iteration (current
//   0, state 2) and returns 0; otherwise returns the new current link.
// WCPtrListBase::base_new_link (0x00463b50; was Menu_sub_463b50): (const
//   T* const* value) ret 4: an 8-byte link from the list's allocator (+0x10)
//   or operator new; next = 0, data = *value. EAX = the link (0 if none).

#include "watcom/isv_slist.h"
#include "game/call.h"
#include "hooks.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace s3re::watcom {

constexpr std::uint32_t kPastEnd = 2;
constexpr std::uint32_t kLinkBytes = sizeof(SLink);

using FindFn = SLink*(__fastcall*)(IsvSList* self, void* edx, std::int32_t index);
using ClearFn = std::uint32_t(__fastcall*)(IsvSList* self, void* edx);

SLink* __fastcall WCIsvSListBase_Next(IsvSList* self, void* edx, SLink* link, std::uint32_t reset);
std::int32_t __fastcall WCIsvSListBase_IndexCheck(IsvSList* self, void* edx, std::int32_t index);
SLink* __fastcall WCIsvSListBase_BeforeFind(IsvSList* self, void* edx, std::int32_t index);
SLink* __fastcall WCIsvSListBase_Get(IsvSList* self, void* edx, std::int32_t index);
std::uint32_t __fastcall WCIsvSListBase_Clear(IsvSList* self, void* edx);
std::uint32_t __fastcall WCIsvSListBase_ClearAndDestroy(IsvSList* self, void* edx);
SLink* __fastcall WCIsvSListIter_Advance(IsvSListIter* self, void* edx, std::int32_t steps);
SLink* __fastcall WCPtrListBase_NewLink(IsvSList* self, void* edx, void* const* value);

using NextFn = decltype(&WCIsvSListBase_Next);
S3RE_HOOK(0x0060b400, WCIsvSListBase_Next, NextFn, Original_WCIsvSListBase_Next, WCIsvSListBase_Next);

// Purpose: Steps through a list (the first link, or the one after `link`);
// used by every walk over the game's pointer lists (threads, surfaces,
// screen elements).
SLink* __fastcall WCIsvSListBase_Next(IsvSList* self, void* /*edx*/, SLink* link, std::uint32_t reset) {
    if (reset != 0) {
        return self->last != nullptr ? self->last->next : nullptr;
    }
    return link == self->last ? nullptr : link->next;
}

using IndexFn = decltype(&WCIsvSListBase_IndexCheck);
S3RE_HOOK(0x0060b460, WCIsvSListBase_IndexCheck, IndexFn, Original_WCIsvSListBase_IndexCheck,
          WCIsvSListBase_IndexCheck);

// Purpose: Clamps a list index into range (the library reports a bad index
// through its error hook and goes on with the nearest end).
std::int32_t __fastcall WCIsvSListBase_IndexCheck(IsvSList* self, void* /*edx*/, std::int32_t index) {
    const std::int32_t last = self->count - 1;
    if (index >= 0 && index <= last) {
        return index;
    }
    return index < 0 ? 0 : last;
}

S3RE_HOOK(0x0060b4b0, WCIsvSListBase_BeforeFind, decltype(&WCIsvSListBase_BeforeFind), Original_WCIsvSListBase_BeforeFind,
          WCIsvSListBase_BeforeFind);

// Purpose: The link before the one at an index (for unlinking it).
SLink* __fastcall WCIsvSListBase_BeforeFind(IsvSList* self, void* /*edx*/, std::int32_t index) {
    const std::int32_t steps = self->IndexCheck(index);
    SLink* link = self->last;
    for (std::int32_t i = 0; i < steps; ++i) {
        link = link->next;
    }
    return link;
}

S3RE_HOOK(0x0060b500, WCIsvSListBase_Get, decltype(&WCIsvSListBase_Get), Original_WCIsvSListBase_Get, WCIsvSListBase_Get);

// Purpose: Removes the link at an index from a list and returns it (Watcom's
// get; the game takes threads, surfaces and palettes off their lists with
// get(0)).
SLink* __fastcall WCIsvSListBase_Get(IsvSList* self, void* /*edx*/, std::int32_t index) {
    SLink* const before = self->BeforeFind(index);
    if (before == nullptr) {
        return nullptr;
    }
    SLink* const link = before->next;
    if (link == before) {  // the only link
        self->last = nullptr;
    } else {
        before->next = link->next;
        if (link == self->last) {
            self->last = before;
        }
    }
    --self->count;
    return link;
}

S3RE_HOOK(0x0060b550, WCIsvSListBase_Clear, decltype(&WCIsvSListBase_Clear), Original_WCIsvSListBase_Clear, WCIsvSListBase_Clear);

// Purpose: Forgets all links of a list (without freeing them).
std::uint32_t __fastcall WCIsvSListBase_Clear(IsvSList* self, void* /*edx*/) {
    self->last = nullptr;
    self->count = 0;
    return 0;
}

S3RE_HOOK(0x0060b560, WCIsvSListBase_ClearAndDestroy, decltype(&WCIsvSListBase_ClearAndDestroy), Original_WCIsvSListBase_ClearAndDestroy,
          WCIsvSListBase_ClearAndDestroy);

// Purpose: Destroys every link of a list (through the list's own virtual
// "destroy link") and empties it; used by the list destructors.
std::uint32_t __fastcall WCIsvSListBase_ClearAndDestroy(IsvSList* self, void* /*edx*/) {
    SLink* link = self->Next(nullptr, 1);
    while (link != nullptr) {
        SLink* const following = self->Next(link, 0);
        self->DestroyLink(link);  // slot 1 (+0x04)
        link = following;
    }
    return self->Clear();
}

using IterAdvanceFn = decltype(&WCIsvSListIter_Advance);
S3RE_HOOK(0x0060b5f0, WCIsvSListIter_Advance, IterAdvanceFn, Original_WCIsvSListIter_Advance,
          WCIsvSListIter_Advance);

// Purpose: Advances an iterator over a list by n links (the game's walks
// over its surface, palette and thread lists use += 1); 0 at the end.
SLink* __fastcall WCIsvSListIter_Advance(IsvSListIter* self, void* /*edx*/, std::int32_t steps) {
    if (self->list == nullptr || (self->state & kPastEnd) != 0) {
        return nullptr;  // (error hook)
    }
    if (steps < 1) {
        steps = 1;  // (error hook)
    }
    SLink* const last = self->list->last;
    SLink* link = self->current;
    if (link != last) {
        if (link == nullptr) {  // before the first: start at the last, so the first step reaches the first
            link = last;
            self->state = 0;
        }
        for (; steps > 0; --steps) {
            link = link->next;
            if (link == last && steps - 1 > 0) {
                --steps;
                break;  // the end, with steps left
            }
        }
        if (steps == 0) {
            self->current = link;
            return link;
        }
    }
    // Past the end: current 0, state "past the end" (more steps left than
    // one: the error hook).
    self->current = nullptr;
    self->state = kPastEnd;
    return nullptr;
}

using NewLinkFn = decltype(&WCPtrListBase_NewLink);
S3RE_HOOK(0x00463b50, WCPtrListBase_NewLink, NewLinkFn, Original_WCPtrListBase_NewLink, WCPtrListBase_NewLink);

// Purpose: Makes a new link for a pointer list (from the list's own
// allocator if it has one).
SLink* __fastcall WCPtrListBase_NewLink(IsvSList* self, void* /*edx*/, void* const* value) {
    void* block;
    if (self->allocator != nullptr) {
        block = self->allocator(kLinkBytes);
    } else {
        block = msvc6::GameOperatorNew(kLinkBytes);
    }
    auto* const link = static_cast<SLink*>(block);
    if (link != nullptr) {
        link->next = nullptr;
        link->element = *value;
    }
    return link;
}

}  // namespace s3re::watcom
