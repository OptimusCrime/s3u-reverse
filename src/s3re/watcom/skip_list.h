#pragma once

// The base of the Watcom container library's skip lists (skiplist_base.cpp,
// skiplist_ops.cpp).

#include "game/call.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace s3re::watcom {

#pragma pack(push, 1)
// A node as the library passes it: its next pointers, one per level (as many
// as its level + 1). Its key and value lie right before them (SkipNode).
struct SkipLinks {
    SkipLinks* next[1];
};

// WCSkipListDictKeyVal<K, V>
template <typename Value>
struct KeyValue {
    std::uint32_t key;
    Value value;
};

// The part of a node before its links.
template <typename Pair>
struct SkipNodePair {
    Pair pair;
};

// A whole node of a dictionary: the pair, then the links (`level` + 1 next
// pointers).
template <typename Pair>
struct SkipNode : SkipNodePair<Pair>, SkipLinks {
    // Nothing may run when a node or pair is made or goes away: only the
    // library's own functions build and destroy the values (a class with a
    // constructor or destructor goes in as msvc6::ObjectBytes).
    static_assert(std::is_trivially_default_constructible_v<Pair> && std::is_trivially_destructible_v<Pair>);

    // The node whose links these are (not null: told to the compiler, which
    // otherwise tests every cast to a derived class at another offset).
    static const SkipNode* Of(const SkipLinks* links) {
        __assume(links != nullptr);
        return static_cast<const SkipNode*>(links);
    }
    static SkipNode* Of(SkipLinks* links) {
        __assume(links != nullptr);
        return static_cast<SkipNode*>(links);
    }
    SkipLinks* Links() { return this; }
    static std::uint32_t Bytes(std::uint32_t level) {
        return level * 4 + static_cast<std::uint32_t>(sizeof(SkipNode));
    }
};

// The value of a found or inserted node; null without a node.
template <typename Value>
Value* ValueOfNode(SkipLinks* node) {
    return node != nullptr ? &SkipNode<KeyValue<Value>>::Of(node)->pair.value : nullptr;
}

struct SkipNonTempBase {
    std::uint32_t vtable;           // +0x00
    std::uint32_t unk04;            // +0x04 copied by an assignment
    SkipLinks headerNode;           // +0x08 the header node: 20 next pointers,
    SkipLinks* headerNodeMore[19];  //       the first of them in headerNode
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
    SkipLinks* header;              // +0x70 the header node (points to headerNode)
    std::int32_t count;             // +0x74

    // operator[] as the game has it inlined: the node of the key at `entry`,
    // inserted with the value behind the key when missing (null: no memory).
    SkipLinks* FindOrInsert(const void* entry) {
        SkipLinks* const node = BaseFind(entry);
        return node != nullptr ? node : BaseInsert(entry);
    }

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t BaseAssign(const s3re::watcom::SkipNonTempBase* other);
    s3re::watcom::SkipLinks* BaseFind(const void* key);
    s3re::watcom::SkipLinks* BaseFindWithUpdate(const void* key, s3re::watcom::SkipLinks** update);
    std::uint32_t BaseInit(std::uint32_t probability, std::uint32_t levels);
    s3re::watcom::SkipLinks* BaseInsert(const void* key);
    std::uint32_t BaseRandomLevel();
    std::uint32_t BaseRemove(const void* key);
    s3re::watcom::SkipLinks* BaseRemoveWithUpdate(const void* key, std::int32_t* levelOut);
    std::uint32_t Clear();
    s3re::watcom::SkipNonTempBase* Construct(std::uint32_t probability, std::uint32_t levels, std::uint32_t allowDuplicates);
    // </generated methods>
};

// WCSkipListDictIter and the like: a position in a skip list.
struct SkipListIterBase {
    std::uint32_t vtable;
    std::uint32_t unk04;
    SkipNonTempBase* dictionary;  // +0x08 the container iterated over
    SkipLinks* current;           // +0x0c the current node (null: before the first)
    std::uint32_t at_end;         // +0x10 set once the iteration ran past the end
};
#pragma pack(pop)
static_assert(sizeof(SkipNode<KeyValue<std::uint32_t>>) == 0x0c);  // the links right behind the pair
static_assert(sizeof(SkipNonTempBase) == 0x78);
static_assert(sizeof(SkipListIterBase) == 0x14);

// Any of the dictionary structs as the library's class.
inline SkipNonTempBase* SkipListOf(void* dictionary) { return static_cast<SkipNonTempBase*>(dictionary); }
inline SkipNonTempBase* SkipListOf(std::uintptr_t dictionary) {
    return reinterpret_cast<SkipNonTempBase*>(dictionary);
}

}  // namespace s3re::watcom

#include "watcom/skip_list_methods.h"
