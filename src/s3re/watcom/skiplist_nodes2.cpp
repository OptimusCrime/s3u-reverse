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
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/skip_list.h"
#include "watcom/dictionary_lifetime.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h); the lobby message
// block's members (framework/framework_small.cpp, net/protocol_messages.cpp).
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_CLMMessageBlock_Construct(s3re::game::framework::CLMMessageBlock* self, void* edx, s3re::game::lobby::SocketAddress* key,
                                                         std::uint32_t messageId);
}  // namespace s3re::game

namespace s3re::watcom {

// Our replacements called here (S3RE_CALL, game/call.h).
VectorBase* __fastcall VectorConstructor_468330(VectorBase* self, void* edx, std::uint32_t capacity,
                                                std::uint32_t grow);  // vectors_sessions.cpp
VectorBase* __fastcall VectorConstructor_462c70(VectorBase* self, void* edx, std::uint32_t capacity,
                                                std::uint32_t grow);                         // vectors_sessions.cpp
std::uint32_t __fastcall VectorDestructor_462eb0(VectorBase* self, void* edx);               // vectors_sessions.cpp
void __fastcall VectorBaseCopy_4732f0(VectorBase* self, void* edx, const VectorBase* from);  // below

namespace vt = game::vtables;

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

s3re::watcom::SkipLinks* __fastcall SkipNewNode_472e60(s3re::watcom::SkipNonTempBase* self, void* edx, const s3re::watcom::KeyValue<s3re::game::net::SyncInfo>* pair, std::int32_t level);
s3re::watcom::SkipLinks* __fastcall SkipNewNode_472c70(s3re::watcom::SkipNonTempBase* self, void* edx, const s3re::watcom::KeyValue<s3re::watcom::VectorBase>* pair, std::int32_t level);
s3re::watcom::SkipLinks* __fastcall SkipNewNode_60a6d0(s3re::watcom::SkipNonTempBase* self, void* edx, const s3re::watcom::KeyValue<s3re::msvc6::ObjectBytes<s3re::game::framework::CLMMessageBlock>>* pair, std::int32_t level);
s3re::watcom::SkipLinks* __fastcall SkipNewNode_459030(s3re::watcom::SkipNonTempBase* self, void* edx, const s3re::watcom::KeyValue<s3re::watcom::VectorBase>* pair, std::int32_t level);
s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* __fastcall SkipDictConstructor_457c10(s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* self, void* edx, std::uint32_t a, std::uint32_t b);
s3re::game::lobby_protocol::BlockDict* __fastcall SkipDictCopy_609a20(s3re::game::lobby_protocol::BlockDict* self, void* edx, const s3re::game::lobby_protocol::BlockDict* from);
void __fastcall VectorBaseCopy_4732f0(VectorBase* self, void* edx, const VectorBase* from);
s3re::watcom::VectorBase* __fastcall SkipIterValue_472ef0(const s3re::watcom::SkipListIterBase* self, void* edx, s3re::watcom::VectorBase* result);
s3re::watcom::SkipLinks* __fastcall SkipNewNode_4a6d40(s3re::watcom::SkipNonTempBase* self, void* edx, const s3re::watcom::KeyValue<std::uint32_t>* pair, std::int32_t level);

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
constexpr std::uint32_t kWholeString = 0xFFFFFFFF;          // npos as the inlined copy has it
constexpr std::uint32_t kDictVectorCapacity = 10;
constexpr std::uint32_t kDictVectorGrow = 5;
constexpr std::uintptr_t kMessageBlockConstruct = 0x00601370;  // Lobby::CLMMessageBlock(int, int)
constexpr std::uintptr_t kSkipBaseAssign = 0x0060ba60;        // WCSkipNonTempBase::base_assign (original)
constexpr std::uintptr_t kVoidVectorConstruct = 0x00468330;        // WCVectorBase<void*>(capacity, grow) (ours)
constexpr std::uintptr_t kSortedVoidVectorConstruct = 0x00462c70;  // WCSortedVectorBase<void*>(capacity, grow) (ours)
constexpr std::uintptr_t kVoidVectorDestroy = 0x00462eb0;          // ~WCBareVectorBase<void*> (ours)
constexpr std::uintptr_t kPtrVectorAssign = 0x004732f0;            // base_copy (ours, above)
constexpr std::uint32_t kDefaultCapacity = 10;
constexpr std::uint32_t kDefaultGrow = 5;

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

using ExecuteTypes = WCPtrSortedVector<game::net::CExecuteType>;

// A node whose pair is copied as plain dwords.
template <typename Pair>
SkipLinks* NewPlainNode(const SkipNonTempBase* self, void* edx, const Pair* pair, std::int32_t level) {
    auto* const node = AllocateNode<Pair>(self, level, Word(edx));
    if (node == nullptr) {
        return nullptr;
    }
    node->pair = *pair;
    return &node->links;
}

}  // namespace

