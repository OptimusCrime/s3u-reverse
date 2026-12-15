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
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <memory>
#include <vector>

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h; ai/ai_constant_slots.cpp, naked).
void NoOp();
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacement called here (S3RE_CALL, game/call.h; msvc6/crt_random.cpp).
std::uint32_t __cdecl Crt_rand();
}  // namespace s3re::msvc6

namespace s3re::watcom {

namespace {

using game::g_skipListRandomBits;
using game::g_skipListRandomBitsLeft;

#pragma pack(push, 1)
struct SkipList {
    std::uint32_t vtable;         // +0x00
    std::uint32_t unk04;          // +0x04 copied by base_assign
    std::uint32_t headerNext[20];  // +0x08 the header's next pointers
    std::uint32_t allowDuplicates;  // +0x58
    std::uint32_t allocate;       // +0x5c
    std::uint32_t deallocate;     // +0x60
    std::uint32_t maxLevels;      // +0x64
    std::uint32_t probability;    // +0x68 the level probability mask
    std::int32_t level;           // +0x6c the top level
    std::uint32_t* header;        // +0x70 (points to headerNext)
    std::int32_t count;           // +0x74
};
#pragma pack(pop)
static_assert(offsetof(SkipList, allowDuplicates) == 0x58);
static_assert(offsetof(SkipList, header) == 0x70);
static_assert(sizeof(SkipList) == 0x78);

constexpr std::uint32_t kMaxLevels = 20;
constexpr std::uint32_t kProbabilityQuarter = 3;  // a level up with probability 1/4
constexpr std::uint32_t kProbabilityHalf = 1;
constexpr std::int32_t kRandomBitPairs = 7;       // pairs of bits used from one rand() value
constexpr std::uintptr_t kNoOp = 0x0059f200;
constexpr std::uintptr_t kCrtRand = 0x0061f802;

// The vtable slots.
constexpr int kSlotEquivalent = 1;
constexpr int kSlotLessThan = 2;
constexpr int kSlotNewNode = 3;
constexpr int kSlotDeleteNode = 4;
constexpr int kSlotInsert = 5;

using Node = std::uint32_t*;  // a node's next pointers

using Slot1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Slot2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);

std::uint32_t VirtualSlot(SkipList* list, int slot) {
    return reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(list->vtable))[slot];
}

std::uint32_t CallSlot(SkipList* list, int slot, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Slot2Fn>(static_cast<std::uintptr_t>(VirtualSlot(list, slot)))(list, nullptr, a, b);
}

std::uint32_t CallSlot(SkipList* list, int slot, std::uint32_t a) {
    return reinterpret_cast<Slot1Fn>(static_cast<std::uintptr_t>(VirtualSlot(list, slot)))(list, nullptr, a);
}

std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

Node AsNode(std::uint32_t value) {
    return reinterpret_cast<Node>(static_cast<std::uintptr_t>(value));
}

void CallNoOp(SkipList* list) {
    S3RE_CALL_AS(kNoOp, game::NoOp, void(__fastcall*)(void*, void*))(list, nullptr);
}

}  // namespace

using SkipFindFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t key);
using SkipFindUpdateFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t key, std::uint32_t* update);
using SkipRemoveUpdateFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t key, std::int32_t* level);
using SkipInitFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t probability, std::uint32_t levels);
using SkipNoArgFn = std::uint32_t(__fastcall*)(void* self, void* edx);

std::uint32_t __fastcall WCSkipNonTempBase_BaseFind(void* self, void* edx, std::uint32_t key);
std::uint32_t __fastcall WCSkipNonTempBase_BaseFindWithUpdate(void* self, void* edx, std::uint32_t key,
                                                              std::uint32_t* update);
