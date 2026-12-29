// The Watcom skip list's member functions (WCSkipNonTempBase, the base of
// every WCSkipListDict in S3.EXE: the map file's chunk dictionaries, the
// lobby protocol's message blocks, the CD audio windows). Names follow the
// Watcom container library; all thiscall.
//
// The object (0x78 bytes; constructor 0x60b9f0 in skiplist_base.cpp):
//   +0x00 vtable: slot 1 equivalent(node, key), slot 2 less_than(node,
//         key), slot 3 new_node(key, level), slot 4 delete_node(node,
//         level), slot 5 insert(node) (the dictionaries' insert)
//   +0x04 copied by base_assign
//   +0x08 the header's next pointers (20 levels, inline)
//   +0x58 duplicates allowed (base_insert)
//   +0x5c / +0x60 the node allocator / deallocator (0: operator new /
//         delete); clear destroys level by level only with a deallocator
//   +0x64 the maximum number of levels (1..20)
//   +0x68 the level probability mask (1 or 3)
//   +0x6c the list's top level (signed)
//   +0x70 the header (points to +0x08)
//   +0x74 the element count
// A node pointer points to the node's next pointers (next[level]); the
// key/value lies before it (the dictionaries' callbacks know where).
//
// WCSkipNonTempBase::base_find (0x0060bab0): (key) ret 4: the descent from
//   the top level: at each level advance while the next node is less than
//   the key, then go down; the node finally looked at is returned when it
//   is equivalent to the key, else 0. (An empty level range, top < 0,
//   tests the key pointer itself as the node.)
// base_find_with_update (0x0060bb10): (key, node** update) ret 8: the same,
//   storing the node each level was left from in update[level].
// base_init (0x0060bb80): (probability, levels) ret 8: levels clamped to
//   1..20 (+0x64), probability 1 or 3 (else 3; +0x68), header = +8 and its
//   `levels` pointers 0. EAX = levels.
// base_insert (0x0060bbe0): (key) ret 4: find_with_update; a key that is
//   there already without +0x58: NoOp 0x59f200, 0. The new node's level is
//   base_random_level's, at most one above the top (which then rises, its
//   update entry the header); new_node (slot 3) of 0: NoOp, 0. The node is
//   linked in on its levels, count + 1; EAX = the node.
// base_random_level (0x0060bca0): () counts the 2-bit steps of the cached
//   CRT rand() bits (g_skipListRandomBits 0x7e8e24) that are 0 under the
//   probability mask, until one is not; each step shifts the bits right 2
//   and counts g_skipListRandomBitsLeft (0x7a4030) down, refilling 7 pairs
//   from rand() (0x61f802) at 0. EAX = that count, at most levels - 1
//   (unsigned).
// base_remove_with_update (0x0060bd00): (key, int* level) ret 8: the node
//   found by find_with_update (0: EAX = 0, nothing else) is unlinked from
//   level 0 upwards while update[level]'s next is the node; *level = the
//   last level unlinked; the top level drops while the header's pointer
//   there is 0 (down to 0); count - 1. EAX = the node.
// base_remove (0x0060be20): (key) ret 4: base_remove_with_update with the
//   level in the argument's stack slot; a node is destroyed through slot 4
//   (node, level) and EAX = 1, else 0.
// clear (0x0060bd80): () with a deallocator and a top level above 0, each
//   level below the top is walked and each node whose predecessor (the last
//   node skipped there) does not link it on the next level up is destroyed
//   (slot 4, node, level); then every node on the remaining level (the top,
//   or 0 without that walk) is destroyed. Then the header is reset (its
//   +0x64 pointers 0), the top level and the count 0.
// base_assign (0x0060ba60): (other) ret 4: copies +0x5c, +0x60, +0x64,
//   +0x68 and +4 from other, then inserts other's level-0 nodes through
//   slot 5 until one is refused. EAX: other when it has no nodes, else the
//   last slot 5 result (no caller reads it).

#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"
#include "watcom/same_container.h"
#include "watcom/skip_list.h"
#include "watcom/error_hook.h"
#include "watcom/value_skip_list.h"
#include "msvc6/leftover_register.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <memory>
#include <vector>

namespace s3re::msvc6 {
// Our replacement called here (S3RE_CALL, game/call.h; msvc6/crt_random.cpp).
std::uint32_t __cdecl Crt_rand();
}  // namespace s3re::msvc6

