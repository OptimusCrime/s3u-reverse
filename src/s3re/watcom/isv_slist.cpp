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
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace s3re::watcom {

constexpr std::uint32_t kPastEnd = 2;
constexpr std::uint32_t kLinkBytes = sizeof(SLink);

SLink* WCPtrListBase_NewLink(IsvSList* self, void* const* value);

S3RE_METHOD(0x0060b400, IsvSList::Next);

// Purpose: Steps through a list (the first link, or the one after `link`);
// used by every walk over the game's pointer lists (threads, surfaces,
// screen elements).
SLink* IsvSList::Next(SLink* link, std::uint32_t reset) {
    if (reset != 0) {
        return last != nullptr ? last->next : nullptr;
    }
    return link == last ? nullptr : link->next;
}

S3RE_METHOD(0x0060b460, IsvSList::IndexCheck);

// Purpose: Clamps a list index into range (the library reports a bad index
// through its error hook and goes on with the nearest end).
std::int32_t IsvSList::IndexCheck(std::int32_t index) {
    const std::int32_t last = count - 1;
    if (index >= 0 && index <= last) {
        return index;
    }
    return index < 0 ? 0 : last;
}

S3RE_METHOD(0x0060b4b0, IsvSList::BeforeFind);

// Purpose: The link before the one at an index (for unlinking it).
SLink* IsvSList::BeforeFind(std::int32_t index) {
    const std::int32_t steps = IndexCheck(index);
    SLink* link = last;
    for (std::int32_t i = 0; i < steps; ++i) {
        link = link->next;
    }
    return link;
}

S3RE_METHOD(0x0060b500, IsvSList::Get);

// Purpose: Removes the link at an index from a list and returns it (Watcom's
// get; the game takes threads, surfaces and palettes off their lists with
// get(0)).
SLink* IsvSList::Get(std::int32_t index) {
    SLink* const before = BeforeFind(index);
    if (before == nullptr) {
        return nullptr;
    }
    SLink* const link = before->next;
    if (link == before) {  // the only link
        last = nullptr;
    } else {
        before->next = link->next;
        if (link == last) {
            last = before;
        }
    }
    --count;
    return link;
}

S3RE_METHOD(0x0060b550, IsvSList::Clear);

// Purpose: Forgets all links of a list (without freeing them).
std::uint32_t IsvSList::Clear() {
    last = nullptr;
    count = 0;
    return 0;
}

S3RE_METHOD(0x0060b560, IsvSList::ClearAndDestroy);

// Purpose: Destroys every link of a list (through the list's own virtual
// "destroy link") and empties it; used by the list destructors.
std::uint32_t IsvSList::ClearAndDestroy() {
    SLink* link = Next(nullptr, 1);
    while (link != nullptr) {
        SLink* const following = Next(link, 0);
        DestroyLink(link);  // slot 1 (+0x04)
        link = following;
    }
    return Clear();
}

S3RE_METHOD(0x0060b5f0, IsvSListIter::Advance);

// Purpose: Advances an iterator over a list by n links (the game's walks
// over its surface, palette and thread lists use += 1); 0 at the end.
SLink* IsvSListIter::Advance(std::int32_t steps) {
    if (list == nullptr || (state & kPastEnd) != 0) {
        return nullptr;  // (error hook)
    }
    if (steps < 1) {
        steps = 1;  // (error hook)
    }
    SLink* const last = list->last;
    SLink* link = current;
    if (link != last) {
        if (link == nullptr) {  // before the first: start at the last, so the first step reaches the first
            link = last;
            state = 0;
        }
        for (; steps > 0; --steps) {
            link = link->next;
            if (link == last && steps - 1 > 0) {
                --steps;
                break;  // the end, with steps left
            }
        }
        if (steps == 0) {
            current = link;
            return link;
        }
    }
    // Past the end: current 0, state "past the end" (more steps left than
    // one: the error hook).
    current = nullptr;
    state = kPastEnd;
    return nullptr;
}

S3RE_FUNCTION(0x00463b50, WCPtrListBase_NewLink);

// Purpose: Makes a new link for a pointer list (from the list's own
// allocator if it has one).
SLink* WCPtrListBase_NewLink(IsvSList* self, void* const* value) {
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