// Purpose: Creates a node of the network's sync-info dictionary (a copy of
// the key and the 8-byte value).
s3re::watcom::SkipLinks* __fastcall SkipNewNode_472e60(s3re::watcom::SkipNonTempBase* self, void* edx, const s3re::watcom::KeyValue<s3re::game::net::SyncInfo>* pair, std::int32_t level) {
    return NewPlainNode(self, edx, pair, level);
}

// Purpose: Creates a node of the dictionaries with 4-byte keys and values
// (the map file's chunk dictionaries, the CD audio's windows, ...: a copy
// of the key and the value).
s3re::watcom::SkipLinks* __fastcall SkipNewNode_4a6d40(s3re::watcom::SkipNonTempBase* self, void* edx, const s3re::watcom::KeyValue<std::uint32_t>* pair, std::int32_t level) {
    return NewPlainNode(self, edx, pair, level);
}

// Purpose: Creates a node of the network's request table (a copy of the
// key and of its vector of requests).
s3re::watcom::SkipLinks* __fastcall SkipNewNode_472c70(s3re::watcom::SkipNonTempBase* self, void* edx, const s3re::watcom::KeyValue<s3re::watcom::VectorBase>* pair, std::int32_t level) {
    auto* const node = AllocateNode<VectorKeyVal>(self, level, Word(edx));
    if (node == nullptr) {
        return nullptr;
    }
    node->pair.key = pair->key;
    CopyConstructVectorOf<ExecuteTypes>(&node->pair.value, &pair->value);
    return &node->links;
}

// Purpose: Creates a node of the lobby protocol's message-block dictionary
// (a copy of the key and of the message block).
s3re::watcom::SkipLinks* __fastcall SkipNewNode_60a6d0(s3re::watcom::SkipNonTempBase* self, void* edx, const s3re::watcom::KeyValue<s3re::msvc6::ObjectBytes<s3re::game::framework::CLMMessageBlock>>* pair, std::int32_t level) {
    auto* const node = AllocateNode<MessageBlockKeyVal>(self, level, Word(edx));
    if (node == nullptr) {
        return nullptr;
    }
    node->pair.key = pair->key;
    node->pair.value->Copy(pair->value.get());
    return &node->links;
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
    return &node->links;
}

// Purpose: Constructor of the lobby's dictionary of string lists (with an
// empty list as the default value).
s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* __fastcall SkipDictConstructor_457c10(s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* self, void*, std::uint32_t a, std::uint32_t b) {
    ConstructDictionaryOf<unsigned, StringList>(self, a, b);
    return self;
}

// Purpose: Copies the elements of a vector of pointers into another (the
// assignment used by the request tables' iterators, the game settings' and
// the DirectPlay player lists).
void __fastcall VectorBaseCopy_4732f0(VectorBase* self, void*, const VectorBase* from) {
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = 0;
        return;
    }
    self->data = msvc6::GameOperatorNew(self->capacity * 4);
    if (self->data == 0) {
        self->filled = 0;
        self->capacity = 0;  // (then the library's empty error hook 0x59f200)
        return;
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {  // (filled and both blocks re-read per element)
        void** const to = static_cast<void**>(self->data) + i;
        if (to != nullptr) {
            *to = static_cast<void* const*>(from->data)[i];
        }
    }
}

