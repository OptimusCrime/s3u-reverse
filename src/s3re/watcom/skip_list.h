#pragma once

// The base of the Watcom container library's skip lists (skiplist_base.cpp,
// skiplist_ops.cpp).

#include "game/call.h"

#include <cstdint>

namespace s3re::watcom {

#pragma pack(push, 1)
struct SkipNonTempBase {
    std::uint32_t vtable;
    std::uint32_t unk04;
    std::uint8_t unk08[0x58 - 0x08];
    std::uint32_t allocatorArg;  // +0x58 the third constructor argument
    std::uint32_t allocate;      // +0x5c the node allocator (0: operator new)
    std::uint32_t deallocate;    // +0x60 the node deallocator (0: operator delete)
    std::uint8_t unk64[0x6c - 0x64];
    std::uint32_t unk6c;
    std::uint32_t unk70;
    std::uint32_t count;  // +0x74
};
#pragma pack(pop)
static_assert(sizeof(SkipNonTempBase) == 0x78);

// watcom/skiplist_ops.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseFind(void* self, void* edx, std::uint32_t key);
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void* edx, std::uint32_t key);

// base_find(&key), base_insert(&entry): the place behind the key and value
// of a node, or 0.
__forceinline std::uint32_t FindNode(SkipNonTempBase* list, const void* key) {
    return S3RE_CALL(0x0060bab0, WCSkipNonTempBase_BaseFind)(
        list, nullptr, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(key)));
}
__forceinline std::uint32_t InsertNode(SkipNonTempBase* list, const void* entry) {
    return S3RE_CALL(0x0060bbe0, WCSkipNonTempBase_BaseInsert)(
        list, nullptr, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(entry)));
}

}  // namespace s3re::watcom
