#pragma once

// Constructing and destroying Watcom's skip-list dictionaries and their
// iterators in place, where an object still holds them as the plain structs
// (watcom/skip_list.h); as watcom/vector_lifetime.h for the vectors.

#include "watcom/except.h"
#include "watcom/skip_list.h"
#include "watcom/value_skip_list.h"

#include <cstdint>
#include <new>

namespace s3re::watcom {

// raw-ok: the same bytes (static_assert in value_skip_list.h)
template <typename K, typename V>
WCValSkipListDict<K, V>* DictionaryOf(SkipNonTempBase* self) {
    return reinterpret_cast<WCValSkipListDict<K, V>*>(self);
}

template <typename K, typename V>
void ConstructDictionaryOf(SkipNonTempBase* self, std::uint32_t probability, std::uint32_t levels) {
    ::new (static_cast<void*>(self)) WCValSkipListDict<K, V>(probability, levels);
}
template <typename K, typename V>
void DestroyDictionaryOf(SkipNonTempBase* self) {
    DestroyInPlace(DictionaryOf<K, V>(self));
}

// An iterator before the dictionary's first entry (its destructors do
// nothing but store the bases' vtables).
template <typename K, typename V>
SkipListIterBase* ConstructIteratorOf(SkipListIterBase* self, SkipNonTempBase* dictionary) {
    return (::new (static_cast<void*>(self)) WCValSkipListDictIter<K, V>(*DictionaryOf<K, V>(dictionary)))->Plain();
}
// The same of its base class alone.
template <typename K, typename V>
SkipListIterBase* ConstructIteratorBaseOf(SkipListIterBase* self, SkipNonTempBase* dictionary) {
    return (::new (static_cast<void*>(self)) WCSkipListIterBase<K, V>(*DictionaryOf<K, V>(dictionary)))->Plain();
}
template <typename K, typename V>
WCValSkipListDictIter<K, V>* IteratorOf(SkipListIterBase* self) {
    return reinterpret_cast<WCValSkipListDictIter<K, V>*>(self);  // raw-ok: as DictionaryOf
}
template <typename K, typename V>
void DestroyIteratorOf(SkipListIterBase* self) {
    DestroyInPlace(IteratorOf<K, V>(self));
}

}  // namespace s3re::watcom