// Purpose: Copy constructor of the lobby protocol's message-block
// dictionary (its parameters, an empty default block, then every entry).
s3re::game::lobby_protocol::BlockDict* __fastcall SkipDictCopy_609a20(s3re::game::lobby_protocol::BlockDict* self, void*, const s3re::game::lobby_protocol::BlockDict* from) {
    using Dict = game::lobby_protocol::MessageBlockDict;
    // raw-ok: the same bytes (static_assert in value_skip_list.h)
    ::new (static_cast<void*>(self)) Dict(*reinterpret_cast<const Dict*>(from));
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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the dictionary's allocator is a test function that logs (size,
// EDX) and returns one fixed block (or null), so both runs build the node
// at the same address (operator new's path: the emulator specs); the pair
// is random (vectors of 0..6 elements, capacity -1..8, strings with or
// without a buffer, count bytes near the sharing limit). CLMMessageBlock's
// copy constructor and the skip-list base constructor are recording stubs.
// Compared: EAX, the node block (the vector blocks by contents, their
// addresses as null or not, strings as shared or not), the allocator log,
// the stub calls and the source strings' count bytes.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kAllocator = 0x5c;  // the dictionary's node allocator (0: operator new)
constexpr std::uint32_t kDictVector = 0x7c;  // the value vector of 0x457c10's dictionary
std::uint32_t& Dword(std::uint32_t address) {
    return *reinterpret_cast<std::uint32_t*>(address);
}

constexpr std::size_t kNodeBlock = 0x100;
std::uint8_t g_node[kNodeBlock];
bool g_allocFails = false;
std::vector<std::uint32_t> g_allocLog;

std::uint32_t __fastcall TestAllocate(std::uint32_t size, void* edx) {
    g_allocLog.push_back(size);
    g_allocLog.push_back(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(edx)));
    return g_allocFails ? 0 : reinterpret_cast<std::uint32_t>(g_node);
}

// The pair: a key and a vector of `filled` dwords or strings (fixed
// storage, rebuilt identically before each run, so both runs see the same
// addresses).
struct PairData {
    std::uint8_t bytes[0x40];
    std::uint32_t dwords[8];
    msvc6::String strings[8];
    char texts[8][16];
};
PairData g_pair;

void MakePair(test::Rng& rng, bool strings) {
    PairData& p = g_pair;
    rng.Fill(p.bytes, sizeof(p.bytes));
    auto* v = reinterpret_cast<VectorBase*>(p.bytes + 4);
    const std::int32_t filled = static_cast<std::int32_t>(rng.Below(7));
    const std::int32_t capacity = rng.Chance(1, 8) ? rng.Range(-1, 0) : filled + rng.Range(0, 2);
    v->capacity = static_cast<std::uint32_t>(capacity);
    v->filled = rng.Chance(1, 10) ? rng.Range(-1, filled) : filled;  // (never more than the capacity: a heap overflow)
    for (int k = 0; k < 8; ++k) {
        p.dwords[k] = rng.Next32();
        char* text = p.texts[k];
        const std::uint32_t len = rng.Below(12);
        text[0] = static_cast<char>(rng.Chance(1, 4) ? 0xfe + rng.Below(2) : rng.Below(3));  // the count byte
        for (std::uint32_t c = 0; c < len; ++c) {
            text[1 + c] = static_cast<char>('a' + rng.Below(26));
        }
        text[1 + len] = 0;
        msvc6::String& str = p.strings[k];
        str.allocator = static_cast<std::uint8_t>(rng.Next32());
        const bool buffer = rng.Chance(4, 5);
        str.ptr = buffer ? text + 1 : nullptr;
        str.len = buffer ? len : 0;
        str.res = str.len;
    }
    v->data = rng.Chance(1, 10) ? nullptr : (strings ? static_cast<void*>(p.strings) : static_cast<void*>(p.dwords));
    if (v->data == 0) {
        v->filled = 0;  // (elements without a block: both fault, and the original's catch(...) then frees the node)
    }
}

// The tables call every instantiation with an untyped pair (test::AnyFunction).
using NewNodeFn = SkipLinks*(__fastcall*)(SkipNonTempBase* self, void* edx, const void* pair, std::int32_t level);

struct NodeRun {
    std::uint32_t eax = 0;
    std::uint8_t node[kNodeBlock] = {};
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    std::vector<std::uint32_t> vectorDwords;
    std::vector<std::string> vectorStrings;
    std::vector<std::uint8_t> counts;  // the source strings' count bytes afterwards
};

