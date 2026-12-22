#pragma once

// The Watcom container library's singly linked lists (isv_slist.cpp).

#include <cstdint>

namespace s3re::watcom {

#pragma pack(push, 1)
struct SLink {
    SLink* next;      // +0x00
    union {
        std::uint32_t data;  // +0x04 a value list's element
        void* element;       //       a pointer list's (WCPtrSList<T>)
    };
};

// The lists' virtual functions (WCPtrSList, WCValListBase).
struct ListVirtuals {
    virtual std::uint32_t DeletingDestructor(std::uint32_t flags) = 0;              // +0x00
    virtual std::uint32_t DestroyLink(SLink* link) = 0;                             // +0x04
    virtual std::uint32_t Equivalent(const void* elementA, const void* elementB) = 0;  // +0x08
};

// What every list has (WCIsvSListBase<Link>; a WCValSList is only this).
struct SListObject {
    std::uint32_t vtable;  // +0x00 slot 1 (0x04) destroys a link
    std::uint32_t unk04;
    SLink* last;           // +0x08 the last link (its next is the first); 0: empty
    std::int32_t count;    // +0x0c
};

struct IsvSList : SListObject {
    // +0x10 WCPtrSList: the link allocator (ECX = size), or 0.
    void*(__fastcall* allocator)(std::uint32_t size);

    ListVirtuals& Virtual() { return *reinterpret_cast<ListVirtuals*>(this); }

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Destroy();
    std::uint32_t Insert(s3re::watcom::SLink* node);
    s3re::watcom::SLink* BeforeFind(std::int32_t index);
    std::uint32_t Clear();
    std::uint32_t ClearAndDestroy();
    s3re::watcom::SLink* Find(std::uint32_t index);
    s3re::watcom::SLink* Get(std::int32_t index);
    std::int32_t IndexCheck(std::int32_t index);
    s3re::watcom::SLink* Next(s3re::watcom::SLink* link, std::uint32_t reset);
    // </generated methods>
};

// Walks a list (WCIsvConstSListIter).
struct IsvSListIter {
    std::uint32_t vtable;  // +0x00
    std::uint32_t unk04;
    IsvSList* list;        // +0x08
    SLink* current;        // +0x0c 0: before the first
    std::uint32_t state;   // +0x10 bit 1: past the end

    // <generated methods: python tools/class_methods.py gen>
    s3re::watcom::SLink* Advance(std::int32_t steps);
    // </generated methods>
};
#pragma pack(pop)
static_assert(sizeof(SLink) == 8);
static_assert(sizeof(SListObject) == 0x10);
static_assert(sizeof(IsvSList) == 0x14);
static_assert(sizeof(IsvSListIter) == 0x14);

}  // namespace s3re::watcom

#include "watcom/isv_slist_methods.h"
#include "watcom/isv_slist_iter_methods.h"
