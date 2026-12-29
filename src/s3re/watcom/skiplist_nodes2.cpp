// More WCSkipListBase<WCSkipListDictKeyVal<K, V>>::base_new_node (vtable
// slot 3) instantiations (libs-r7) and a dictionary constructor with a
// value member. base_new_node: thiscall (const KeyVal* pair, int level)
// ret 8: a node of 4 * level + the pair's size + 4 bytes from the
// dictionary's allocator (+0x5c, fastcall with the size in ECX) or operator
// new; none: EAX = 0. Else the pair copied to the node's start; EAX = node +
// the pair's size (the forward pointers after it).
//   0x00472e60 <unsigned long, CNetSession::CSyncInfo>, pair 0xc: three
//     dwords copied. The allocator gets the caller's EDX.
//   0x00472c70 <unsigned long, WCPtrSortedVector<CExecuteType>>, pair 0x20:
//     the key, then the vector copy-constructed inline (CopyVector, the
//     pointers copied as dwords). The allocator gets the caller's EDX.
//   0x0060a6d0 <unsigned int, Lobby::CLMMessageBlock>, pair 0x28: the key,
//     then CLMMessageBlock's copy constructor 0x601470 (ours) on node + 4.
//     The allocator gets the caller's EDX.
//   0x00459030 <unsigned int, WCValOrderedVector<String>>, pair 0x20: the
//     key, then the vector copied inline, each string _Tidy(false) and
//     assign(source, 0, npos) with the low byte of the node's address as its
//     allocator byte (the compiler reused `level`'s stack slot for the node,
//     as in 0x458e20). The allocator gets the size in ECX and EDX.
//   0x004a6d40 (drawer-r11): slot 3 of 16 vtables of dictionaries with an
//     8-byte pair (identical code folded: <unsigned int, int>, <unsigned
//     int, void*>, <HWND, CCDAudio*>, ...), pair 8: two dwords copied. The
//     allocator gets the caller's EDX.
// WCValSkipListDict<unsigned int, WCValOrderedVector<String>>::
//   WCValSkipListDict (0x00457c10): (a, b) ret 8: WCSkipNonTempBase(a, b,
//   0), the base vtable 0x65721c, a WCValOrderedVector<String>(10, 5) at
//   +0x7c (inline), the dictionary's vtable 0x6571e4. EAX = this.
// WCBareVectorBase<void*>::base_copy (0x004732f0, was Net_sub_4732f0):
//   (const vector& from) ret 4: +4, filled and capacity from `from`, a new
//   block of capacity * 4 bytes if the capacity is positive (signed; none:
//   data 0; operator new failing: filled = capacity = 0, the error hook),
//   the `filled` pointers copied (filled and both blocks re-read, each
//   destination null-checked). Grow, length and the vtable are left to the
//   callers. EAX is not used by them.
// WCValSkipListDict<unsigned int, Lobby::CLMMessageBlock>'s copy constructor
//   (0x00609a20): (const dict& from) ret 4: WCSkipNonTempBase(from's +0x68,
//   +0x64, 0), vtable 0x65d588, the default value CLMMessageBlock(0, 0) at
//   +0x7c (0x601370), vtable 0x65d56c, base_assign(from) (0x60ba60).
// WCValSkipListDictIter<unsigned long, WCPtrSortedVector<CExecuteType>>::
//   value (0x00472ef0): (result) ret 4, a copy returned by value: on an
//   entry (node at +0xc), WCVectorBase<void*>(0, 0) at the result, vtable
//   0x657670, base_copy (0x4732f0) from the entry's vector (node - 0x1c),
//   its grow, and its length if there is a block (else 0); off an entry
//   (the library's error hook first) the same from a temporary empty
//   vector (10, 5), the result made by WCSortedVectorBase<void*>(0, 0)
//   instead, the temporary destroyed afterwards. EAX = result.

#include "game/call.h"
#include "game/net/protocol_layout.h"
#include "msvc6/allocator_byte.h"
#include "watcom/skip_list_pairs.h"
#include "watcom/vector_base.h"

#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "watcom/skip_list.h"
#include "watcom/dictionary_lifetime.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::watcom {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall VectorBaseCopy_4732f0(VectorBase* self, void* edx, const VectorBase* from);  // below