// (The copied strings are not freed: a shared buffer points into g_pair.)
NodeRun RunNode(NewNodeFn fn, const std::uint8_t* initialNode, std::int32_t level, std::uint32_t edx, bool strings) {
    NodeRun run;
    std::memcpy(g_node, initialNode, kNodeBlock);
    g_allocLog.clear();
    std::uint8_t dictionary[0x80] = {};
    Dword(reinterpret_cast<std::uint32_t>(dictionary) + kAllocator) = reinterpret_cast<std::uint32_t>(&TestAllocate);
    {
        test::CalleeStubs stubs;
        stubs.Install<1, kMessageBlockCopy>([](game::CGameData*, std::uint32_t, const std::uint32_t*) { return 0u; });
        stubs.SetWorld(reinterpret_cast<game::CGameData*>(g_node));
        run.eax = reinterpret_cast<std::uint32_t>(fn(reinterpret_cast<SkipNonTempBase*>(dictionary),
                                                     reinterpret_cast<void*>(static_cast<std::uintptr_t>(edx)),
                                                     g_pair.bytes, level));
        run.calls = stubs.Take();
    }
    run.log = g_allocLog;
    std::memcpy(run.node, g_node, kNodeBlock);
    if (run.eax != 0) {
        run.eax -= reinterpret_cast<std::uint32_t>(g_node);
        auto* v = reinterpret_cast<VectorBase*>(g_node + 4);
        if (v->data != 0 && run.eax == 0x20) {  // (0x472c70 / 0x459030: a vector copy at +4); noqa-style: offsets
            for (std::int32_t k = 0; k < v->filled && k < 8; ++k) {
                if (strings) {
                    const auto& str = reinterpret_cast<const msvc6::String*>(v->data)[k];
                    const bool shared = str.ptr != nullptr && str.ptr == g_pair.strings[k].ptr;
                    run.vectorStrings.emplace_back(str.ptr != nullptr ? std::string(str.ptr, str.len) : "<null>");
                    run.vectorStrings.back() += shared ? "=" : "+";
                    run.vectorStrings.back() += static_cast<char>(str.allocator);
                    run.vectorStrings.back() += std::to_string(str.len) + "/" + std::to_string(str.res);
                } else {
                    run.vectorDwords.push_back(reinterpret_cast<const std::uint32_t*>(v->data)[k]);
                }
            }
            msvc6::GameOperatorDelete(v->data);
            std::memset(run.node + 4 + offsetof(VectorBase, data), 1, 4);  // compared as "a block"
        }
    }
    for (const auto& text : g_pair.texts) {
        run.counts.push_back(static_cast<std::uint8_t>(text[0]));
    }
    return run;
}

struct NodePair {
    NewNodeFn original, ours;
    std::uint32_t address;
    bool strings;
    std::uint32_t compared;  // node bytes compared (the pair)
};

bool CompareNewNodes(test::Context& ctx, const NodePair& f, int cases) {
    for (int i = 0; i < cases; ++i) {
        std::uint8_t initialNode[kNodeBlock];
        ctx.rng().Fill(initialNode, sizeof(initialNode));
        const std::int32_t level = 1 + static_cast<std::int32_t>(ctx.rng().Below(12));
        g_allocFails = ctx.rng().Chance(1, 8);
        const std::uint32_t edx = ctx.rng().Next32();
        test::Rng pairRng = ctx.rng();
        ctx.rng().Next32();
        test::Rng again = pairRng;
        MakePair(pairRng, f.strings);
        const NodeRun ra = RunNode(f.original, initialNode, level, edx, f.strings);
        MakePair(again, f.strings);
        const NodeRun rb = RunNode(f.ours, initialNode, level, edx, f.strings);
        if (!S3RE_EXPECT_EQ(ra.eax, rb.eax) || !S3RE_EXPECT_MEM_EQ(ra.node, rb.node, f.compared) ||
            !S3RE_EXPECT(ra.log == rb.log) || !S3RE_EXPECT(ra.calls == rb.calls) ||
            !S3RE_EXPECT(ra.vectorDwords == rb.vectorDwords) || !S3RE_EXPECT(ra.vectorStrings == rb.vectorStrings) ||
            !S3RE_EXPECT(ra.counts == rb.counts)) {
            ctx.Fail(__FILE__, __LINE__, "  0x%x case %d, level %d", f.address, i, level);
            return false;
        }
    }
    return true;
}