std::uint32_t __fastcall WCSkipNonTempBase_BaseInit(void* self, void* edx, std::uint32_t probability,
                                                    std::uint32_t levels);
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void* edx, std::uint32_t key);
std::uint32_t __fastcall WCSkipNonTempBase_BaseRandomLevel(void* self, void* edx);
std::uint32_t __fastcall WCSkipNonTempBase_BaseRemoveWithUpdate(void* self, void* edx, std::uint32_t key,
                                                                std::int32_t* level);
std::uint32_t __fastcall WCSkipNonTempBase_BaseRemove(void* self, void* edx, std::uint32_t key);
std::uint32_t __fastcall WCSkipNonTempBase_Clear(void* self, void* edx);
std::uint32_t __fastcall WCSkipNonTempBase_BaseAssign(void* self, void* edx, std::uint32_t other);

S3RE_HOOK(0x0060bab0, WCSkipNonTempBase_BaseFind, SkipFindFn, Original_WCSkipNonTempBase_BaseFind,
          WCSkipNonTempBase_BaseFind);
S3RE_HOOK(0x0060bb10, WCSkipNonTempBase_BaseFindWithUpdate, SkipFindUpdateFn,
          Original_WCSkipNonTempBase_BaseFindWithUpdate, WCSkipNonTempBase_BaseFindWithUpdate);
S3RE_HOOK(0x0060bb80, WCSkipNonTempBase_BaseInit, SkipInitFn, Original_WCSkipNonTempBase_BaseInit,
          WCSkipNonTempBase_BaseInit);
S3RE_HOOK(0x0060bbe0, WCSkipNonTempBase_BaseInsert, SkipFindFn, Original_WCSkipNonTempBase_BaseInsert,
          WCSkipNonTempBase_BaseInsert);
S3RE_HOOK(0x0060bca0, WCSkipNonTempBase_BaseRandomLevel, SkipNoArgFn, Original_WCSkipNonTempBase_BaseRandomLevel,
          WCSkipNonTempBase_BaseRandomLevel);
S3RE_HOOK(0x0060bd00, WCSkipNonTempBase_BaseRemoveWithUpdate, SkipRemoveUpdateFn,
          Original_WCSkipNonTempBase_BaseRemoveWithUpdate, WCSkipNonTempBase_BaseRemoveWithUpdate);
S3RE_HOOK(0x0060be20, WCSkipNonTempBase_BaseRemove, SkipFindFn, Original_WCSkipNonTempBase_BaseRemove,
          WCSkipNonTempBase_BaseRemove);
S3RE_HOOK(0x0060bd80, WCSkipNonTempBase_Clear, SkipNoArgFn, Original_WCSkipNonTempBase_Clear,
          WCSkipNonTempBase_Clear);
S3RE_HOOK(0x0060ba60, WCSkipNonTempBase_BaseAssign, SkipFindFn, Original_WCSkipNonTempBase_BaseAssign,
          WCSkipNonTempBase_BaseAssign);

namespace {

// The descent of base_find and base_find_with_update; `update` may be null.
std::uint32_t Descend(SkipList* list, std::uint32_t key, std::uint32_t* update) {
    std::int32_t level = list->level;
    Node previous = list->header;
    std::uint32_t candidate = key;  // the original's register when no level is walked
    while (level >= 0) {
        candidate = previous[level];
        if (candidate != 0 && CallSlot(list, kSlotLessThan, candidate, key) != 0) {
            previous = AsNode(candidate);
            continue;
        }
        if (update != nullptr) {
            update[level] = Address(previous);
        }
        --level;
    }
    if (candidate != 0 && CallSlot(list, kSlotEquivalent, candidate, key) != 0) {
        return candidate;
    }
    return 0;
}

}  // namespace

// Purpose: Looks a key up in a skip list (the node, or 0).
std::uint32_t __fastcall WCSkipNonTempBase_BaseFind(void* self, void* /*edx*/, std::uint32_t key) {
    return Descend(static_cast<SkipList*>(self), key, nullptr);
}

