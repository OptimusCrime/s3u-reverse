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
// Our replacements called here (S3RE_CALL, game/call.h). The string pairs'
// destructors take the pair.
void __fastcall DestroyStringMember04_459440(s3re::watcom::StringKeyVal* self, void* edx);  // framework/string_members.cpp
void __fastcall DestroyStringMember04_49a070(s3re::watcom::StringKeyVal* self, void* edx);  // framework/string_members.cpp
void __fastcall EmptyDestructor(const void* object, void* edx);      // debug_log.cpp: the folded empty destructor 0x428720
void __cdecl Lobby_DestroyMessageBlockAt4();  // framework/forwarding_thunks.cpp (naked thunk; called as DestroyMessageBlockPair)
}  // namespace s3re::game

namespace s3re::watcom {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall StringVectorDestructor_459550(VectorKeyVal* self, void* edx);  // string_vector.cpp
std::uint32_t __fastcall VectorDestructor_473290(VectorKeyVal* self, void* edx);        // vectors_net_thread.cpp

using SkipNewNodeFn = SkipLinks*(__fastcall*)(SkipNonTempBase* self, void* edx, const StringKeyVal* pair,
                                                 std::int32_t level);

namespace {

constexpr std::uint32_t kWholeString = 0xFFFFFFFF;  // npos as the inlined copy has it (a constant)

SkipLinks* NewStringNode(const SkipNonTempBase* self, const StringKeyVal* pair, std::int32_t level) {
    // The original leaves the size in EDX too.
    const std::uint32_t size = SkipNode<StringKeyVal>::Bytes(static_cast<std::uint32_t>(level));
    auto* const node = AllocateNode<StringKeyVal>(self, level, size);
    if (node == nullptr) {
        return nullptr;
    }
    node->pair.key = pair->key;
    msvc6::String& copy = node->pair.value;
    copy.allocator = msvc6::AllocatorByteFrom(node);  // deliberate: the original's reused stack slot
    copy.ptr = nullptr;
    copy.len = 0;
    copy.res = 0;
    msvc6::String_AssignSubstr(&copy, nullptr, &pair->value, 0, kWholeString);
    return node->Links();
}

}  // namespace

// Purpose: Creates a node of the menus' string dictionaries (a copy of the
// key and the string, room for `level` forward pointers).
s3re::watcom::SkipLinks* __fastcall SkipNewNode_458e20(s3re::watcom::SkipNonTempBase* self, void*, const s3re::watcom::StringKeyVal* pair, std::int32_t level) {
    return NewStringNode(self, pair, level);
}
s3re::watcom::SkipLinks* __fastcall SkipNewNode_499b90(s3re::watcom::SkipNonTempBase* self, void*, const s3re::watcom::StringKeyVal* pair, std::int32_t level) {
    return NewStringNode(self, pair, level);
}

S3RE_HOOK(0x00458e20, SkipNewNode_458e20, decltype(&SkipNewNode_458e20), Original_SkipNewNode_458e20, SkipNewNode_458e20);
S3RE_HOOK(0x00499b90, SkipNewNode_499b90, decltype(&SkipNewNode_499b90), Original_SkipNewNode_499b90, SkipNewNode_499b90);

using SkipDestroyNodeFn = std::uint32_t(__fastcall*)(SkipNonTempBase* self, void* edx, SkipLinks* node,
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

// The adjustor thunk 0x60b2d0 (the destructor of a member at +4) under the
// pair's type (S3RE_FOLDED, game/call.h).
void __fastcall DestroyMessageBlockPair(MessageBlockKeyVal* self, void*) {
    self->value->Destroy();
}
S3RE_FOLDED(0x0060b2d0, game::Lobby_DestroyMessageBlockAt4, DestroyMessageBlockPair);

}  // namespace

// Purpose: Frees a node of the menus' string dictionaries, the network's
// request and sync tables and the lobby's message blocks.
std::uint32_t __fastcall SkipDestroyNode_499d60(s3re::watcom::SkipNonTempBase* self, void*, s3re::watcom::SkipLinks* node, std::uint32_t level) {
    return DestroyNode<StringKeyVal>(self, node, level, [](StringKeyVal& pair) {
        S3RE_CALL(0x0049a070, game::DestroyStringMember04_49a070)(&pair, nullptr);
    });
}
std::uint32_t __fastcall SkipDestroyNode_458ff0(s3re::watcom::SkipNonTempBase* self, void*, s3re::watcom::SkipLinks* node, std::uint32_t level) {
    return DestroyNode<StringKeyVal>(self, node, level, [](StringKeyVal& pair) {
        S3RE_CALL(0x00459440, game::DestroyStringMember04_459440)(&pair, nullptr);
    });
}
std::uint32_t __fastcall SkipDestroyNode_4591b0(s3re::watcom::SkipNonTempBase* self, void*, s3re::watcom::SkipLinks* node, std::uint32_t level) {
    return DestroyNode<VectorKeyVal>(self, node, level, [](VectorKeyVal& pair) {
        S3RE_CALL(0x00459550, StringVectorDestructor_459550)(&pair, nullptr);
    });
}
std::uint32_t __fastcall SkipDestroyNode_472dc0(s3re::watcom::SkipNonTempBase* self, void*, s3re::watcom::SkipLinks* node, std::uint32_t level) {
    return DestroyNode<VectorKeyVal>(self, node, level, [](VectorKeyVal& pair) {
        S3RE_CALL(0x00473290, VectorDestructor_473290)(&pair, nullptr);
    });
}
std::uint32_t __fastcall SkipDestroyNode_472eb0(s3re::watcom::SkipNonTempBase* self, void*, s3re::watcom::SkipLinks* node, std::uint32_t level) {
    return DestroyNode<SyncInfoKeyVal>(self, node, level, [](SyncInfoKeyVal& pair) {
        S3RE_CALL(0x00428720, game::EmptyDestructor)(&pair, nullptr);
    });
}
std::uint32_t __fastcall SkipDestroyNode_60a760(s3re::watcom::SkipNonTempBase* self, void*, s3re::watcom::SkipLinks* node, std::uint32_t level) {
    return DestroyNode<MessageBlockKeyVal>(self, node, level, [](MessageBlockKeyVal& pair) {
        S3RE_CALL(0x0060b2d0, DestroyMessageBlockPair)(&pair, nullptr);
    });
}

S3RE_HOOK(0x00499d60, SkipDestroyNode_499d60, decltype(&SkipDestroyNode_499d60), Original_SkipDestroyNode_499d60,
          SkipDestroyNode_499d60);
S3RE_HOOK(0x00458ff0, SkipDestroyNode_458ff0, decltype(&SkipDestroyNode_458ff0), Original_SkipDestroyNode_458ff0,
          SkipDestroyNode_458ff0);
S3RE_HOOK(0x004591b0, SkipDestroyNode_4591b0, decltype(&SkipDestroyNode_4591b0), Original_SkipDestroyNode_4591b0,
          SkipDestroyNode_4591b0);
S3RE_HOOK(0x00472dc0, SkipDestroyNode_472dc0, decltype(&SkipDestroyNode_472dc0), Original_SkipDestroyNode_472dc0,
          SkipDestroyNode_472dc0);
S3RE_HOOK(0x00472eb0, SkipDestroyNode_472eb0, decltype(&SkipDestroyNode_472eb0), Original_SkipDestroyNode_472eb0,
          SkipDestroyNode_472eb0);
S3RE_HOOK(0x0060a760, SkipDestroyNode_60a760, decltype(&SkipDestroyNode_60a760), Original_SkipDestroyNode_60a760,
          SkipDestroyNode_60a760);

}  // namespace s3re::watcom
