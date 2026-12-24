#pragma once

// Watcom's skip-list dictionaries and their iterators as C++ classes
// (docs/virtual_containers_plan.md), with the library's names and bases
// (RTTI, re/classes.json):
//
//   WCExcept <- WCSkipNonTempBase        the list itself, for any key and value
//            <- WCSkipListBase<K, V>     (the original's parameter: WCSkipListDictKeyVal<K, V>)
//            <- WCValSkipListDict<K, V>  + the pair of the last lookup
//   WCIterExcept <- WCSkipListIterBase<K, V> <- WCValSkipListDictIter<K, V>
//
// Slots of the dictionaries (`-`: _purecall):
//
//   class              0 (deleting ~)  1 Equivalent  2 LessThan  3 NewNode  4 DestroyNode  5 Insert
//   WCSkipNonTempBase  own             -             -           -          -              -
//   WCSkipListBase     own             -             -           own        own            own
//   WCValSkipListDict  own             own           own         ^          ^              ^
//
// How a value is constructed, copied and destroyed is its
// DictionaryValue<V> (watcom/dictionary_values.h).
//
// The plain structs (watcom/skip_list.h, skip_list_nodes.h) are the same
// bytes for code that isn't converted yet and for the library's functions
// that all the dictionaries share (skiplist_base.cpp, skiplist_ops.cpp);
// Plain() is the way from a dictionary to them.

#include "game/call.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "watcom/dictionary_values.h"
#include "watcom/error_hook.h"
#include "watcom/except.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace s3re::watcom {

// Our replacement called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall SkipListIter_Increment(SkipListIterBase* self, void* edx);  // list_iterators.cpp

#pragma pack(push, 1)
// A key and its value, in a node or in the dictionary. A class lies in it as
// ObjectBytes: only the library's own functions build and destroy it.
template <typename K, typename V>
struct WCSkipListDictKeyVal {
    using Stored = std::conditional_t<
        std::is_trivially_default_constructible_v<V> && std::is_trivially_destructible_v<V>, V, msvc6::ObjectBytes<V>>;

    V* Value() {
        if constexpr (std::is_same_v<Stored, V>) {
            return &value;
        } else {
            return value.get();
        }
    }
    const V* Value() const { return const_cast<WCSkipListDictKeyVal*>(this)->Value(); }

    K key;
    Stored value;
};

struct WCSkipNonTempBase : WCExcept {
    // The shared out-of-line constructor (0x60b9f0).
    WCSkipNonTempBase(std::uint32_t probabilityMask, std::uint32_t levels, std::uint32_t duplicates) {
        Plain()->Construct(probabilityMask, levels, duplicates);
    }
    ~WCSkipNonTempBase() noexcept(false) override;  // slot 0 (0x60bc80; not pure, unlike the vectors')
    // Whether the node's key is *key (not 0).
    virtual std::uint32_t Equivalent(const SkipLinks* node, const void* key) = 0;  // slot 1
    // Whether the node's key is less than *key (not 0).
    virtual std::uint32_t LessThan(const SkipLinks* node, const void* key) = 0;  // slot 2
    // A node with a copy of the pair; null: no memory.
    virtual SkipLinks* NewNode(const void* pair, std::int32_t nodeLevel) = 0;                  // slot 3
    virtual std::uint32_t DestroyNode(SkipLinks* node, std::uint32_t nodeLevel) = 0;           // slot 4
    // Inserts a copy of another dictionary's node; 0: refused.
    virtual std::uint32_t Insert(const SkipLinks* node) = 0;  // slot 5

    // The same object as the plain struct.
    // raw-ok: the same bytes (static_assert below)
    SkipNonTempBase* Plain() { return reinterpret_cast<SkipNonTempBase*>(this); }
    const SkipNonTempBase* Plain() const { return const_cast<WCSkipNonTempBase*>(this)->Plain(); }

    // Destroys all nodes.
    std::uint32_t Clear() { return Plain()->Clear(); }