// The values of the dictionaries of strings and of string lists
// (watcom/dictionary_values.h). A node's strings have the low byte of its
// address as their allocator byte (deliberate: the original's reused stack
// slot).
using StringList = WCValOrderedVector<msvc6::String>;
template <>
void ClassValue<msvc6::String>::Construct(msvc6::String* value) {
    value->allocator = 0;
    msvc6::String_Tidy(value, nullptr, 0);
}
template <>
void ClassValue<msvc6::String>::CopyIntoNode(msvc6::String* to, const msvc6::String& from, const void* node) {
    to->allocator = msvc6::AllocatorByteFrom(node);
    msvc6::String_Tidy(to, nullptr, 0);
    msvc6::String_AssignSubstr(to, nullptr, &from, 0, 0xFFFFFFFFu);
}
template <>
void ClassValue<msvc6::String>::Destroy(msvc6::String* value) {
    value->Destroy();
}
template <>
void ClassValue<StringList>::Construct(StringList* value) {
    ::new (static_cast<void*>(value)) StringList(10, 5);
}
template <>
void ClassValue<StringList>::CopyIntoNode(StringList* to, const StringList& from, const void* node) {
    ::new (static_cast<void*>(to)) StringList(from, [node](VectorBase* self, const VectorBase* source) {
        CopyVector(self, source, self->vtable, sizeof(msvc6::String),
                   [node](std::int32_t, void* element, const void* value) {
                       ClassValue<msvc6::String>::CopyIntoNode(static_cast<msvc6::String*>(element),
                                                               *static_cast<const msvc6::String*>(value), node);
                   });
    });
}
template <>
void ClassValue<StringList>::Destroy(StringList* value) {
    DestroyInPlace(value);
}

s3re::watcom::SkipLinks* __fastcall SkipNewNode_472e60(s3re::watcom::SkipNonTempBase* self, std::uint32_t edx, const s3re::watcom::KeyValue<s3re::game::net::SyncInfo>* pair, std::int32_t level);
s3re::watcom::SkipLinks* __fastcall SkipNewNode_472c70(s3re::watcom::SkipNonTempBase* self, std::uint32_t edx, const s3re::watcom::KeyValue<s3re::watcom::VectorBase>* pair, std::int32_t level);
s3re::watcom::SkipLinks* __fastcall SkipNewNode_60a6d0(s3re::watcom::SkipNonTempBase* self, std::uint32_t edx, const s3re::watcom::KeyValue<s3re::msvc6::ObjectBytes<s3re::game::framework::CLMMessageBlock>>* pair, std::int32_t level);
s3re::watcom::SkipLinks* __fastcall SkipNewNode_459030(s3re::watcom::SkipNonTempBase* self, void* edx, const s3re::watcom::KeyValue<s3re::watcom::VectorBase>* pair, std::int32_t level);
s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* __fastcall SkipDictConstructor_457c10(s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* self, void* edx, std::uint32_t a, std::uint32_t b);
s3re::game::lobby_protocol::BlockDict* __fastcall SkipDictCopy_609a20(s3re::game::lobby_protocol::BlockDict* self, void* edx, const s3re::game::lobby_protocol::BlockDict* from);
void __fastcall VectorBaseCopy_4732f0(VectorBase* self, void* edx, const VectorBase* from);
s3re::watcom::VectorBase* __fastcall SkipIterValue_472ef0(const s3re::watcom::SkipListIterBase* self, void* edx, s3re::watcom::VectorBase* result);
s3re::watcom::SkipLinks* __fastcall SkipNewNode_4a6d40(s3re::watcom::SkipNonTempBase* self, std::uint32_t edx, const s3re::watcom::KeyValue<std::uint32_t>* pair, std::int32_t level);

S3RE_HOOK(0x00472e60, SkipNewNode_472e60, decltype(&SkipNewNode_472e60), Original_SkipNewNode_472e60, SkipNewNode_472e60);
S3RE_HOOK(0x00472c70, SkipNewNode_472c70, decltype(&SkipNewNode_472c70), Original_SkipNewNode_472c70, SkipNewNode_472c70);
S3RE_HOOK(0x0060a6d0, SkipNewNode_60a6d0, decltype(&SkipNewNode_60a6d0), Original_SkipNewNode_60a6d0, SkipNewNode_60a6d0);
S3RE_HOOK(0x00459030, SkipNewNode_459030, decltype(&SkipNewNode_459030), Original_SkipNewNode_459030, SkipNewNode_459030);
using DictConstructFn = decltype(&SkipDictConstructor_457c10);
S3RE_HOOK(0x00457c10, SkipDictConstructor_457c10, DictConstructFn, Original_SkipDictConstructor_457c10,
          SkipDictConstructor_457c10);
