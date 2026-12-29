// WCSkipListBase<WCSkipListDictKeyVal<K, String>>::base_new_node (vtable
// slot 3) of the two string dictionaries (template instantiations, the same
// bytes; only the key type differs, and it is only copied):
//   0x00458e20 <unsigned int, String>    0x00499b90 <int, String>
// thiscall (const KeyVal* pair, int level) ret 8: a node of 4 * level +
// 0x18 bytes from the dictionary's allocator (+0x5c, fastcall with the size
// in ECX and EDX) or operator new; none: EAX = 0. Else node +0 = the key,
// +4 = a copy of the string (its allocator byte is the low byte of the
// node's address: the compiler reused `level`'s stack slot for the node
// before reading the allocator argument from it; the copy is assign(pair's
// string, 0, npos), inlined), EAX = node + 0x14 (the forward pointers after
// the key and value).

// WCSkipListBase<WCSkipListDictKeyVal<K, V>>::base_destroy_node (slot 4),
// the counterpart (the same code for every instantiation; the pair's size
// and destructor differ): (node, level) ret 8. node 0: EAX = 0. Else the
// key/value pair (node - its size) is destroyed (thiscall), then freed by
// the dictionary's deallocator (+0x60; fastcall, ECX = the block, EDX =
// 4 * level + the pair's size + 4) or operator delete; EAX = what that
// returns.
//   0x00499d60 <int, String>                                      pair 0x14, its destructor 0x49a070
//   0x00458ff0 <unsigned int, String>                             pair 0x14, its destructor 0x459440
//   0x004591b0 <unsigned int, WCValOrderedVector<String>>         pair 0x20, its destructor 0x459550
//   0x00472dc0 <unsigned long, WCPtrSortedVector<CExecuteType>>   pair 0x20, its destructor 0x473290
//   0x00472eb0 <unsigned long, CNetSession::CSyncInfo>            pair 0x0c, its destructor 0x428720
//     (empty: folded into DebugLog's bare `ret`; the original calls it with
//     the caller's saved EDI where DebugLog's format would be, which
//     DebugLog ignores; the emulator spec records the call without
//     arguments, Spec.debug_log_bare, libs-r13)
//   0x0060a760 <unsigned int, Lobby::CLMMessageBlock>             pair 0x28, its destructor 0x60b2d0

#include "game/call.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "watcom/skip_list_pairs.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
// Our replacements called here. The string pairs'
// destructors take the pair.
void EmptyDestructor(const void* object, void* edx);      // debug_log.cpp: the folded empty destructor 0x428720
void Lobby_DestroyMessageBlockAt4();  // framework/forwarding_thunks.cpp (naked thunk; called as DestroyMessageBlockPair)
}  // namespace s3re::game

namespace s3re::watcom {

// Our replacements called here.

using SkipNewNodeFn = SkipLinks* (*)(SkipNonTempBase* self, void* edx, const StringKeyVal* pair,
                                                 std::int32_t level);

namespace {

constexpr std::uint32_t kWholeString = 0xFFFFFFFF;  // npos as the inlined copy has it (a constant)

}  // namespace

using SkipDestroyNodeFn = std::uint32_t (*)(SkipNonTempBase* self, void* edx, SkipLinks* node,
                                            std::uint32_t level);

namespace {

// destroyPair(Pair&): the pair's destructor.
template <typename Pair, typename DestroyPair>
std::uint32_t DestroyNode(const SkipNonTempBase* self, SkipLinks* links, std::uint32_t level,
                          DestroyPair destroyPair) {
    if (links == nullptr) {
        return 0;
    }
    auto* const node = SkipNode<Pair>::Of(links);
    destroyPair(node->pair);
    if (self->deallocate != nullptr) {
        return self->deallocate(node, SkipNode<Pair>::Bytes(level));
    }
    return msvc6::GameOperatorDelete(node);
}

}  // namespace

}  // namespace s3re::watcom