// Purpose: Looks a key up in a skip list and records the predecessor on
// every level (for an insertion or removal).
std::uint32_t __fastcall WCSkipNonTempBase_BaseFindWithUpdate(void* self, void* /*edx*/, std::uint32_t key,
                                                              std::uint32_t* update) {
    return Descend(static_cast<SkipList*>(self), key, update);
}

// Purpose: Sets a new skip list's level limit and probability and empties
// its header.
std::uint32_t __fastcall WCSkipNonTempBase_BaseInit(void* self, void* /*edx*/, std::uint32_t probability,
                                                    std::uint32_t levels) {
    SkipList* const list = static_cast<SkipList*>(self);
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
    list->header = list->headerNext;
    std::uint32_t i = 0;
    while (i < list->maxLevels) {
        list->header[i] = 0;
        ++i;
    }
    return i;
}

// Purpose: Adds an element to a skip list (the new node, or 0 for a
// refused duplicate or a failed allocation).
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void* /*edx*/, std::uint32_t key) {
    SkipList* const list = static_cast<SkipList*>(self);
    std::uint32_t update[kMaxLevels];
    const std::uint32_t found = S3RE_CALL(0x0060bb10, WCSkipNonTempBase_BaseFindWithUpdate)(list, nullptr, key, update);
    if (list->allowDuplicates == 0 && found != 0) {
        CallNoOp(list);
        return 0;
    }
    auto nodeLevel = static_cast<std::int32_t>(S3RE_CALL(0x0060bca0, WCSkipNonTempBase_BaseRandomLevel)(list, nullptr));
    if (nodeLevel > list->level) {
        nodeLevel = list->level + 1;
        list->level = nodeLevel;
        update[nodeLevel] = Address(list->header);
    }
    const std::uint32_t created = CallSlot(list, kSlotNewNode, key, static_cast<std::uint32_t>(nodeLevel));
    if (created == 0) {
        CallNoOp(list);
        return 0;
    }
    const Node node = AsNode(created);
    for (std::int32_t level = nodeLevel; level >= 0; --level) {
        const Node previous = AsNode(update[level]);
        node[level] = previous[level];
        previous[level] = created;
    }
    list->count += 1;
    return created;
}