// A function-local table (built on the first call, when the test runs): at
// namespace scope it would copy the Original_ pointers at DLL start-up,
// before the hooks are installed, i.e. the hooked addresses (ours).
const std::vector<NodePair>& NodePairs() {
    static const std::vector<NodePair> table = {
        {static_cast<NewNodeFn>(test::AnyFunction(Original_SkipNewNode_472e60)),
         static_cast<NewNodeFn>(test::AnyFunction(&SkipNewNode_472e60)), 0x472e60, false, 0x0c},
        {static_cast<NewNodeFn>(test::AnyFunction(Original_SkipNewNode_472c70)),
         static_cast<NewNodeFn>(test::AnyFunction(&SkipNewNode_472c70)), 0x472c70, false, 0x20},
        {static_cast<NewNodeFn>(test::AnyFunction(Original_SkipNewNode_60a6d0)),
         static_cast<NewNodeFn>(test::AnyFunction(&SkipNewNode_60a6d0)), 0x60a6d0, false, 0x04},
        {static_cast<NewNodeFn>(test::AnyFunction(Original_SkipNewNode_459030)),
         static_cast<NewNodeFn>(test::AnyFunction(&SkipNewNode_459030)), 0x459030, true, 0x20},
        {static_cast<NewNodeFn>(test::AnyFunction(Original_SkipNewNode_4a6d40)),
         static_cast<NewNodeFn>(test::AnyFunction(&SkipNewNode_4a6d40)), 0x4a6d40, false, 0x08},
    };
    return table;
}

// Wrong: the request vector's length not copied.
SkipLinks* __fastcall WrongNewNode(SkipNonTempBase* self, void* edx, const VectorKeyVal* pair, std::int32_t level) {
    SkipLinks* const node = SkipNewNode_472c70(self, edx, pair, level);
    if (node != nullptr) {
        SkipNode<VectorKeyVal>::Of(node)->pair.value.length = 0;
    }
    return node;
}

using StringVectorDict = SkipListDict<VectorBase>;

bool CompareDictConstructor(test::Context& ctx, DictConstructFn ours, int cases) {
    constexpr std::size_t kDict = 0x98;
    for (int i = 0; i < cases; ++i) {
        std::uint8_t initial[kDict];
        ctx.rng().Fill(initial, sizeof(initial));
        const std::uint32_t a = ctx.rng().Next32(), b = ctx.rng().Next32();
        auto run = [&](DictConstructFn fn, std::uint8_t* object, std::vector<test::StubCall>& calls) {
            std::memcpy(object, initial, kDict);
            test::CalleeStubs stubs;
            // (As the real one, it clears +4: the class's WCExcept part does too.)
            stubs.Install<3, kSkipBaseConstruct>(
                [](game::CGameData* world, std::uint32_t self, const std::uint32_t*) {
                    reinterpret_cast<SkipNonTempBase*>(world)->unk04 = 0;
                    return self;
                });
            stubs.SetWorld(reinterpret_cast<game::CGameData*>(object));
            const std::uint32_t eax = static_cast<std::uint32_t>(
                reinterpret_cast<std::uintptr_t>(fn(reinterpret_cast<StringVectorDict*>(object), nullptr, a, b)) -
                reinterpret_cast<std::uintptr_t>(object));
            calls = stubs.Take();
            auto* v = reinterpret_cast<VectorBase*>(object + kDictVector);
            msvc6::GameOperatorDelete(v->data);
            v->data = reinterpret_cast<void*>(v->data != nullptr ? 1 : 0);
            return eax;
        };
        std::uint8_t oa[kDict], ob[kDict];
        std::vector<test::StubCall> ca, cb;
        const std::uint32_t ea = run(Original_SkipDictConstructor_457c10, oa, ca);
        const std::uint32_t eb = run(ours, ob, cb);
        if (!S3RE_EXPECT_EQ(ea, eb) || !S3RE_EXPECT_MEM_EQ(oa, ob, kDict) || !S3RE_EXPECT(ca == cb)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return false;
        }
    }
    return true;
}

