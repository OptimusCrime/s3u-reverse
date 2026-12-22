#pragma once

// The values of a Watcom skip-list dictionary (WCValSkipListDict<K, V>) as
// the game has the library's operator[] inlined.

#include "watcom/skip_list_nodes.h"

#include <cstdint>

namespace s3re::game::framework {

// The node whose links the library's find or insert returned (null: none).
template <typename Value>
watcom::SkipNode<watcom::KeyValue<Value>>* NodeOf(std::uint32_t* links) {
    return links != nullptr ? watcom::SkipNode<watcom::KeyValue<Value>>::FromLinks(
                                  static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(links)))
                            : nullptr;
}

// dictionary[key]: the value of `key`, inserted with the pair's value if
// missing (the lookup's pair is the dictionary's own); null if the insert
// failed.
template <typename Value>
Value* ValueOf(watcom::SkipListDict<Value>* dictionary, std::uint32_t key) {
    dictionary->last.key = key;
    auto* const node = NodeOf<Value>(dictionary->FindOrInsert(&dictionary->last));
    return node != nullptr ? &node->pair.value : nullptr;
}

}  // namespace s3re::game::framework