using BaseCopyFn = decltype(&VectorBaseCopy_4732f0);
S3RE_HOOK(0x004732f0, VectorBaseCopy_4732f0, BaseCopyFn, Original_VectorBaseCopy_4732f0, VectorBaseCopy_4732f0);
using DictCopyFn = decltype(&SkipDictCopy_609a20);
S3RE_HOOK(0x00609a20, SkipDictCopy_609a20, DictCopyFn, Original_SkipDictCopy_609a20, SkipDictCopy_609a20);
S3RE_HOOK(0x00472ef0, SkipIterValue_472ef0, decltype(&SkipIterValue_472ef0), Original_SkipIterValue_472ef0, SkipIterValue_472ef0);
S3RE_HOOK(0x004a6d40, SkipNewNode_4a6d40, decltype(&SkipNewNode_4a6d40), Original_SkipNewNode_4a6d40, SkipNewNode_4a6d40);

namespace {

constexpr std::uintptr_t kMessageBlockCopy = 0x00601470;  // Lobby::CLMMessageBlock's copy constructor (ours)
constexpr std::uintptr_t kSkipBaseConstruct = 0x0060b9f0;  // WCSkipNonTempBase::WCSkipNonTempBase (ours)
constexpr std::uintptr_t kMessageBlockConstruct = 0x00601370;  // Lobby::CLMMessageBlock(int, int)
constexpr std::uintptr_t kSkipBaseAssign = 0x0060ba60;        // WCSkipNonTempBase::base_assign (original)
constexpr std::uint32_t kDefaultCapacity = 10;
constexpr std::uint32_t kDefaultGrow = 5;

using ExecuteTypes = WCPtrSortedVector<game::net::CExecuteType>;

// A node whose pair is copied as plain dwords. (edx: what the caller leaves in
// EDX, a number like any; it goes on to the dictionary's allocator.)
template <typename Pair>
SkipLinks* NewPlainNode(const SkipNonTempBase* self, std::uint32_t edx, const Pair* pair, std::int32_t level) {
    auto* const node = AllocateNode<Pair>(self, level, edx);
    if (node == nullptr) {
        return nullptr;
    }
    node->pair = *pair;
    return node->Links();
}

}  // namespace

// Purpose: Creates a node of the network's sync-info dictionary (a copy of
// the key and the 8-byte value).
s3re::watcom::SkipLinks* __fastcall SkipNewNode_472e60(s3re::watcom::SkipNonTempBase* self, std::uint32_t edx, const s3re::watcom::KeyValue<s3re::game::net::SyncInfo>* pair, std::int32_t level) {
    return NewPlainNode(self, edx, pair, level);
}

// Purpose: Creates a node of the dictionaries with 4-byte keys and values
// (the map file's chunk dictionaries, the CD audio's windows, ...: a copy
// of the key and the value).
s3re::watcom::SkipLinks* __fastcall SkipNewNode_4a6d40(s3re::watcom::SkipNonTempBase* self, std::uint32_t edx, const s3re::watcom::KeyValue<std::uint32_t>* pair, std::int32_t level) {
    return NewPlainNode(self, edx, pair, level);
}

// Purpose: Creates a node of the network's request table (a copy of the
// key and of its vector of requests).
s3re::watcom::SkipLinks* __fastcall SkipNewNode_472c70(s3re::watcom::SkipNonTempBase* self, std::uint32_t edx, const s3re::watcom::KeyValue<s3re::watcom::VectorBase>* pair, std::int32_t level) {
    auto* const node = AllocateNode<VectorKeyVal>(self, level, edx);
    if (node == nullptr) {
        return nullptr;
    }
    node->pair.key = pair->key;
    CopyConstructVectorOf<ExecuteTypes>(&node->pair.value, &pair->value);
    return node->Links();
}