// Wrong: the vector's growth step 10.
StringVectorDict* __fastcall WrongDictConstructor(StringVectorDict* self, void* edx, std::uint32_t a, std::uint32_t b) {
    SkipDictConstructor_457c10(self, edx, a, b);
    self->last.value.grow = 10;
    return self;
}

// The message-block dictionary's copy constructor: its callees stubbed
// (the base constructor returns `this`), the source fixed.
bool CompareDictCopy(test::Context& ctx, DictCopyFn ours, int cases) {
    constexpr std::size_t kDict = 0xa4;
    std::uint8_t from[kDict];
    for (int i = 0; i < cases; ++i) {
        std::uint8_t initial[kDict];
        ctx.rng().Fill(initial, sizeof(initial));
        ctx.rng().Fill(from, sizeof(from));
        auto run = [&](DictCopyFn fn, std::uint8_t* object, std::vector<test::StubCall>& calls) {
            std::memcpy(object, initial, kDict);
            test::CalleeStubs stubs;
            const auto self = [](game::CGameData*, std::uint32_t self, const std::uint32_t*) { return self; };
            // (As the real one, it clears +4: the template's inlined
            // WCExcept part does so too.)
            stubs.Install<3, kSkipBaseConstruct>(
                [](game::CGameData* world, std::uint32_t self, const std::uint32_t*) {
                    reinterpret_cast<SkipNonTempBase*>(world)->unk04 = 0;
                    return self;
                });
            stubs.Install<2, kMessageBlockConstruct>(self);
            stubs.Install<1, kSkipBaseAssign>(self);
            stubs.SetWorld(reinterpret_cast<game::CGameData*>(object));
            using game::lobby_protocol::BlockDict;
            const std::uint32_t eax = static_cast<std::uint32_t>(
                reinterpret_cast<std::uintptr_t>(fn(reinterpret_cast<BlockDict*>(object), nullptr,
                                                    reinterpret_cast<const BlockDict*>(from))) -
                reinterpret_cast<std::uintptr_t>(object));
            calls = stubs.Take();
            return eax;
        };
        std::uint8_t oa[kDict], ob[kDict];
        std::vector<test::StubCall> ca, cb;
        const std::uint32_t ea = run(Original_SkipDictCopy_609a20, oa, ca);
        const std::uint32_t eb = run(ours, ob, cb);
        if (!S3RE_EXPECT_EQ(ea, eb) || !S3RE_EXPECT_MEM_EQ(oa, ob, kDict) || !S3RE_EXPECT(ca == cb)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return false;
        }
    }
    return true;
}

// Wrong: the base constructor gets the probability twice.
game::lobby_protocol::BlockDict* __fastcall WrongDictCopy(game::lobby_protocol::BlockDict* self, void* edx,
                                                          const game::lobby_protocol::BlockDict* from) {
    const_cast<game::lobby_protocol::BlockDict*>(from)->maxLevels = from->probability;
    return SkipDictCopy_609a20(self, edx, from);
}

// A source vector of 0..8 pointers (capacity -1..9, filled <= capacity,
// sometimes no block) for base_copy and the iterator's value().
struct CopySource {
    std::uint8_t pair[0x20];  // key, then the vector
    std::uint32_t block[9];
};
CopySource g_source;

VectorBase* MakeSource(test::Rng& rng) {
    rng.Fill(&g_source, sizeof(g_source));
    auto* v = reinterpret_cast<VectorBase*>(g_source.pair + 4);
    const std::int32_t capacity = rng.Chance(1, 8) ? rng.Range(-1, 0) : rng.Range(1, 9);
    v->capacity = static_cast<std::uint32_t>(capacity);
    v->filled = capacity > 0 ? rng.Range(-1, capacity) : rng.Range(-1, 2);
    v->data = rng.Chance(1, 10) && capacity <= 0 ? nullptr : static_cast<void*>(g_source.block);
    return v;
}