    SkipLinks headerNode;           // +0x08 the header node: 20 next pointers,
    SkipLinks* headerNodeMore[19];  //       the first of them in headerNode
    std::uint32_t allowDuplicates;  // +0x58
    // +0x5c the node allocator (null: operator new); ECX = the size, EDX as
    // the caller leaves it
    void*(__fastcall* allocate)(std::uint32_t size, std::uint32_t edx);
    // +0x60 the node deallocator (null: operator delete); the node's block
    // and its size
    std::uint32_t(__fastcall* deallocate)(void* block, std::uint32_t size);
    std::uint32_t maxLevels;    // +0x64 the most links of a node
    std::uint32_t probability;  // +0x68 the level probability mask
    std::int32_t level;         // +0x6c the top level
    SkipLinks* header;          // +0x70 the header node (points to headerNode)
    std::int32_t count;         // +0x74
};
inline WCSkipNonTempBase::~WCSkipNonTempBase() noexcept(false) {}

template <typename K, typename V>
struct WCSkipListBase : WCSkipNonTempBase {
    using Pair = WCSkipListDictKeyVal<K, V>;

    // A whole node: the pair, then the links (its level + 1 next pointers).
    struct Node : SkipNodePair<Pair>, SkipLinks {
        // The node whose links these are (not null: told to the compiler, which
        // otherwise tests every cast to a derived class at another offset).
        static const Node* Of(const SkipLinks* links) {
            __assume(links != nullptr);
            return static_cast<const Node*>(links);
        }
        static Node* Of(SkipLinks* links) {
            __assume(links != nullptr);
            return static_cast<Node*>(links);
        }
        SkipLinks* Links() { return this; }
        static std::uint32_t Bytes(std::uint32_t nodeLevel) {
            return nodeLevel * sizeof(SkipLinks) + static_cast<std::uint32_t>(sizeof(Node));
        }
    };

    WCSkipListBase(std::uint32_t probabilityMask, std::uint32_t levels, std::uint32_t duplicates)
        : WCSkipNonTempBase(probabilityMask, levels, duplicates) {
        StoreOriginalVtable(this);
    }
    ~WCSkipListBase() noexcept(false) override;
    // slot 3: 0x458e20, 0x459030, 0x472c70, 0x472e60, 0x499b90, 0x4a6d40, 0x5c3510, 0x60a6d0
    SkipLinks* NewNode(const void* pair, std::int32_t nodeLevel) override;
    // slot 4: 0x458ff0, 0x4591b0, 0x472dc0, 0x472eb0, 0x499d60, 0x4a8f10, 0x5c35c0, 0x60a760
    std::uint32_t DestroyNode(SkipLinks* node, std::uint32_t nodeLevel) override;
    // slot 5: 0x428180, 0x472100, 0x472400, 0x499270, 0x609b90
    std::uint32_t Insert(const SkipLinks* node) override {
        return this->Plain()->BaseInsert(&Node::Of(node)->pair) != nullptr ? 1 : 0;
    }
};

// The (probability, levels) the game passes: (3, 8) or the library's own
// defaults, at each constructor call.
template <typename K, typename V>
struct WCValSkipListDict : WCSkipListBase<K, V> {
    using typename WCSkipListBase<K, V>::Pair;

    WCValSkipListDict(std::uint32_t probabilityMask, std::uint32_t levels)
        : WCSkipListBase<K, V>(probabilityMask, levels, 0) {
        DictionaryValue<V>::Construct(last.Value());
        StoreOriginalVtable(this);
    }
    // An empty dictionary with the source's parameters, then its entries.
    explicit WCValSkipListDict(const WCValSkipListDict& from) : WCValSkipListDict(from.probability, from.maxLevels) {
        StoreOriginalVtable(this);  // (delegating constructors set the compiler's vtable again)
        this->Plain()->BaseAssign(from.Plain());
    }
    // (The original stores the dictionary's vtable only where the value has
    // a destructor.)
    ~WCValSkipListDict() noexcept(false) override {
        if constexpr (!DictionaryValue<V>::kTrivialDestructor) {
            StoreOriginalVtable(this);
            DictionaryValue<V>::Destroy(last.Value());
        }
    }
    // slot 1: 0x472020, 0x4723c0, 0x4a6b00, 0x5c33a0, 0x6099e0
    std::uint32_t Equivalent(const SkipLinks* node, const void* key) override {
        return WCSkipListBase<K, V>::Node::Of(node)->pair.key == *static_cast<const K*>(key) ? 1 : 0;
    }
    // slot 2: 0x428100, 0x457a70, 0x472040, 0x4723e0, 0x4a6b20, 0x5c33c0, 0x609a00
    std::uint32_t LessThan(const SkipLinks* node, const void* key) override {
        return WCSkipListBase<K, V>::Node::Of(node)->pair.key < *static_cast<const K*>(key) ? 1 : 0;
    }