namespace s3re::watcom {

namespace {

using game::g_skipListRandomBits;
using game::g_skipListRandomBitsLeft;

using SkipList = SkipNonTempBase;

constexpr std::uint32_t kMaxLevels = 20;
constexpr std::uint32_t kProbabilityQuarter = 3;  // a level up with probability 1/4
constexpr std::uint32_t kProbabilityHalf = 1;
constexpr std::int32_t kRandomBitPairs = 7;       // pairs of bits used from one rand() value
constexpr std::uintptr_t kCrtRand = 0x0061f802;

// A list as the library's class, for its virtual functions. A pair is the key
// and, for an insertion, the value behind it; only the dictionaries know its
// type.
WCSkipNonTempBase& VirtualOf(SkipList* list) {
    return *SameContainer<WCSkipNonTempBase>(list);
}

void CallNoOp(SkipList* list) {
    watcom::ErrorHook(list);
}

}  // namespace

SkipLinks* __fastcall WCSkipNonTempBase_BaseFind(SkipNonTempBase* self, void* edx, const void* key);
SkipLinks* __fastcall WCSkipNonTempBase_BaseFindWithUpdate(SkipNonTempBase* self, void* edx, const void* key,
                                                              SkipLinks** update);
std::uint32_t __fastcall WCSkipNonTempBase_BaseInit(SkipNonTempBase* self, void* edx, std::uint32_t probability,
                                                    std::uint32_t levels);
SkipLinks* __fastcall WCSkipNonTempBase_BaseInsert(SkipNonTempBase* self, void* edx, const void* key);
std::uint32_t __fastcall WCSkipNonTempBase_BaseRandomLevel(SkipNonTempBase* self, void* edx);
SkipLinks* __fastcall WCSkipNonTempBase_BaseRemoveWithUpdate(SkipNonTempBase* self, void* edx, const void* key,
                                                                std::int32_t* level);
std::uint32_t __fastcall WCSkipNonTempBase_BaseRemove(SkipNonTempBase* self, void* edx, const void* key);
std::uint32_t __fastcall WCSkipNonTempBase_Clear(SkipNonTempBase* self, void* edx);
std::uint32_t __fastcall WCSkipNonTempBase_BaseAssign(SkipNonTempBase* self, void* edx, const SkipNonTempBase* other);

S3RE_HOOK(0x0060bab0, WCSkipNonTempBase_BaseFind, decltype(&WCSkipNonTempBase_BaseFind), Original_WCSkipNonTempBase_BaseFind,
          WCSkipNonTempBase_BaseFind);
S3RE_HOOK(0x0060bb10, WCSkipNonTempBase_BaseFindWithUpdate, decltype(&WCSkipNonTempBase_BaseFindWithUpdate),
          Original_WCSkipNonTempBase_BaseFindWithUpdate, WCSkipNonTempBase_BaseFindWithUpdate);
S3RE_HOOK(0x0060bb80, WCSkipNonTempBase_BaseInit, decltype(&WCSkipNonTempBase_BaseInit), Original_WCSkipNonTempBase_BaseInit,
          WCSkipNonTempBase_BaseInit);
S3RE_HOOK(0x0060bbe0, WCSkipNonTempBase_BaseInsert, decltype(&WCSkipNonTempBase_BaseInsert), Original_WCSkipNonTempBase_BaseInsert,
          WCSkipNonTempBase_BaseInsert);
S3RE_HOOK(0x0060bca0, WCSkipNonTempBase_BaseRandomLevel, decltype(&WCSkipNonTempBase_BaseRandomLevel), Original_WCSkipNonTempBase_BaseRandomLevel,
          WCSkipNonTempBase_BaseRandomLevel);
S3RE_HOOK(0x0060bd00, WCSkipNonTempBase_BaseRemoveWithUpdate, decltype(&WCSkipNonTempBase_BaseRemoveWithUpdate),
          Original_WCSkipNonTempBase_BaseRemoveWithUpdate, WCSkipNonTempBase_BaseRemoveWithUpdate);
S3RE_HOOK(0x0060be20, WCSkipNonTempBase_BaseRemove, decltype(&WCSkipNonTempBase_BaseRemove), Original_WCSkipNonTempBase_BaseRemove,
          WCSkipNonTempBase_BaseRemove);
S3RE_HOOK(0x0060bd80, WCSkipNonTempBase_Clear, decltype(&WCSkipNonTempBase_Clear), Original_WCSkipNonTempBase_Clear,
          WCSkipNonTempBase_Clear);
S3RE_HOOK(0x0060ba60, WCSkipNonTempBase_BaseAssign, decltype(&WCSkipNonTempBase_BaseAssign), Original_WCSkipNonTempBase_BaseAssign,
          WCSkipNonTempBase_BaseAssign);

namespace {

// The descent of base_find and base_find_with_update; `update` may be null.
SkipLinks* Descend(SkipList* list, const void* key, SkipLinks** update) {
    std::int32_t level = list->level;
    SkipLinks* previous = list->header;
    // The original's register still holds the key when no level is walked, so
    // the key itself is then tested as a node (deliberate).
    SkipLinks* candidate = static_cast<SkipLinks*>(const_cast<void*>(key));
    while (level >= 0) {
        candidate = previous->next[level];
        if (candidate != nullptr && VirtualOf(list).LessThan(candidate, key) != 0) {
            previous = candidate;
            continue;
        }
        if (update != nullptr) {
            update[level] = previous;
        }
        --level;
    }
    if (candidate != nullptr && VirtualOf(list).Equivalent(candidate, key) != 0) {
        return candidate;
    }
    return nullptr;
}

// Empties the header's links; the loop's counter, which the callers return.
std::uint32_t ResetHeader(SkipList* list) {
    list->header = &list->headerNode;
    std::uint32_t i = 0;
    while (i < list->maxLevels) {
        list->header->next[i] = nullptr;
        ++i;
    }
    return i;
}

}  // namespace

// Purpose: Looks a key up in a skip list (the node, or 0).
SkipLinks* __fastcall WCSkipNonTempBase_BaseFind(SkipNonTempBase* self, void* /*edx*/, const void* key) {
    return Descend(self, key, nullptr);
}

// Purpose: Looks a key up in a skip list and records the predecessor on
// every level (for an insertion or removal).
SkipLinks* __fastcall WCSkipNonTempBase_BaseFindWithUpdate(SkipNonTempBase* self, void* /*edx*/, const void* key,
                                                              SkipLinks** update) {
    return Descend(self, key, update);
}

// Purpose: Sets a new skip list's level limit and probability and empties
// its header.
std::uint32_t __fastcall WCSkipNonTempBase_BaseInit(SkipNonTempBase* self, void* /*edx*/, std::uint32_t probability,
                                                    std::uint32_t levels) {
    SkipList* const list = self;
    if (levels > kMaxLevels) {
        levels = kMaxLevels;
    } else if (levels < 1) {
        levels = 1;
    }
    list->maxLevels = levels;
    if (probability != kProbabilityQuarter && probability != kProbabilityHalf) {
        probability = kProbabilityQuarter;
    }
    list->probability = probability;
    return ResetHeader(list);
}

// Purpose: Adds an element to a skip list (the new node, or 0 for a
// refused duplicate or a failed allocation).
SkipLinks* __fastcall WCSkipNonTempBase_BaseInsert(SkipNonTempBase* self, void* /*edx*/, const void* key) {
    SkipList* const list = self;
    SkipLinks* update[kMaxLevels];
    SkipLinks* const found = list->BaseFindWithUpdate(key, update);
    if (list->allowDuplicates == 0 && found != nullptr) {
        CallNoOp(list);
        return nullptr;
    }
    auto nodeLevel = static_cast<std::int32_t>(list->BaseRandomLevel());
    if (nodeLevel > list->level) {
        nodeLevel = list->level + 1;
        list->level = nodeLevel;
        update[nodeLevel] = list->header;
    }
    SkipLinks* const node = VirtualOf(list).NewNode(key, nodeLevel);
    if (node == nullptr) {
        CallNoOp(list);
        return nullptr;
    }
    for (std::int32_t level = nodeLevel; level >= 0; --level) {
        SkipLinks* const previous = update[level];
        node->next[level] = previous->next[level];
        previous->next[level] = node;
    }
    list->count += 1;
    return node;
}

// Purpose: Draws the level of a new skip-list node from the cached CRT
// random bits (not the simulation's RNG).
std::uint32_t __fastcall WCSkipNonTempBase_BaseRandomLevel(SkipNonTempBase* self, void* /*edx*/) {
    const SkipList* const list = self;
    // The original keeps the bits in a register and stores both globals
    // every step; nothing else reads them meanwhile (rand() doesn't), so
    // they are stored once at the end here.
    std::uint32_t level = 0;
    std::uint32_t bits = g_skipListRandomBits;
    std::int32_t left = g_skipListRandomBitsLeft;
    for (;;) {
        if (bits == 0) {
            // Every step until the refill is 0 and counts a level: done at
            // once (with a counter at 0 or below, the original wraps it
            // through 2^32 steps).
            const std::uint64_t steps = left == 0 ? (std::uint64_t{1} << 32) : static_cast<std::uint32_t>(left);
            level += static_cast<std::uint32_t>(steps);
            bits = S3RE_CALL(kCrtRand, msvc6::Crt_rand)();
            left = kRandomBitPairs;
            continue;
        }
        const std::uint32_t step = bits & list->probability;
        if (step == 0) {
            ++level;
        }
        bits >>= 2;
        left -= 1;
        if (left == 0) {
            bits = S3RE_CALL(kCrtRand, msvc6::Crt_rand)();
            left = kRandomBitPairs;
        }
        if (step != 0) {
            break;
        }
    }
    g_skipListRandomBits = bits;
    g_skipListRandomBitsLeft = left;
    const std::uint32_t highest = list->maxLevels - 1;
    return level > highest ? highest : level;
}

// Purpose: Unlinks the node of a key from a skip list (returns it, or 0
// when the key is not there; the node is not destroyed).
SkipLinks* __fastcall WCSkipNonTempBase_BaseRemoveWithUpdate(SkipNonTempBase* self, void* /*edx*/, const void* key,
                                                                std::int32_t* levelOut) {
    SkipList* const list = self;
    SkipLinks* update[kMaxLevels];
    SkipLinks* const node = list->BaseFindWithUpdate(key, update);
    if (node == nullptr) {
        return nullptr;
    }
    std::int32_t top = list->level;
    std::int32_t level = 0;
    if (top >= 0) {
        while (true) {
            SkipLinks* const previous = update[level];
            if (previous->next[level] != node) {
                break;
            }
            previous->next[level] = node->next[level];
            ++level;
            if (level > top) {
                break;
            }
        }
    }
    *levelOut = level - 1;
    while (top > 0 && list->header->next[top] == nullptr) {
        --top;
    }
    list->level = top;
    list->count -= 1;
    return node;
}

// Purpose: Removes a key's node from a skip list and destroys it (1 if it
// was there).
std::uint32_t __fastcall WCSkipNonTempBase_BaseRemove(SkipNonTempBase* self, void* /*edx*/, const void* key) {
    SkipList* const list = self;
    // (The original passes its own argument's stack slot; the level is
    // written whenever a node is returned.)
    std::int32_t level = 0;
    SkipLinks* const node = list->BaseRemoveWithUpdate(key, &level);
    if (node == nullptr) {
        return 0;
    }
    VirtualOf(list).DestroyNode(node, static_cast<std::uint32_t>(level));
    return 1;
}

// Purpose: Destroys every node of a skip list and empties it.
std::uint32_t __fastcall WCSkipNonTempBase_Clear(SkipNonTempBase* self, void* /*edx*/) {
    SkipList* const list = self;
    std::int32_t level = 0;
    if (list->deallocate != nullptr && list->level > 0) {
        // Destroy, level by level below the top, the nodes that the last
        // node skipped there does not link on the next level up.
        do {
            SkipLinks* previous = list->header;
            SkipLinks* current = previous->next[level];
            while (current != nullptr) {
                SkipLinks* const node = current;
                current = node->next[level];
                if (previous->next[level + 1] == node) {
                    previous = node;
                } else {
                    VirtualOf(list).DestroyNode(node, static_cast<std::uint32_t>(level));
                }
            }
            ++level;
        } while (level < list->level);
    }
    if (level <= list->level) {
        SkipLinks* current = list->header->next[level];
        while (current != nullptr) {
            SkipLinks* const next = current->next[level];
            VirtualOf(list).DestroyNode(current, static_cast<std::uint32_t>(level));
            current = next;
        }
    }
    const std::uint32_t reset = ResetHeader(list);
    list->level = 0;
    list->count = 0;
    return reset;  // EAX: the reset loop's counter (no caller reads it)
}

// Purpose: Copies another skip list's settings and inserts its elements
// (assignment).
std::uint32_t __fastcall WCSkipNonTempBase_BaseAssign(SkipNonTempBase* self, void* /*edx*/, const SkipNonTempBase* other) {
    SkipList* const list = self;
    list->allocate = other->allocate;
    list->deallocate = other->deallocate;
    list->maxLevels = other->maxLevels;
    list->probability = other->probability;
    list->unk04 = other->unk04;
    auto result = msvc6::PointerLeftover(other);
    for (const SkipLinks* node = other->header->next[0]; node != nullptr; node = node->next[0]) {
        result = VirtualOf(list).Insert(node);
        if (result == 0) {
            break;
        }
    }
    return result;
}

}  // namespace s3re::watcom
