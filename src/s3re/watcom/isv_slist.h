#pragma once

// The Watcom container library's singly linked lists (isv_slist.cpp).

#include <cstdint>

namespace s3re::watcom {

#pragma pack(push, 1)
struct SLink {
    SLink* next;      // +0x00
    std::uint32_t data;  // +0x04 a WCPtrSList's pointer
};
struct IsvSList {
    std::uint32_t vtable;  // +0x00 slot 1 (0x04) destroys a link
    std::uint32_t unk04;
    SLink* last;           // +0x08 the last link (its next is the first); 0: empty
    std::int32_t count;    // +0x0c
    void* allocator;       // +0x10 WCPtrSList: link allocator (fastcall size), or 0
};
#pragma pack(pop)
static_assert(sizeof(SLink) == 8);
static_assert(sizeof(IsvSList) == 0x14);

}  // namespace s3re::watcom
