#pragma once

// The base of the Watcom container library's skip lists (skiplist_base.cpp,
// skiplist_ops.cpp).

#include "game/call.h"

#include <cstdint>

namespace s3re::watcom {

#pragma pack(push, 1)
// A list is its levels of links: a node is the array of its next pointers
// (as many as its level), its key and value lie right before it.
struct SkipNonTempBase {
    std::uint32_t vtable;           // +0x00
    std::uint32_t unk04;            // +0x04 copied by an assignment
    std::uint32_t headerNext[20];   // +0x08 the header node's next pointers
    std::uint32_t allowDuplicates;  // +0x58
    // +0x5c the node allocator (null: operator new); ECX = the size, EDX as
    // the caller leaves it
    void*(__fastcall* allocate)(std::uint32_t size, std::uint32_t edx);
    // +0x60 the node deallocator (null: operator delete); the node's block
    // and its size
    std::uint32_t(__fastcall* deallocate)(void* block, std::uint32_t size);
    std::uint32_t maxLevels;        // +0x64 the most links of a node
    std::uint32_t probability;      // +0x68 the level probability mask
    std::int32_t level;             // +0x6c the top level
    std::uint32_t* header;          // +0x70 the header node (points to headerNext)
    std::int32_t count;             // +0x74

    // operator[] as the game has it inlined: the node of the key at `entry`,
    // inserted with the value behind the key when missing (null: no memory).
    std::uint32_t* FindOrInsert(const void* entry) {
        std::uint32_t* const node = BaseFind(entry);
        return node != nullptr ? node : BaseInsert(entry);
    }

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t BaseAssign(const s3re::watcom::SkipNonTempBase* other);
    std::uint32_t* BaseFind(const void* key);
    std::uint32_t* BaseFindWithUpdate(const void* key, std::uint32_t* update);
    std::uint32_t BaseInit(std::uint32_t probability, std::uint32_t levels);
    std::uint32_t* BaseInsert(const void* key);
    std::uint32_t BaseRandomLevel();
    std::uint32_t BaseRemove(const void* key);
    std::uint32_t* BaseRemoveWithUpdate(const void* key, std::int32_t* levelOut);
    std::uint32_t Clear();
    s3re::watcom::SkipNonTempBase* Construct(std::uint32_t probability, std::uint32_t levels, std::uint32_t allowDuplicates);
    // </generated methods>
};

// WCSkipListDictIter and the like: a position in a skip list.
struct SkipListIterBase {
    std::uint32_t vtable;
    std::uint32_t unk04;
    SkipNonTempBase* dictionary;  // +0x08 the container iterated over
    std::uint32_t current;     // +0x0c the current node (0: before the first)
    std::uint32_t at_end;      // +0x10 set once the iteration ran past the end
};
#pragma pack(pop)
static_assert(sizeof(SkipNonTempBase) == 0x78);
static_assert(sizeof(SkipListIterBase) == 0x14);

// Any of the dictionary structs as the library's class.
inline SkipNonTempBase* SkipListOf(void* dictionary) { return static_cast<SkipNonTempBase*>(dictionary); }
inline SkipNonTempBase* SkipListOf(std::uintptr_t dictionary) {
    return reinterpret_cast<SkipNonTempBase*>(dictionary);
}

}  // namespace s3re::watcom

#include "watcom/skip_list_methods.h"