// Purpose: Draws the level of a new skip-list node from the cached CRT
// random bits (not the simulation's RNG).
std::uint32_t __fastcall WCSkipNonTempBase_BaseRandomLevel(void* self, void* /*edx*/) {
    const SkipList* const list = static_cast<const SkipList*>(self);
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
std::uint32_t __fastcall WCSkipNonTempBase_BaseRemoveWithUpdate(void* self, void* /*edx*/, std::uint32_t key,
                                                                std::int32_t* levelOut) {
    SkipList* const list = static_cast<SkipList*>(self);
    std::uint32_t update[kMaxLevels];
    const std::uint32_t found = S3RE_CALL(0x0060bb10, WCSkipNonTempBase_BaseFindWithUpdate)(list, nullptr, key, update);
    if (found == 0) {
        return 0;
    }
    const Node node = AsNode(found);
    std::int32_t top = list->level;
    std::int32_t level = 0;
    if (top >= 0) {
        while (true) {
            const Node previous = AsNode(update[level]);
            if (previous[level] != found) {
                break;
            }
            previous[level] = node[level];
            ++level;
            if (level > top) {
                break;
            }
        }
    }
    *levelOut = level - 1;
    while (top > 0 && list->header[top] == 0) {
        --top;
    }
    list->level = top;
    list->count -= 1;
    return found;
}

// Purpose: Removes a key's node from a skip list and destroys it (1 if it
// was there).
std::uint32_t __fastcall WCSkipNonTempBase_BaseRemove(void* self, void* /*edx*/, std::uint32_t key) {
    SkipList* const list = static_cast<SkipList*>(self);
    // The original stores the level in its own argument's stack slot.
    std::int32_t level = static_cast<std::int32_t>(key);
    const std::uint32_t node =
        S3RE_CALL(0x0060bd00, WCSkipNonTempBase_BaseRemoveWithUpdate)(list, nullptr, key, &level);
    if (node == 0) {
        return 0;
    }
    CallSlot(list, kSlotDeleteNode, node, static_cast<std::uint32_t>(level));
    return 1;
}

// Purpose: Destroys every node of a skip list and empties it.
std::uint32_t __fastcall WCSkipNonTempBase_Clear(void* self, void* /*edx*/) {
    SkipList* const list = static_cast<SkipList*>(self);
    std::int32_t level = 0;
    if (list->deallocate != 0 && list->level > 0) {
        // Destroy, level by level below the top, the nodes that the last
        // node skipped there does not link on the next level up.
        do {
            Node previous = list->header;
            std::uint32_t current = previous[level];
            while (current != 0) {
                const Node node = AsNode(current);
                if (previous[level + 1] == current) {
                    previous = node;
                    current = node[level];
                } else {
                    current = node[level];
                    CallSlot(list, kSlotDeleteNode, Address(node), static_cast<std::uint32_t>(level));
                }
            }
            ++level;
        } while (level < list->level);
    }
    if (level <= list->level) {
        std::uint32_t current = list->header[level];
        while (current != 0) {
            const std::uint32_t next = AsNode(current)[level];
            CallSlot(list, kSlotDeleteNode, current, static_cast<std::uint32_t>(level));
            current = next;
        }
    }
    list->header = list->headerNext;
    std::uint32_t i = 0;
    while (i < list->maxLevels) {
        list->header[i] = 0;
        ++i;
    }
    list->level = 0;
    list->count = 0;
    return i;  // EAX: the reset loop's counter (no caller reads it)
}

// Purpose: Copies another skip list's settings and inserts its elements
// (assignment).
std::uint32_t __fastcall WCSkipNonTempBase_BaseAssign(void* self, void* /*edx*/, std::uint32_t otherAddress) {
    SkipList* const list = static_cast<SkipList*>(self);
    const SkipList* const other = reinterpret_cast<const SkipList*>(static_cast<std::uintptr_t>(otherAddress));
    list->allocate = other->allocate;
    list->deallocate = other->deallocate;
    list->maxLevels = other->maxLevels;
    list->probability = other->probability;
    list->unk04 = other->unk04;
    std::uint32_t result = otherAddress;
    for (std::uint32_t node = other->header[0]; node != 0; node = AsNode(node)[0]) {
        result = CallSlot(list, kSlotInsert, node);
        if (result == 0) {
            break;
        }
    }
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Each case builds the same random skip list (and a second one for
// base_assign) in two buffers, runs one member through the original (its
// calls of the other members routed to their originals too) and through
// ours, and compares EAX, the buffers (pointers into them made relative),
// the callbacks' logs and the random-bit globals. The vtable's callbacks
// are test functions: keys are dwords before the node, new_node takes
// nodes from a pool in the buffer (failing on some calls), and
// delete_node / insert record their calls. The CRT rand() is a stub with
// a sequence fixed by the case.

namespace {

struct Ops {
    SkipFindFn find;
    SkipFindUpdateFn findWithUpdate;
    SkipInitFn init;
    SkipFindFn insert;
    SkipNoArgFn randomLevel;
    SkipRemoveUpdateFn removeWithUpdate;
    SkipFindFn remove;
    SkipNoArgFn clear;
    SkipFindFn assign;
};

Ops OriginalOps() {
    return {Original_WCSkipNonTempBase_BaseFind,         Original_WCSkipNonTempBase_BaseFindWithUpdate,
            Original_WCSkipNonTempBase_BaseInit,         Original_WCSkipNonTempBase_BaseInsert,
            Original_WCSkipNonTempBase_BaseRandomLevel,  Original_WCSkipNonTempBase_BaseRemoveWithUpdate,
            Original_WCSkipNonTempBase_BaseRemove,       Original_WCSkipNonTempBase_Clear,
            Original_WCSkipNonTempBase_BaseAssign};
}

Ops OurOps() {
    return {&WCSkipNonTempBase_BaseFind,        &WCSkipNonTempBase_BaseFindWithUpdate,
            &WCSkipNonTempBase_BaseInit,        &WCSkipNonTempBase_BaseInsert,
            &WCSkipNonTempBase_BaseRandomLevel, &WCSkipNonTempBase_BaseRemoveWithUpdate,
            &WCSkipNonTempBase_BaseRemove,      &WCSkipNonTempBase_Clear,
            &WCSkipNonTempBase_BaseAssign};
}

constexpr std::size_t kBuffer = 0x2000;
constexpr std::size_t kList = 0x000;
constexpr std::size_t kOtherList = 0x080;
constexpr std::size_t kUpdate = 0x100;   // 20 dwords
constexpr std::size_t kKey = 0x160;
constexpr std::size_t kLevelOut = 0x164;
constexpr std::size_t kVtable = 0x170;   // 6 slots
constexpr std::size_t kPoolUsed = 0x1f8;  // pool slots handed out
constexpr std::size_t kPool = 0x200;
constexpr std::size_t kSlotBytes = 0x60;  // key dword, then 20 next pointers + 3 spare
constexpr std::uint32_t kPoolSlots = (kBuffer - kPool) / kSlotBytes;

struct SideState {
    std::uint8_t* base = nullptr;
    std::uint32_t seed = 0;
    std::uint32_t randCalls = 0;
    std::vector<std::uint32_t> log;
};
SideState* g_side = nullptr;

std::uint32_t Relative(std::uint32_t value) {
    const std::uint32_t base = Address(g_side->base);
    return value >= base && value < base + kBuffer ? value - base : value;
}

std::uint32_t KeyOf(std::uint32_t node) {
    std::uint32_t key;
    std::memcpy(&key, AsNode(node) - 1, 4);
    return key;
}

std::uint32_t __fastcall TestEquivalent(void*, void*, std::uint32_t node, std::uint32_t key) {
    return KeyOf(node) == *AsNode(key) ? 1u : 0u;
}

std::uint32_t __fastcall TestLessThan(void*, void*, std::uint32_t node, std::uint32_t key) {
    return KeyOf(node) < *AsNode(key) ? 1u : 0u;
}

std::uint32_t __fastcall TestNewNode(void* self, void*, std::uint32_t key, std::uint32_t level) {
    g_side->log.push_back(0x3000 | Relative(Address(self)));
    g_side->log.push_back(level);
    std::uint32_t used;
    std::memcpy(&used, g_side->base + kPoolUsed, 4);
    if (used >= kPoolSlots || ((g_side->seed >> (used % 29)) & 7) == 0) {
        return 0;
    }
    std::memcpy(g_side->base + kPoolUsed, &(++used), 4);
    std::uint8_t* const slot = g_side->base + kPool + (used - 1) * kSlotBytes;
    std::memcpy(slot, AsNode(key), 4);
    std::memset(slot + 4, 0xcd, kSlotBytes - 4);
    return Address(slot + 4);
}

std::uint32_t __fastcall TestDeleteNode(void* self, void*, std::uint32_t node, std::uint32_t level) {
    g_side->log.push_back(0x4000 | Relative(Address(self)));
    g_side->log.push_back(Relative(node));
    g_side->log.push_back(level);
    return 0;
}

std::uint32_t __fastcall TestInsert(void* self, void*, std::uint32_t node) {
    g_side->log.push_back(0x5000 | Relative(Address(self)));
    g_side->log.push_back(Relative(node));
    const auto calls = static_cast<std::uint32_t>(g_side->log.size());
    return ((g_side->seed >> (calls % 31)) & 15) == 0 ? 0u : calls;
}

// A random skip list: sorted keys (some repeated), each with a level.
struct ListPlan {
    std::vector<std::uint32_t> keys;
    std::vector<std::int32_t> levels;
    std::int32_t top = 0;
    std::uint32_t maxLevels = 0;
    std::uint32_t fields[5] = {};  // +4, +0x58, +0x5c, +0x60, +0x68
};

ListPlan MakePlan(test::Context& ctx, std::uint32_t poolFirst, std::uint32_t poolCount) {
    ListPlan plan;
    plan.maxLevels = ctx.rng().Chance(1, 4) ? ctx.rng().Below(22) : ctx.rng().Below(5) + 1;
    const std::uint32_t levelCap = plan.maxLevels == 0 ? 1 : (plan.maxLevels > 20 ? 20 : plan.maxLevels);
    const std::uint32_t n = ctx.rng().Below(poolCount + 1);
    std::uint32_t key = ctx.rng().Below(4);
    for (std::uint32_t i = 0; i < n; ++i) {
        plan.keys.push_back(key);
        key += ctx.rng().Chance(1, 6) ? 0 : ctx.rng().Below(5) + 1;
        std::int32_t level = 0;
        while (static_cast<std::uint32_t>(level) + 1 < levelCap && ctx.rng().Chance(1, 3)) {
            ++level;
        }
        plan.levels.push_back(level);
        if (level > plan.top) {
            plan.top = level;
        }
    }
    (void)poolFirst;
    if (ctx.rng().Chance(1, 8)) {
        plan.top = static_cast<std::int32_t>(ctx.rng().Below(levelCap));  // a stale top level
    }
    if (ctx.rng().Chance(1, 30)) {
        plan.top = -1;
    }
    plan.fields[0] = ctx.rng().Next32() & 0xffff;
    plan.fields[1] = ctx.rng().Chance(1, 2) ? 0 : 1;
    plan.fields[2] = ctx.rng().Chance(1, 2) ? 0 : ctx.rng().Next32() & 0xffff;
    plan.fields[3] = ctx.rng().Chance(1, 2) ? 0 : ctx.rng().Next32() & 0xffff;
    // A mask of 0 would never end base_random_level.
    plan.fields[4] = ctx.rng().Chance(1, 4) ? ctx.rng().Below(7) + 1 : (ctx.rng().Chance(1, 2) ? 1 : 3);
    return plan;
}

// Builds the planned list at `listAt` with nodes from pool slots starting
// at `poolFirst`.
void Build(std::uint8_t* buffer, std::size_t listAt, const ListPlan& plan, std::uint32_t poolFirst) {
    SkipList* const list = reinterpret_cast<SkipList*>(buffer + listAt);
    list->vtable = Address(buffer + kVtable);
    list->unk04 = plan.fields[0];
    list->allowDuplicates = plan.fields[1];
    list->allocate = plan.fields[2];
    list->deallocate = plan.fields[3];
    list->maxLevels = plan.maxLevels;
    list->probability = plan.fields[4];
    list->level = plan.top;
    list->header = list->headerNext;
    list->count = static_cast<std::int32_t>(plan.keys.size());
    std::uint32_t* last[kMaxLevels];
    for (std::uint32_t l = 0; l < kMaxLevels; ++l) {
        list->headerNext[l] = 0;
        last[l] = &list->headerNext[l];
    }
    for (std::size_t i = 0; i < plan.keys.size(); ++i) {
        std::uint8_t* const slot = buffer + kPool + (poolFirst + i) * kSlotBytes;
        std::memcpy(slot, &plan.keys[i], 4);
        std::memset(slot + 4, 0xcd, kSlotBytes - 4);
        const Node node = reinterpret_cast<Node>(slot + 4);
        for (std::int32_t l = 0; l <= plan.levels[i]; ++l) {
            node[l] = 0;
            *last[l] = Address(node);
            last[l] = &node[l];
        }
    }
}

// Pointers into the buffer made relative (every aligned dword).
void Normalize(std::uint8_t* buffer) {
    for (std::size_t at = 0; at < kBuffer; at += 4) {
        std::uint32_t value;
        std::memcpy(&value, buffer + at, 4);
        if (value >= Address(buffer) && value < Address(buffer) + kBuffer) {
            value -= Address(buffer);
            std::memcpy(buffer + at, &value, 4);
        }
    }
}

constexpr std::uintptr_t kMemberAddresses[] = {0x0060bab0, 0x0060bb10, 0x0060bb80, 0x0060bbe0, 0x0060bca0,
                                               0x0060bd00, 0x0060be20, 0x0060bd80, 0x0060ba60};

void CompareSkipList(test::Context& ctx, const Ops& candidate, int cases) {
    const Ops original = OriginalOps();
    const void* const originalTargets[] = {
        reinterpret_cast<const void*>(original.find),          reinterpret_cast<const void*>(original.findWithUpdate),
        reinterpret_cast<const void*>(original.init),          reinterpret_cast<const void*>(original.insert),
        reinterpret_cast<const void*>(original.randomLevel),   reinterpret_cast<const void*>(original.removeWithUpdate),
        reinterpret_cast<const void*>(original.remove),        reinterpret_cast<const void*>(original.clear),
        reinterpret_cast<const void*>(original.assign)};
    const std::uint32_t savedBits = g_skipListRandomBits;
    const std::int32_t savedLeft = g_skipListRandomBitsLeft;
    std::vector<std::uint8_t> bufferA(kBuffer), bufferB(kBuffer);
    test::CalleeStubs stubs;
    stubs.Install<0, kCrtRand>([](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        const std::uint32_t n = ++g_side->randCalls;
        return (g_side->seed * (n * 2 + 1) * 2654435761u >> 9) & 0x7fff;
    });
    for (int i = 0; i < cases; ++i) {
        const int op = static_cast<int>(ctx.rng().Below(9));
        const ListPlan plan = MakePlan(ctx, 0, 40);
        const ListPlan otherPlan = MakePlan(ctx, 40, 20);
        const std::uint32_t seed = ctx.rng().Next32();
        const std::uint32_t bits = ctx.rng().Chance(1, 4) ? ctx.rng().Below(16) : ctx.rng().Next32();
        // Not 0: a counter at 0 makes the original spin 2^32 steps once the bits run out.
        const std::int32_t left = ctx.rng().Chance(1, 3) ? 1 : static_cast<std::int32_t>(ctx.rng().Below(7)) + 1;
        // The key looked up: one of the list's, or another.
        std::uint32_t key = ctx.rng().Below(200);
        if (!plan.keys.empty() && ctx.rng().Chance(2, 3)) {
            key = plan.keys[ctx.rng().Below(static_cast<std::uint32_t>(plan.keys.size()))];
        }
        const std::uint32_t initProbability = ctx.rng().Below(5);
        const std::uint32_t initLevels = ctx.rng().Chance(1, 4) ? ctx.rng().Next32() : ctx.rng().Below(25);
        const std::uint32_t usedStart = 60;

        std::uint32_t results[2] = {};
        std::uint32_t globals[2][2] = {};
        SideState sides[2];
        for (int side = 0; side < 2; ++side) {
            std::uint8_t* const buffer = side == 0 ? bufferA.data() : bufferB.data();
            std::memset(buffer, 0xab, kBuffer);
            Build(buffer, kList, plan, 0);
            Build(buffer, kOtherList, otherPlan, 40);
            const std::uint32_t vtable[6] = {0,
                                             Address(reinterpret_cast<const void*>(&TestEquivalent)),
                                             Address(reinterpret_cast<const void*>(&TestLessThan)),
                                             Address(reinterpret_cast<const void*>(&TestNewNode)),
                                             Address(reinterpret_cast<const void*>(&TestDeleteNode)),
                                             Address(reinterpret_cast<const void*>(&TestInsert))};
            std::memcpy(buffer + kVtable, vtable, sizeof(vtable));
            std::memcpy(buffer + kKey, &key, 4);
            std::memcpy(buffer + kPoolUsed, &usedStart, 4);
            sides[side].base = buffer;
            sides[side].seed = seed;
            g_side = &sides[side];
            g_skipListRandomBits = bits;
            g_skipListRandomBitsLeft = left;
            stubs.SetWorld(reinterpret_cast<game::CGameData*>(buffer));
            const Ops& ops = side == 0 ? original : candidate;
            // The original's calls of the other members reach their originals.
            std::vector<std::unique_ptr<test::ScopedJump>> jumps;
            if (side == 0) {
                for (std::size_t m = 0; m < std::size(kMemberAddresses); ++m) {
                    jumps.push_back(std::make_unique<test::ScopedJump>(kMemberAddresses[m], originalTargets[m]));
                }
            }
            void* const list = buffer + kList;
            const std::uint32_t keyAddress = Address(buffer + kKey);
            std::uint32_t r = 0;
            switch (op) {
                case 0: r = ops.find(list, nullptr, keyAddress); break;
                case 1:
                    r = ops.findWithUpdate(list, nullptr, keyAddress, reinterpret_cast<std::uint32_t*>(buffer + kUpdate));
                    break;
                case 2: r = ops.init(list, nullptr, initProbability, initLevels); break;
                case 3: r = ops.insert(list, nullptr, keyAddress); break;
                case 4: r = ops.randomLevel(list, nullptr); break;
                case 5:
                    r = ops.removeWithUpdate(list, nullptr, keyAddress, reinterpret_cast<std::int32_t*>(buffer + kLevelOut));
                    break;
                case 6: r = ops.remove(list, nullptr, keyAddress); break;
                case 7: r = ops.clear(list, nullptr); break;
                default: r = ops.assign(list, nullptr, Address(buffer + kOtherList)); break;
            }
            jumps.clear();
            results[side] = Relative(r);
            globals[side][0] = g_skipListRandomBits;
            globals[side][1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(g_skipListRandomBitsLeft));
            g_side = nullptr;
            Normalize(buffer);
        }
        stubs.Take();
        bool same = S3RE_EXPECT_EQ(results[0], results[1]);
        same &= S3RE_EXPECT_MEM_EQ(bufferA.data(), bufferB.data(), kBuffer);
        same &= S3RE_EXPECT(sides[0].log == sides[1].log);
        same &= S3RE_EXPECT_EQ(sides[0].randCalls, sides[1].randCalls);
        same &= S3RE_EXPECT_EQ(globals[0][0], globals[1][0]);
        same &= S3RE_EXPECT_EQ(globals[0][1], globals[1][1]);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d, %zu keys, key %u", i, op, plan.keys.size(), key);
            break;
        }
    }
    g_skipListRandomBits = savedBits;
    g_skipListRandomBitsLeft = savedLeft;
}

std::uint32_t __fastcall WrongRemoveWithUpdate(void* self, void* edx, std::uint32_t key, std::int32_t* level) {
    const std::int32_t count = static_cast<SkipList*>(self)->count;
    const std::uint32_t result = WCSkipNonTempBase_BaseRemoveWithUpdate(self, edx, key, level);
    static_cast<SkipList*>(self)->count = count - (result != 0 ? 1 : 0) - (count % 2 == 0 ? 1 : 0);  // wrong: even counts
    return result;
}

std::uint32_t __fastcall WrongRandomLevel(void* self, void* edx) {
    const std::uint32_t level = WCSkipNonTempBase_BaseRandomLevel(self, edx);
    return level == 1 ? 0 : level;  // wrong: never level 1
}

}  // namespace

S3RE_TEST(WatcomSkipListOps_MatchOriginal) {
    CompareSkipList(ctx, OurOps(), 6000);
}

S3RE_TEST(WatcomSkipListOps_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Ops wrong = OurOps();
        wrong.removeWithUpdate = &WrongRemoveWithUpdate;
        CompareSkipList(probe, wrong, 3000);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Ops wrong = OurOps();
        wrong.randomLevel = &WrongRandomLevel;
        CompareSkipList(probe, wrong, 3000);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
