#pragma once

// The pairs of the skip-list dictionaries the network code uses
// (watcom/skip_list_nodes.h).

#include "watcom/skip_list_nodes.h"

#include <cstdint>

namespace s3re::game::net {

// The pair of a dictionary's node, which the library passes as the address
// of its links: the pair lies right before them.
template <typename Value>
watcom::KeyValue<Value>* PairOf(std::uint32_t* links) {
    return reinterpret_cast<watcom::KeyValue<Value>*>(links) - 1;
}

}  // namespace s3re::game::net