// Purpose: Creates a node of the lobby protocol's message-block dictionary
// (a copy of the key and of the message block).
s3re::watcom::SkipLinks* __fastcall SkipNewNode_60a6d0(s3re::watcom::SkipNonTempBase* self, std::uint32_t edx, const s3re::watcom::KeyValue<s3re::msvc6::ObjectBytes<s3re::game::framework::CLMMessageBlock>>* pair, std::int32_t level) {
    auto* const node = AllocateNode<MessageBlockKeyVal>(self, level, edx);
    if (node == nullptr) {
        return nullptr;
    }
    node->pair.key = pair->key;
    node->pair.value->Copy(pair->value.get());
    return node->Links();
}

// Purpose: Creates a node of the lobby's dictionary of string lists (a
// copy of the key and of its strings).
s3re::watcom::SkipLinks* __fastcall SkipNewNode_459030(s3re::watcom::SkipNonTempBase* self, void*, const s3re::watcom::KeyValue<s3re::watcom::VectorBase>* pair, std::int32_t level) {
    // The original leaves the size in EDX too.
    auto* const node =
        AllocateNode<VectorKeyVal>(self, level,
                                       SkipNode<VectorKeyVal>::Bytes(static_cast<std::uint32_t>(level)));
    if (node == nullptr) {
        return nullptr;
    }
    node->pair.key = pair->key;
    ClassValue<StringList>::CopyIntoNode(VectorOf<StringList>(&node->pair.value),
                                         *VectorOf<StringList>(const_cast<VectorBase*>(&pair->value)), node);
    return node->Links();
}

// Purpose: Constructor of the lobby's dictionary of string lists (with an
// empty list as the default value).
s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* __fastcall SkipDictConstructor_457c10(s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* self, void*, std::uint32_t a, std::uint32_t b) {
    ConstructDictionaryOf<unsigned, StringList>(self, a, b);
    return self;
}

// Purpose: Copies the elements of a vector of dwords into another (the
// assignment used by the request tables' iterators, the game settings' and
// the DirectPlay player lists; of pointers: PointerVector::CopyPart).
void __fastcall VectorBaseCopy_4732f0(VectorBase* self, void*, const VectorBase* from) {
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = 0;
        return;
    }
    self->data = msvc6::GameOperatorNew(self->capacity * sizeof(std::uint32_t));
    if (self->data == 0) {
        self->filled = 0;
        self->capacity = 0;  // (then the library's empty error hook 0x59f200)
        return;
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {  // (filled and both blocks re-read per element)
        std::uint32_t* const to = self->Words() + i;
        if (to != nullptr) {
            *to = from->Words()[i];
        }
    }
}

// Purpose: Copy constructor of the lobby protocol's message-block
// dictionary (its parameters, an empty default block, then every entry).
s3re::game::lobby_protocol::BlockDict* __fastcall SkipDictCopy_609a20(s3re::game::lobby_protocol::BlockDict* self, void*, const s3re::game::lobby_protocol::BlockDict* from) {
    using Dict = game::lobby_protocol::MessageBlockDict;
    const Dict* const source = DictionaryOf<unsigned, game::framework::CLMMessageBlock>(const_cast<game::lobby_protocol::BlockDict*>(from));
    ::new (static_cast<void*>(self)) Dict(*source);
    return self;
}

// Purpose: The value at the network request table iterator's position, a
// copy of its vector of requests (an empty vector when the iterator is not
// on an entry).
s3re::watcom::VectorBase* __fastcall SkipIterValue_472ef0(const s3re::watcom::SkipListIterBase* self, void*, s3re::watcom::VectorBase* result) {
    const SkipLinks* const node = self->current;
    auto* const out = result;
    if (node == nullptr) {
        // (The library's error hook 0x59f200 here.) A default value: an empty
        // WCVectorBase<void*>(10, 5), copied.
        const ExecuteTypes empty(kDefaultCapacity, kDefaultGrow);
        ::new (static_cast<void*>(out)) ExecuteTypes(empty);
        return result;
    }
    const auto* const value = &SkipNode<VectorKeyVal>::Of(node)->pair.value;
    CopyConstructVectorOf<ExecuteTypes>(out, value);
    return result;
}

}  // namespace s3re::watcom
