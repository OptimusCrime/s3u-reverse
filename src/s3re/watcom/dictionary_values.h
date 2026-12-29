#pragma once

// What Watcom's skip-list dictionaries (watcom/value_skip_list.h) do with
// their values: DictionaryValue<V>. The classes the game has as values are
// declared here, so that no file can miss one; each is defined by the file
// that converts its dictionary (docs/history/virtual_containers_plan.md).

#include "watcom/element_classes.h"

namespace s3re::watcom {

template <typename T>
struct WCValOrderedVector;
template <typename T>
struct WCPtrSortedVector;

// Numbers, pointers and plain structs: a new dictionary's last value stays
// as the memory was.
template <typename V>
struct DictionaryValue {
    static constexpr bool kTrivialDestructor = true;
    static void Construct(V*) {}
    static void CopyIntoNode(V* to, const V& from, const void* /*node*/) {
        static_assert(std::is_trivially_copyable_v<V>);  // `to` isn't built yet
        *to = from;
    }
};

// The classes.
template <typename V>
struct ClassValue {
    static constexpr bool kTrivialDestructor = false;
    // The dictionary's last value, before the first lookup.
    static void Construct(V* value);
    // A new node's value (`node`: its block, whose address the original's
    // inlined string copies have as their allocator byte).
    static void CopyIntoNode(V* to, const V& from, const void* node);
    static void Destroy(V* value);
};

template <>
struct DictionaryValue<msvc6::String> : ClassValue<msvc6::String> {};
template <>
struct DictionaryValue<game::framework::CLMMessageBlock> : ClassValue<game::framework::CLMMessageBlock> {};
template <>
struct DictionaryValue<game::framework::CSoundEffectBuffer> : ClassValue<game::framework::CSoundEffectBuffer> {};
template <>
struct DictionaryValue<WCValOrderedVector<msvc6::String>> : ClassValue<WCValOrderedVector<msvc6::String>> {};
template <>
struct DictionaryValue<WCPtrSortedVector<game::net::CExecuteType>>
    : ClassValue<WCPtrSortedVector<game::net::CExecuteType>> {};

}  // namespace s3re::watcom
