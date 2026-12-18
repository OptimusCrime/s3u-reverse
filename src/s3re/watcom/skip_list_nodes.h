#pragma once

// The nodes of the Watcom skip lists and their dictionaries
// (skiplist_nodes.cpp, skiplist_nodes2.cpp, skiplist_dicts.cpp). A node is
// a key and value pair followed by its links; the library's functions pass
// nodes as the address of their links.

#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>

namespace s3re::watcom {

#pragma pack(push, 1)
// WCSkipListDictKeyVal<K, V>
template <typename Value>
struct KeyValue {
    std::uint32_t key;
    Value value;
};

template <typename Pair>
struct SkipNode {
    Pair pair;
    std::uint32_t links[1];  // `level` + 1 of them

    static SkipNode* FromLinks(std::uint32_t address) {
        return reinterpret_cast<SkipNode*>(static_cast<std::uintptr_t>(address) - offsetof(SkipNode, links));
    }
    std::uint32_t Links() const { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(links)); }
    static std::uint32_t Bytes(std::uint32_t level) {
        return level * 4 + static_cast<std::uint32_t>(sizeof(SkipNode));
    }
};

// WCValSkipListDict<K, V>: the list and the pair of the last lookup.
template <typename Value>
struct SkipListDict : SkipNonTempBase {
    KeyValue<Value> last;  // +0x78 (the value at +0x7c)
};

// WCSkipListDictKeyVal<unsigned int, String> or <int, String>: the pair of
// the menus' and the lobby's string dictionaries (destructors 0x459440,
// 0x49a070, 0x4581a0, 0x499470 in game/framework/string_members.cpp).
struct StringKeyVal : KeyValue<msvc6::String> {};
static_assert(sizeof(StringKeyVal) == 0x14);
#pragma pack(pop)

// A node's block from the dictionary's allocator (ECX = the size, EDX as the
// original leaves it) or operator new; null when there is no memory.
template <typename Pair>
SkipNode<Pair>* AllocateNode(const SkipNonTempBase* list, std::int32_t level, std::uint32_t edx) {
    const std::uint32_t size = SkipNode<Pair>::Bytes(static_cast<std::uint32_t>(level));
    void* const block = list->allocate != nullptr ? list->allocate(size, edx) : msvc6::GameOperatorNew(size);
    return static_cast<SkipNode<Pair>*>(block);
}

}  // namespace s3re::watcom
