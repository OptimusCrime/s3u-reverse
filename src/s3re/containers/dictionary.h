#pragma once

// The game's dictionaries: a std::map whose entries still cost the random numbers they did in the original.
//
// The original's library (Watcom's WCValSkipListDict) kept them in skip lists. An entry that was put in drew its level
// from the C runtime's rand(), which the rest of the thread uses too, so how often that happens can be seen from
// outside: once for every new entry, also for each one of a copy; never for a key that is there already.

#include <cstdint>
#include <map>
#include <utility>

namespace s3re::containers {

// Takes the random bits of one new entry (dictionary.cpp).
void DrawEntryLevel();

template <typename K, typename V>
class Dictionary {
    using Map = std::map<K, V>;

public:
    Dictionary() = default;
    Dictionary(const Dictionary& other) {
        for (const auto& [key, value] : other) {
            Insert(key, value);
        }
    }
    Dictionary& operator=(const Dictionary& other) = delete;
    ~Dictionary() { Clear(); }

    std::uint32_t size() const { return static_cast<std::uint32_t>(entries_.size()); }
    bool empty() const { return entries_.empty(); }

    // The entries as pairs, in the order of their keys.
    auto begin() { return entries_.begin(); }
    auto begin() const { return entries_.begin(); }
    auto end() { return entries_.end(); }
    auto end() const { return entries_.end(); }

    bool Contains(K key) const { return entries_.contains(key); }
    // The key's value, or null.
    V* Find(K key) {
        const auto entry = entries_.find(key);
        return entry != entries_.end() ? &entry->second : nullptr;
    }
    const V* Find(K key) const { return const_cast<Dictionary*>(this)->Find(key); }

    // False, and nothing changed: the key is there already.
    bool Insert(K key, const V& value) {
        if (Contains(key)) {
            return false;
        }
        DrawEntryLevel();
        entries_.emplace(key, value);
        return true;
    }
    bool Insert(K key, V&& value) {
        if (Contains(key)) {
            return false;
        }
        DrawEntryLevel();
        entries_.emplace(key, std::move(value));
        return true;
    }
    // The key's value; a new one (0, empty) if it isn't there.
    V& ValueOf(K key) {
        if (V* const value = Find(key); value != nullptr) {
            return *value;
        }
        DrawEntryLevel();
        return entries_[key];
    }
    // Whether it was there.
    bool Remove(K key) { return entries_.erase(key) != 0; }
    // In the order of the keys, which std::map doesn't promise.
    void Clear() {
        while (!entries_.empty()) {
            entries_.erase(entries_.begin());
        }
    }

private:
    Map entries_;
};

}  // namespace s3re::containers
