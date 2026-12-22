#pragma once

// The values of a Watcom skip-list dictionary (WCValSkipListDict<K, V>) as
// the game has the library's operator[] inlined.

#include "watcom/skip_list_nodes.h"

#include <cstdint>

namespace s3re::game::framework {

// dictionary[key]: the value of `key`, inserted with the pair's value if
// missing (the lookup's pair is the dictionary's own); null if the insert
// failed.
template <typename Value>
Value* ValueOf(watcom::SkipListDict<Value>* dictionary, std::uint32_t key) {
    dictionary->last.key = key;
    return watcom::ValueOfNode<Value>(dictionary->FindOrInsert(&dictionary->last));
}

}  // namespace s3re::game::framework