    // dictionary[key], inlined everywhere: the key's value, inserted as the
    // last lookup's value if missing; null if the insertion failed.
    V* ValueOf(K key) {
        last.key = key;
        SkipLinks* const node = this->Plain()->FindOrInsert(&last);
        return node != nullptr ? WCSkipListBase<K, V>::Node::Of(node)->pair.Value() : nullptr;
    }

    Pair last;  // +0x78 the pair of the last lookup (the value at +0x7c)
};

template <typename K, typename V>
struct WCSkipListIterBase : WCIterExcept {
    explicit WCSkipListIterBase(WCSkipListBase<K, V>& walked)
        : dictionary(&walked), current(nullptr), at_end(0) {
        StoreOriginalVtable(this);
    }
    ~WCSkipListIterBase() noexcept(false) override {}

    // To the next entry (at first: the first); 0 past the last. (0x499df0)
    std::uint32_t operator++() { return S3RE_CALL(0x00499df0, SkipListIter_Increment)(Plain(), nullptr); }

    // The same object as the plain struct.
    // raw-ok: the same bytes (static_assert below)
    SkipListIterBase* Plain() { return reinterpret_cast<SkipListIterBase*>(this); }

    WCSkipListBase<K, V>* dictionary;  // +0x08
    SkipLinks* current;                // +0x0c the current node (null: before the first)
    std::uint32_t at_end;              // +0x10 set once the iteration ran past the end
};

template <typename K, typename V>
struct WCValSkipListDictIter : WCSkipListIterBase<K, V> {
    explicit WCValSkipListDictIter(WCValSkipListDict<K, V>& walked) : WCSkipListIterBase<K, V>(walked) {
        StoreOriginalVtable(this);
    }
    ~WCValSkipListDictIter() noexcept(false) override {}

    // The entry it stands on (not before the first or past the last).
    WCSkipListDictKeyVal<K, V>& Entry() const { return WCSkipListBase<K, V>::Node::Of(this->current)->pair; }
};
#pragma pack(pop)

template <typename K, typename V>
WCSkipListBase<K, V>::~WCSkipListBase() noexcept(false) {
    StoreOriginalVtable(this);
    if (count != 0) {
        ErrorHook(this);
    }
    Clear();
}

template <typename K, typename V>
SkipLinks* WCSkipListBase<K, V>::NewNode(const void* pair, std::int32_t nodeLevel) {
    const std::uint32_t size = Node::Bytes(static_cast<std::uint32_t>(nodeLevel));
    void* const block = allocate != nullptr ? allocate(size, size) : msvc6::GameOperatorNew(size);
    if (block == nullptr) {
        return nullptr;
    }
    auto* const node = static_cast<Node*>(block);
    const auto* const from = static_cast<const Pair*>(pair);
    node->pair.key = from->key;
    DictionaryValue<V>::CopyIntoNode(node->pair.Value(), *from->Value(), node);
    return node->Links();
}

template <typename K, typename V>
std::uint32_t WCSkipListBase<K, V>::DestroyNode(SkipLinks* links, std::uint32_t nodeLevel) {
    if (links == nullptr) {
        return 0;
    }
    Node* const node = Node::Of(links);
    if constexpr (!DictionaryValue<V>::kTrivialDestructor) {
        DictionaryValue<V>::Destroy(node->pair.Value());
    }
    return deallocate != nullptr ? deallocate(node, Node::Bytes(nodeLevel)) : msvc6::GameOperatorDelete(node);
}

}  // namespace s3re::watcom

#include "watcom/value_skip_list_vtables.h"

namespace s3re::watcom {

static_assert(sizeof(void*) != 4 || sizeof(WCSkipNonTempBase) == sizeof(SkipNonTempBase));
static_assert(sizeof(void*) != 4 || offsetof(WCSkipNonTempBase, allowDuplicates) == offsetof(SkipNonTempBase, allowDuplicates));
static_assert(sizeof(void*) != 4 || offsetof(WCSkipNonTempBase, count) == offsetof(SkipNonTempBase, count));
static_assert(sizeof(void*) != 4 || sizeof(WCValSkipListDict<unsigned, void*>) == 0x80);
static_assert(sizeof(void*) != 4 || sizeof(WCValSkipListDictIter<unsigned, void*>) == sizeof(SkipListIterBase));

}  // namespace s3re::watcom
