#pragma once

// The Watcom container library's singly linked lists: the parts without a
// template parameter (isv_slist.cpp; the templates: watcom/value_slist.h).

#include "watcom/except.h"

#include <cstddef>
#include <cstdint>

namespace s3re::watcom {

struct SLink;

// What every link starts with, whatever its value is. (Not packed: a link of a
// bool is 8 bytes.)
struct SLinkBase {
    SLink* next;  // +0x00
};

#pragma pack(push, 1)
// A link with a value of four bytes; as SLink* any link of a list.
struct SLink : SLinkBase {
    union {
        std::uint32_t data;  // +0x04 a value list's element
        void* element;       //       a pointer list's (WCPtrSList<T>)
    };
};

// WCIsvListBase (vtable 0x655fa4): the base of every singly linked list.
// Slot 0 the destructor, slot 1 DestroyLink, both pure.
struct IsvListBase : WCExcept {
    IsvListBase() : last(nullptr), count(0) { S3RE_ORIGINAL_VTABLE(this, kWCIsvListBase); }
    ~IsvListBase() noexcept(false) override = 0;
    // Frees a link that was taken off the list (the library's WCListDelete).
    virtual std::uint32_t DestroyLink(SLink* link) = 0;

    SLink* last;         // +0x08 the last link (its next is the first); 0: empty
    std::int32_t count;  // +0x0c
};
// (The destructor's own code is IsvSList::Destroy, which ~WCIsvSListBase
// calls, watcom/value_slist.h.)
inline IsvListBase::~IsvListBase() noexcept(false) { S3RE_ORIGINAL_VTABLE(this, kWCIsvListBase); }

// The code every list template shares (the linker folded the instances), and
// the link allocator of the value lists. Not a class of the original: a
// level without a vtable of its own between WCIsvListBase and
// WCIsvSListBase<Link> (watcom/value_slist.h).
struct IsvSList : IsvListBase {
    using Allocator = void*(__fastcall*)(std::uint32_t size);
    using Deallocator = std::uint32_t(__fastcall*)(SLink* link, std::uint32_t size);

    Allocator allocator;      // +0x10 makes a link, or 0: operator new
    Deallocator deallocator;  // +0x14 frees one, or 0: operator delete

    // <generated methods: python tools/class_methods.py gen>
    void Destroy();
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

// WCListIterBase (vtable 0x65cb44): walks a list. Slot 0, the destructor, is
// pure. (The iterators over pointer lists: watcom/value_slist_iter.h.)
struct IsvSListIter : WCIterExcept {
    static constexpr std::uint32_t kBeforeFirst = 1;  // state of a new iterator

    explicit IsvSListIter(IsvSList* walked) : list(walked) {
        Reset();
        S3RE_ORIGINAL_VTABLE(this, kWCListIterBase);
    }
    ~IsvSListIter() noexcept(false) override = 0;

    // Back to before the first element.
    void Reset() {
        current = nullptr;
        state = kBeforeFirst;
    }

    IsvSList* list;       // +0x08
    SLink* current;       // +0x0c 0: before the first
    std::uint32_t state;  // +0x10 bit 0: before the first, bit 1: past the end

    // <generated methods: python tools/class_methods.py gen>
    s3re::watcom::SLink* Advance(std::int32_t steps);
    // </generated methods>
};
inline IsvSListIter::~IsvSListIter() noexcept(false) {}
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(SLink) == 8);
static_assert(sizeof(void*) != 4 || (sizeof(IsvListBase) == 0x10 && offsetof(IsvListBase, last) == 8));
static_assert(sizeof(void*) != 4 || (sizeof(IsvSList) == 0x18 && offsetof(IsvSList, allocator) == 0x10));
static_assert(sizeof(void*) != 4 || (sizeof(IsvSListIter) == 0x14 && offsetof(IsvSListIter, list) == 8));

}  // namespace s3re::watcom

#include "watcom/isv_slist_methods.h"
#include "watcom/isv_slist_iter_methods.h"