// The result vector's bytes with its block replaced by its contents.
std::vector<std::uint32_t> Flatten(VectorBase& v) {
    std::vector<std::uint32_t> out(reinterpret_cast<const std::uint32_t*>(&v),
                                   reinterpret_cast<const std::uint32_t*>(&v) + sizeof(VectorBase) / 4);
    out[2] = v.data != 0 ? 1 : 0;
    if (v.data != 0) {
        for (std::int32_t k = 0; k < v.filled && k < 9; ++k) {
            out.push_back(static_cast<const std::uint32_t*>(v.data)[k]);
        }
        msvc6::GameOperatorDelete(v.data);
    }
    return out;
}

bool CompareBaseCopy(test::Context& ctx, BaseCopyFn ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        VectorBase initial;
        ctx.rng().Fill(&initial, sizeof(initial));
        const VectorBase* from = MakeSource(ctx.rng());
        VectorBase a = initial, b = initial;
        Original_VectorBaseCopy_4732f0(&a, nullptr, from);
        ours(&b, nullptr, from);
        if (!S3RE_EXPECT(Flatten(a) == Flatten(b))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: capacity %d, filled %d", i, from->capacity, from->filled);
            return false;
        }
    }
    return true;
}

using IterValueFn = decltype(&SkipIterValue_472ef0);
bool CompareIterValue(test::Context& ctx, IterValueFn ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        SkipListIterBase iterator;
        ctx.rng().Fill(&iterator, sizeof(iterator));
        MakeSource(ctx.rng());
        iterator.current = ctx.rng().Chance(1, 4) ? nullptr : reinterpret_cast<SkipLinks*>(g_source.pair + sizeof(VectorKeyVal));
        VectorBase initial;
        ctx.rng().Fill(&initial, sizeof(initial));
        VectorBase a = initial, b = initial;
        const VectorBase* const ea = Original_SkipIterValue_472ef0(&iterator, nullptr, &a);
        const VectorBase* const eb = ours(&iterator, nullptr, &b);
        if (!S3RE_EXPECT(ea == &a && eb == &b) ||
            !S3RE_EXPECT(Flatten(a) == Flatten(b))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return false;
        }
    }
    return true;
}

// Wrong: base_copy copies one element less.
void __fastcall WrongBaseCopy(VectorBase* self, void* edx, const VectorBase* from) {
    VectorBaseCopy_4732f0(self, edx, from);
    if (self->data != nullptr && self->filled > 0) {
        static_cast<void**>(self->data)[self->filled - 1] = nullptr;
    }
}

// Wrong: value() leaves the length at 0.
VectorBase* __fastcall WrongIterValue(const SkipListIterBase* self, void* edx, s3re::watcom::VectorBase* result) {
    SkipIterValue_472ef0(self, edx, result);
    result->length = 0;
    return result;
}

}  // namespace

S3RE_TEST(WatcomSkipNewNodes2_MatchOriginal) {
    for (const NodePair& pair : NodePairs()) {
        if (!CompareNewNodes(ctx, pair, 1500)) {
            return;
        }
    }
    CompareDictConstructor(ctx, &SkipDictConstructor_457c10, 300);
    CompareDictCopy(ctx, &SkipDictCopy_609a20, 300);
    CompareBaseCopy(ctx, &VectorBaseCopy_4732f0, 2000);
    CompareIterValue(ctx, &SkipIterValue_472ef0, 2000);
}

S3RE_TEST(WatcomSkipNewNodes2_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareNewNodes(probe, {static_cast<NewNodeFn>(test::AnyFunction(Original_SkipNewNode_472c70)),
                            static_cast<NewNodeFn>(test::AnyFunction(&WrongNewNode)), 0x472c70, false, 0x20}, 1500);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    CompareDictConstructor(probe2, &WrongDictConstructor, 300);
    S3RE_EXPECT(probe2.failures() > 0);
    test::Context probe3(ctx.name(), 1, /*quiet=*/true);
    CompareDictCopy(probe3, &WrongDictCopy, 300);
    S3RE_EXPECT(probe3.failures() > 0);
    test::Context probe4(ctx.name(), 1, /*quiet=*/true);
    CompareBaseCopy(probe4, &WrongBaseCopy, 2000);
    S3RE_EXPECT(probe4.failures() > 0);
    test::Context probe5(ctx.name(), 1, /*quiet=*/true);
    CompareIterValue(probe5, &WrongIterValue, 2000);
    S3RE_EXPECT(probe5.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
