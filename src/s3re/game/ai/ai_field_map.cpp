// AI::FieldMap: the second MSVC 6.0 std::_Tree instance of the AI, the
// map<u8 score, cell position, greater<u8>> of the farm, rice farm and
// vineyard work-area finders (ai_work_area_finders.cpp; the library code
// compiled into Rainer\CompMapWorkerAgent.cpp). Same layout as AI::SiteTree
// (SiteTree / SiteTreeNode / SiteValue, ai_layout.h), its own shared nil
// node g_aiFieldMapNil (0x7e80a8, refcount g_aiFieldMapNilRefs 0x7e80ac),
// and the keys in descending order (greater<u8>: a new key greater than a
// node's goes left).
//
// The bytes of _Erase, erase, erase(first, last), ++, -- and _Init are the
// same as AI::SiteTree's (ai_site_tree.cpp; compared instruction by
// instruction, only the addresses differ), and so is the code here; insert
// and _Insert differ only in the comparison. Every std::_Lockit of the
// original is taken at the same place (msvc6::GameLockit, the nested ones
// of the inlined _Min, _Max, _Lrotate and _Rrotate included), and the calls
// of the other tree functions go through their S3.EXE addresses.
//
//   0x0059cb70 _Init() thiscall: the nil node on first use (black), ++refs,
//              a new head (red, parent nil, left = right = itself), size 0.
//   0x0059c330 insert(SiteTreeInsertResult* out, const SiteValue* v)
//              thiscall, ret 8: descends (v->key > node key: left) under
//              the lock; with _Multi always _Insert 0x59cc20; else the
//              unique-key checks with --iterator 0x59cf40 (the "already
//              there" result built by AI::Pair5 0x59c5a0). Bytes 5..7 of
//              `out` are stack leftovers of the original's frame (ours 0).
//              EAX = out.
//   0x0059c470 erase(SiteTreeNode** out, first, last) thiscall, ret 0xc:
//              the whole tree at once (_Erase of the root inlined),
//              otherwise erase 0x59c5c0 one by one (++ 0x59d000).
//   0x0059c5c0 erase(SiteTreeNode** out, where) thiscall, ret 8: ++where,
//              unlink with rebalancing, delete, --size; *out = the next.
//   0x0059cae0 _Erase(node) thiscall, ret 4: frees a subtree.
//   0x0059cc20 _Insert(SiteTreeNode** out, x, y, const SiteValue* v)
//              thiscall, ret 0x10: a new red node below y (value copied by
//              AI::CopySixBytes 0x55a420), ++size, rebalancing.
//   0x0059cf20 _Buynode(parent, color) ret 8: operator new(0x18), +4 =
//              parent, +0x14 = color (nothing else); EAX = the node. Also
//              used for an AI::SiteTree head by FindFisheryWorkArea.
//   0x0059cf40 iterator::_Dec() thiscall (this = SiteTreeNode**).
//   0x0059d000 iterator::_Inc() thiscall.
//   0x0059b030 ~FieldMap() thiscall: erase(begin, end), delete the head,
//              head = size = 0, under the lock --refs (the nil node freed
//              at 0). Only reached by EH unwinding in the original.
//
// EAX of _Init, _Erase, ~FieldMap, _Inc and _Dec is a leftover (the lock's),
// not used by the callers.

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/lockit.h"
#include "test/difftest.h"

#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace s3re::game {

using namespace ai;
using msvc6::GameLockit;

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall AI_FieldMap_iterator_Inc(ai::SiteTreeNode** self, void*);  // below
void __fastcall AI_FieldMap_iterator_Dec(ai::SiteTreeNode** self, void*);  // below
std::uint32_t __fastcall AI_Pair5_Construct(void* self, void*, const std::uint32_t* a, const std::uint8_t* b);  // ai/ai_agents.cpp
void __fastcall AI_CopySixBytes(void* dst, const void* src);  // ai/ai_helpers.cpp

namespace {

constexpr std::uint32_t kNodeBytes = sizeof(SiteTreeNode);

// The other tree functions, called through their S3.EXE addresses.
constexpr std::uintptr_t kErase = 0x0059c5c0;
constexpr std::uintptr_t kEraseSubtree = 0x0059cae0;
constexpr std::uintptr_t kEraseRange = 0x0059c470;
constexpr std::uintptr_t kInsertBelow = 0x0059cc20;
constexpr std::uintptr_t kDecrement = 0x0059cf40;
constexpr std::uintptr_t kIncrement = 0x0059d000;
constexpr std::uintptr_t kMakeResult = 0x0059c5a0;    // AI::Pair5(const u32*, const u8*) thiscall
constexpr std::uintptr_t kCopySixBytes = 0x0055a420;  // AI::CopySixBytes (fastcall dst, src)

SiteTreeNode* Nil() { return g_aiFieldMapNil; }
SiteTreeNode*& Root(SiteTree* map) { return map->head->parent; }
SiteTreeNode*& Leftmost(SiteTree* map) { return map->head->left; }
SiteTreeNode*& Rightmost(SiteTree* map) { return map->head->right; }

SiteTreeNode* NewNode() { return static_cast<SiteTreeNode*>(msvc6::GameOperatorNew(kNodeBytes)); }

void Increment(SiteTreeNode** it) {
    S3RE_CALL(kIncrement, AI_FieldMap_iterator_Inc)(it, nullptr);
}

void Decrement(SiteTreeNode** it) {
    S3RE_CALL(kDecrement, AI_FieldMap_iterator_Dec)(it, nullptr);
}

// greater<u8>: the map's order.
bool Before(std::uint8_t a, std::uint8_t b) { return a > b; }

// _Min / _Max (inlined in the original, each under its own lock).
SiteTreeNode* Min(SiteTreeNode* node) {
    GameLockit lock;
    while (node->left != Nil()) {
        node = node->left;
    }
    return node;
}

SiteTreeNode* Max(SiteTreeNode* node) {
    GameLockit lock;
    while (node->right != Nil()) {
        node = node->right;
    }
    return node;
}

// _Lrotate / _Rrotate (inlined, each under its own lock).
void RotateLeft(SiteTree* map, SiteTreeNode* x) {
    GameLockit lock;
    SiteTreeNode* y = x->right;
    x->right = y->left;
    if (y->left != Nil()) {
        y->left->parent = x;
    }
    y->parent = x->parent;
    if (x == Root(map)) {
        Root(map) = y;
    } else if (x == x->parent->left) {
        x->parent->left = y;
    } else {
        x->parent->right = y;
    }
    y->left = x;
    x->parent = y;
}

void RotateRight(SiteTree* map, SiteTreeNode* x) {
    GameLockit lock;
    SiteTreeNode* y = x->left;
    x->left = y->right;
    if (y->right != Nil()) {
        y->right->parent = x;
    }
    y->parent = x->parent;
    if (x == Root(map)) {
        Root(map) = y;
    } else if (x == x->parent->right) {
        x->parent->right = y;
    } else {
        x->parent->left = y;
    }
    y->right = x;
    x->parent = y;
}

// 0x59c7ee..: the rebalancing after a black node was taken out; x is the
// node that took its place (possibly the nil node).
void FixAfterErase(SiteTree* map, SiteTreeNode* x) {
    while (x != Root(map) && x->color == kTreeBlack) {
        if (x == x->parent->left) {
            SiteTreeNode* w = x->parent->right;
            if (w->color == kTreeRed) {
                w->color = kTreeBlack;
                x->parent->color = kTreeRed;
                RotateLeft(map, x->parent);
                w = x->parent->right;
            }
            if (w->left->color == kTreeBlack && w->right->color == kTreeBlack) {
                w->color = kTreeRed;
                x = x->parent;
                continue;
            }
            if (w->right->color == kTreeBlack) {
                w->left->color = kTreeBlack;
                w->color = kTreeRed;
                RotateRight(map, w);
                w = x->parent->right;
            }
            w->color = x->parent->color;
            x->parent->color = kTreeBlack;
            w->right->color = kTreeBlack;
            RotateLeft(map, x->parent);
            break;
        }
        SiteTreeNode* w = x->parent->left;
        if (w->color == kTreeRed) {
            w->color = kTreeBlack;
            x->parent->color = kTreeRed;
            RotateRight(map, x->parent);
            w = x->parent->left;
        }
        if (w->right->color == kTreeBlack && w->left->color == kTreeBlack) {
            w->color = kTreeRed;
            x = x->parent;
            continue;
        }
        if (w->left->color == kTreeBlack) {
            w->right->color = kTreeBlack;
            w->color = kTreeRed;
            RotateLeft(map, w);
            w = x->parent->left;
        }
        w->color = x->parent->color;
        x->parent->color = kTreeBlack;
        w->left->color = kTreeBlack;
        RotateRight(map, x->parent);
        break;
    }
    x->color = kTreeBlack;
}

}  // namespace

using FieldMapVoidFn = void(__fastcall*)(SiteTree* self, void* edx);
using FieldMapInsertFn = SiteTreeInsertResult*(__fastcall*)(SiteTree* self, void* edx, SiteTreeInsertResult* out,
                                                            const SiteValue* value);
using FieldMapEraseRangeFn = SiteTreeNode**(__fastcall*)(SiteTree* self, void* edx, SiteTreeNode** out,
                                                         SiteTreeNode* first, SiteTreeNode* last);
using FieldMapEraseFn = SiteTreeNode**(__fastcall*)(SiteTree* self, void* edx, SiteTreeNode** out,
                                                    SiteTreeNode* where);
using FieldMapEraseSubtreeFn = void(__fastcall*)(SiteTree* self, void* edx, SiteTreeNode* node);
using FieldMapInsertBelowFn = SiteTreeNode**(__fastcall*)(SiteTree* self, void* edx, SiteTreeNode** out,
                                                          SiteTreeNode* x, SiteTreeNode* y, const SiteValue* value);
using FieldMapBuyNodeFn = SiteTreeNode*(__fastcall*)(void* self, void* edx, SiteTreeNode* parent,
                                                     std::uint32_t color);
using FieldMapIteratorFn = void(__fastcall*)(SiteTreeNode** self, void* edx);

void __fastcall AI_FieldMap_Init(SiteTree* self, void* edx);
SiteTreeInsertResult* __fastcall AI_FieldMap_insert(SiteTree* self, void* edx, SiteTreeInsertResult* out,
                                                    const SiteValue* value);
SiteTreeNode** __fastcall AI_FieldMap_erase_range(SiteTree* self, void* edx, SiteTreeNode** out, SiteTreeNode* first,
                                                  SiteTreeNode* last);
SiteTreeNode** __fastcall AI_FieldMap_erase(SiteTree* self, void* edx, SiteTreeNode** out, SiteTreeNode* where);
void __fastcall AI_FieldMap_EraseSubtree(SiteTree* self, void* edx, SiteTreeNode* node);
SiteTreeNode** __fastcall AI_FieldMap_InsertBelow(SiteTree* self, void* edx, SiteTreeNode** out, SiteTreeNode* x,
                                                  SiteTreeNode* y, const SiteValue* value);
SiteTreeNode* __fastcall AI_FieldMap_BuyNode(void* self, void* edx, SiteTreeNode* parent, std::uint32_t color);
void __fastcall AI_FieldMap_iterator_Dec(SiteTreeNode** self, void* edx);
void __fastcall AI_FieldMap_iterator_Inc(SiteTreeNode** self, void* edx);
void __fastcall AI_FieldMap_Destruct(SiteTree* self, void* edx);

S3RE_HOOK(0x0059cb70, AI_FieldMap_Init, FieldMapVoidFn, Original_AI_FieldMap_Init, AI_FieldMap_Init);
S3RE_HOOK(0x0059c330, AI_FieldMap_insert, FieldMapInsertFn, Original_AI_FieldMap_insert, AI_FieldMap_insert);
S3RE_HOOK(0x0059c470, AI_FieldMap_erase_range, FieldMapEraseRangeFn, Original_AI_FieldMap_erase_range,
          AI_FieldMap_erase_range);
S3RE_HOOK(0x0059c5c0, AI_FieldMap_erase, FieldMapEraseFn, Original_AI_FieldMap_erase, AI_FieldMap_erase);
S3RE_HOOK(0x0059cae0, AI_FieldMap_EraseSubtree, FieldMapEraseSubtreeFn, Original_AI_FieldMap_EraseSubtree,
          AI_FieldMap_EraseSubtree);
S3RE_HOOK(0x0059cc20, AI_FieldMap_InsertBelow, FieldMapInsertBelowFn, Original_AI_FieldMap_InsertBelow,
          AI_FieldMap_InsertBelow);
S3RE_HOOK(0x0059cf20, AI_FieldMap_BuyNode, FieldMapBuyNodeFn, Original_AI_FieldMap_BuyNode, AI_FieldMap_BuyNode);
S3RE_HOOK(0x0059cf40, AI_FieldMap_iterator_Dec, FieldMapIteratorFn, Original_AI_FieldMap_iterator_Dec,
          AI_FieldMap_iterator_Dec);
S3RE_HOOK(0x0059d000, AI_FieldMap_iterator_Inc, FieldMapIteratorFn, Original_AI_FieldMap_iterator_Inc,
          AI_FieldMap_iterator_Inc);
S3RE_HOOK(0x0059b030, AI_FieldMap_Destruct, FieldMapVoidFn, Original_AI_FieldMap_Destruct, AI_FieldMap_Destruct);

// Purpose: Gives a work-area finder's field map its head node (and makes
// the shared nil node on first use).
void __fastcall AI_FieldMap_Init(SiteTree* self, void* /*edx*/) {
    GameLockit lock;
    if (Nil() == nullptr) {
        SiteTreeNode* nil = NewNode();
        nil->parent = nullptr;
        nil->color = kTreeBlack;
        g_aiFieldMapNil = nil;
        nil->left = nullptr;
        nil->right = nullptr;
    }
    ++g_aiFieldMapNilRefs;
    SiteTreeNode* head = NewNode();
    head->parent = Nil();
    head->color = kTreeRed;
    self->head = head;
    self->size = 0;
    head->left = head;
    head->right = head;
}

// Purpose: Adds a scored cell to a work-area finder's map (best score
// first; std::_Tree::insert).
SiteTreeInsertResult* __fastcall AI_FieldMap_insert(SiteTree* self, void* /*edx*/, SiteTreeInsertResult* out,
                                                    const SiteValue* value) {
    SiteTreeNode* y = self->head;
    SiteTreeNode* x = Root(self);
    bool goLeft = true;
    {
        GameLockit lock;
        while (x != Nil()) {
            y = x;
            goLeft = Before(value->key, x->value.key);
            x = goLeft ? x->left : x->right;
        }
    }
    const auto insertBelow = [&]() {
        SiteTreeNode* node;
        S3RE_CALL(kInsertBelow, AI_FieldMap_InsertBelow)(self, nullptr, &node, x, y, value);
        return node;
    };
    // Bytes 5..7 of the result: the original's stack leftovers (ours 0).
    *out = SiteTreeInsertResult{};
    if (self->multi != 0) {
        out->where = insertBelow();
        out->inserted = 1;
        return out;
    }
    SiteTreeNode* p = y;
    if (goLeft) {
        if (y == Leftmost(self)) {
            out->where = insertBelow();
            out->inserted = 1;
            return out;
        }
        Decrement(&p);
    }
    if (Before(p->value.key, value->key)) {
        out->where = insertBelow();
        out->inserted = 1;
        return out;
    }
    // 0x59c439: the existing node, through pair(iterator, bool) 0x59c5a0.
    const std::uint8_t inserted = 0;
    SiteTreeInsertResult made{};
    using MakeResultFn = SiteTreeInsertResult*(__fastcall*)(SiteTreeInsertResult*, void*, SiteTreeNode* const*,
                                                            const std::uint8_t*);
    S3RE_CALL_AS(kMakeResult, AI_Pair5_Construct, MakeResultFn)(&made, nullptr, &p, &inserted);
    out->where = made.where;
    out->inserted = made.inserted;
    return out;
}

// Purpose: Erases a finder map's entries from first up to last (all at once
// when the range is the whole map).
SiteTreeNode** __fastcall AI_FieldMap_erase_range(SiteTree* self, void* /*edx*/, SiteTreeNode** out,
                                                  SiteTreeNode* first, SiteTreeNode* last) {
    if (self->size == 0 || first != Leftmost(self) || last != self->head) {
        while (first != last) {
            SiteTreeNode* where = first;
            Increment(&first);
            SiteTreeNode* next;
            S3RE_CALL(kErase, AI_FieldMap_erase)(self, nullptr, &next, where);
        }
        *out = first;
        return out;
    }
    GameLockit lock;
    {
        // _Erase(_Root()) inlined: the root's left spine here, the right
        // subtrees through 0x59cae0.
        GameLockit eraseLock;
        SiteTreeNode* node = Root(self);
        while (node != Nil()) {
            S3RE_CALL(kEraseSubtree, AI_FieldMap_EraseSubtree)(self, nullptr, node->right);
            SiteTreeNode* left = node->left;
            msvc6::GameOperatorDelete(node);
            node = left;
        }
    }
    Root(self) = Nil();
    self->size = 0;
    Leftmost(self) = self->head;
    Rightmost(self) = self->head;
    *out = Leftmost(self);
    return out;
}

// Purpose: Takes one entry out of a finder map (erase(first, last) erases
// one by one); returns the next one.
SiteTreeNode** __fastcall AI_FieldMap_erase(SiteTree* self, void* /*edx*/, SiteTreeNode** out, SiteTreeNode* where) {
    SiteTreeNode* const z = where;
    Increment(&where);
    GameLockit lock;
    SiteTreeNode* y = z;
    SiteTreeNode* x;
    if (z->left == Nil()) {
        x = z->right;
    } else if (z->right == Nil()) {
        x = z->left;
    } else {
        y = Min(z->right);
        x = y->right;
    }
    if (y != z) {
        // y (z's successor) takes z's place.
        z->left->parent = y;
        y->left = z->left;
        if (y == z->right) {
            x->parent = y;
        } else {
            x->parent = y->parent;
            y->parent->left = x;
            y->right = z->right;
            z->right->parent = y;
        }
        if (Root(self) == z) {
            Root(self) = y;
        } else if (z->parent->left == z) {
            z->parent->left = y;
        } else {
            z->parent->right = y;
        }
        y->parent = z->parent;
        std::swap(y->color, z->color);
        y = z;
    } else {
        // z had at most one child, x.
        x->parent = y->parent;
        if (Root(self) == z) {
            Root(self) = x;
        } else if (z->parent->left == z) {
            z->parent->left = x;
        } else {
            z->parent->right = x;
        }
        if (Leftmost(self) == z) {
            Leftmost(self) = z->right == Nil() ? z->parent : Min(x);
        }
        if (Rightmost(self) == z) {
            Rightmost(self) = z->left == Nil() ? z->parent : Max(x);
        }
    }
    if (y->color == kTreeBlack) {
        FixAfterErase(self, x);
    }
    msvc6::GameOperatorDelete(y);
    --self->size;
    *out = where;
    return out;
}

// Purpose: Frees a subtree of a finder map without rebalancing (the
// whole-map erase).
void __fastcall AI_FieldMap_EraseSubtree(SiteTree* self, void* /*edx*/, SiteTreeNode* node) {
    GameLockit lock;
    while (node != Nil()) {
        S3RE_CALL(kEraseSubtree, AI_FieldMap_EraseSubtree)(self, nullptr, node->right);
        SiteTreeNode* left = node->left;
        msvc6::GameOperatorDelete(node);
        node = left;
    }
}

// Purpose: Links a new finder map node with the value below y (insert has
// found the place) and rebalances the map.
SiteTreeNode** __fastcall AI_FieldMap_InsertBelow(SiteTree* self, void* /*edx*/, SiteTreeNode** out, SiteTreeNode* x,
                                                  SiteTreeNode* y, const SiteValue* value) {
    GameLockit lock;
    SiteTreeNode* const z = NewNode();
    z->parent = y;
    z->color = kTreeRed;
    z->left = Nil();
    z->right = Nil();
    S3RE_CALL(kCopySixBytes, AI_CopySixBytes)(&z->value, value);
    ++self->size;
    // 0x59cca6: the original compares the keys as ints (the same here).
    if (y == self->head || x != Nil() || Before(value->key, y->value.key)) {
        y->left = z;
        if (y == self->head) {
            Root(self) = z;
            Rightmost(self) = z;
        } else if (y == Leftmost(self)) {
            Leftmost(self) = z;
        }
    } else {
        y->right = z;
        if (y == Rightmost(self)) {
            Rightmost(self) = z;
        }
    }
    for (x = z; x != Root(self) && x->parent->color == kTreeRed;) {
        SiteTreeNode* const grandparent = x->parent->parent;
        if (x->parent == grandparent->left) {
            SiteTreeNode* const uncle = grandparent->right;
            if (uncle->color == kTreeRed) {
                x->parent->color = kTreeBlack;
                uncle->color = kTreeBlack;
                x->parent->parent->color = kTreeRed;
                x = x->parent->parent;
                continue;
            }
            if (x == x->parent->right) {
                x = x->parent;
                RotateLeft(self, x);
            }
            x->parent->color = kTreeBlack;
            x->parent->parent->color = kTreeRed;
            RotateRight(self, x->parent->parent);
        } else {
            SiteTreeNode* const uncle = grandparent->left;
            if (uncle->color == kTreeRed) {
                x->parent->color = kTreeBlack;
                uncle->color = kTreeBlack;
                x->parent->parent->color = kTreeRed;
                x = x->parent->parent;
                continue;
            }
            if (x == x->parent->left) {
                x = x->parent;
                RotateRight(self, x);
            }
            x->parent->color = kTreeBlack;
            x->parent->parent->color = kTreeRed;
            RotateLeft(self, x->parent->parent);
        }
    }
    Root(self)->color = kTreeBlack;
    *out = z;
    return out;
}

// Purpose: The library's _Buynode: a new tree node with its parent and
// colour set (the rest is left as the heap gives it).
SiteTreeNode* __fastcall AI_FieldMap_BuyNode(void* /*self*/, void* /*edx*/, SiteTreeNode* parent, std::uint32_t color) {
    SiteTreeNode* const node = NewNode();
    node->parent = parent;
    node->color = color;
    return node;
}

// Purpose: Steps a finder map iterator back (from the head: to the last
// entry).
void __fastcall AI_FieldMap_iterator_Dec(SiteTreeNode** self, void* /*edx*/) {
    GameLockit lock;
    SiteTreeNode* node = *self;
    if (node->color == kTreeRed && node->parent->parent == node) {
        *self = node->right;  // the head: rightmost
    } else if (node->left != Nil()) {
        *self = Max(node->left);
    } else {
        SiteTreeNode* parent = node->parent;
        while (*self == parent->left) {
            *self = parent;
            parent = parent->parent;
        }
        *self = parent;
    }
}

// Purpose: Steps a finder map iterator on to the next entry.
void __fastcall AI_FieldMap_iterator_Inc(SiteTreeNode** self, void* /*edx*/) {
    GameLockit lock;
    SiteTreeNode* node = *self;
    if (node->right != Nil()) {
        *self = Min(node->right);
        return;
    }
    SiteTreeNode* parent = node->parent;
    while (*self == parent->right) {
        *self = parent;
        parent = parent->parent;
    }
    if ((*self)->right != parent) {  // (not the head of a one-node map)
        *self = parent;
    }
}

// Purpose: Destroys a finder map: frees its nodes and head, and the shared
// nil node with the last map.
void __fastcall AI_FieldMap_Destruct(SiteTree* self, void* /*edx*/) {
    SiteTreeNode* result;
    S3RE_CALL(kEraseRange, AI_FieldMap_erase_range)(self, nullptr, &result, Leftmost(self), self->head);
    msvc6::GameOperatorDelete(self->head);
    self->head = nullptr;
    self->size = 0;
    GameLockit lock;
    if (--g_aiFieldMapNilRefs == 0) {
        msvc6::GameOperatorDelete(Nil());
        g_aiFieldMapNil = nullptr;
    }
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Two maps in the game's heap, A worked on by the original functions and B
// by ours, go through the same random operations (insert with small keys,
// unique or multi, erase, erase of a range or of everything, ++ / --);
// after each one the maps must have the same shape, colours, values, parent
// links, leftmost / rightmost and size, and the results must point at the
// same in-order positions. In-process the maps' inner calls reach our
// replacements on both sides; the emulator specs compare the pure original
// code, including the order of the _Lockit calls.

namespace {

struct FieldMapFns {
    FieldMapVoidFn init;
    FieldMapVoidFn destruct;
    FieldMapInsertFn insert;
    FieldMapEraseRangeFn eraseRange;
    FieldMapEraseFn erase;
    FieldMapIteratorFn increment;
    FieldMapIteratorFn decrement;
    FieldMapBuyNodeFn buyNode;
};

FieldMapFns OriginalFieldMapFns() {
    return {Original_AI_FieldMap_Init,         Original_AI_FieldMap_Destruct,     Original_AI_FieldMap_insert,
            Original_AI_FieldMap_erase_range,  Original_AI_FieldMap_erase,        Original_AI_FieldMap_iterator_Inc,
            Original_AI_FieldMap_iterator_Dec, Original_AI_FieldMap_BuyNode};
}

FieldMapFns OurFieldMapFns() {
    return {&AI_FieldMap_Init,         &AI_FieldMap_Destruct, &AI_FieldMap_insert,       &AI_FieldMap_erase_range,
            &AI_FieldMap_erase,        &AI_FieldMap_iterator_Inc, &AI_FieldMap_iterator_Dec, &AI_FieldMap_BuyNode};
}

// The nodes in order; index -1 is the head, -2 the nil node, -3 others.
struct MapIndex {
    std::vector<SiteTreeNode*> nodes;
    std::map<const SiteTreeNode*, int> position;

    explicit MapIndex(const SiteTree& map) {
        position[map.head] = -1;
        Walk(map.head->parent);
    }
    void Walk(SiteTreeNode* node) {
        if (node == Nil()) {
            return;
        }
        Walk(node->left);
        position[node] = static_cast<int>(nodes.size());
        nodes.push_back(node);
        Walk(node->right);
    }
    int Of(const SiteTreeNode* node) const {
        if (node == Nil()) {
            return -2;
        }
        const auto it = position.find(node);
        return it == position.end() ? -3 : it->second;
    }
    SiteTreeNode* At(const SiteTree& map, int index) const {
        return index < 0 || index >= static_cast<int>(nodes.size()) ? map.head : nodes[index];
    }
};

bool SameSubtree(test::Context& ctx, const MapIndex& ia, const MapIndex& ib, const SiteTreeNode* a,
                 const SiteTreeNode* b) {
    if ((a == Nil()) != (b == Nil())) {
        ctx.Fail(__FILE__, __LINE__, "  shape differs at position %d / %d", ia.Of(a), ib.Of(b));
        return false;
    }
    if (a == Nil()) {
        return true;
    }
    bool same = S3RE_EXPECT_EQ(ia.Of(a), ib.Of(b));
    same &= S3RE_EXPECT_EQ(a->color, b->color);
    same &= S3RE_EXPECT_MEM_EQ(&a->value, &b->value, sizeof(SiteValue));
    same &= S3RE_EXPECT_EQ(ia.Of(a->parent), ib.Of(b->parent));
    return same && SameSubtree(ctx, ia, ib, a->left, b->left) && SameSubtree(ctx, ia, ib, a->right, b->right);
}

bool SameMap(test::Context& ctx, const SiteTree& a, const SiteTree& b) {
    const MapIndex ia(a);
    const MapIndex ib(b);
    bool same = S3RE_EXPECT_EQ(a.size, b.size);
    same &= S3RE_EXPECT_EQ(a.size, static_cast<std::uint32_t>(ia.nodes.size()));
    same &= S3RE_EXPECT_EQ(a.head->color, b.head->color);
    same &= S3RE_EXPECT_EQ(ia.Of(a.head->left), ib.Of(b.head->left));
    same &= S3RE_EXPECT_EQ(ia.Of(a.head->right), ib.Of(b.head->right));
    return same && SameSubtree(ctx, ia, ib, a.head->parent, b.head->parent);
}

void CompareFieldMaps(test::Context& ctx, const FieldMapFns& ours, int cases) {
    const FieldMapFns original = OriginalFieldMapFns();
    for (int i = 0; i < cases && ctx.failures() == 0; ++i) {
        test::Rng& rng = ctx.rng();
        const std::uint32_t refs = g_aiFieldMapNilRefs;
        SiteTree a{};
        SiteTree b{};
        a.multi = b.multi = static_cast<std::uint8_t>(rng.Chance(1, 3) ? 1 : 0);
        original.init(&a, nullptr);
        ours.init(&b, nullptr);
        bool same = SameMap(ctx, a, b);
        const int steps = static_cast<int>(rng.Below(80));
        for (int step = 0; step < steps && same; ++step) {
            const MapIndex ia(a);
            const MapIndex ib(b);
            const int n = static_cast<int>(ia.nodes.size());
            const int op = static_cast<int>(rng.Below(n == 0 ? 4 : 10));
            int resultA = 0;
            int resultB = 0;
            int nilA = 0;
            int nilB = 0;
            if (op <= 3) {
                SiteValue value;
                value.key = static_cast<std::uint8_t>(rng.Chance(1, 8) ? rng.Next32() : rng.Below(8));
                value.pad = static_cast<std::uint8_t>(rng.Next32());
                value.x = static_cast<std::uint16_t>(rng.Next32());
                value.y = static_cast<std::uint16_t>(rng.Next32());
                SiteTreeInsertResult ra{};
                SiteTreeInsertResult rb{};
                S3RE_EXPECT_EQ(original.insert(&a, nullptr, &ra, &value), &ra);
                S3RE_EXPECT_EQ(ours.insert(&b, nullptr, &rb, &value), &rb);
                same &= S3RE_EXPECT_EQ(ra.inserted, rb.inserted);
                resultA = MapIndex(a).Of(ra.where);
                resultB = MapIndex(b).Of(rb.where);
            } else if (op <= 5) {
                const int k = static_cast<int>(rng.Below(n));
                SiteTreeNode* oa = nullptr;
                SiteTreeNode* ob = nullptr;
                Nil()->parent = nullptr;
                S3RE_EXPECT_EQ(original.erase(&a, nullptr, &oa, ia.nodes[k]), &oa);
                nilA = Nil()->parent == nullptr ? -4 : MapIndex(a).Of(Nil()->parent);
                Nil()->parent = nullptr;
                S3RE_EXPECT_EQ(ours.erase(&b, nullptr, &ob, ib.nodes[k]), &ob);
                nilB = Nil()->parent == nullptr ? -4 : MapIndex(b).Of(Nil()->parent);
                resultA = MapIndex(a).Of(oa);
                resultB = MapIndex(b).Of(ob);
            } else if (op == 6) {
                int first = static_cast<int>(rng.Below(n + 1));
                int last = first + static_cast<int>(rng.Below(n + 1 - first));
                if (rng.Chance(1, 3)) {
                    first = 0;
                    last = n;
                }
                SiteTreeNode* oa = nullptr;
                SiteTreeNode* ob = nullptr;
                Nil()->parent = nullptr;
                S3RE_EXPECT_EQ(original.eraseRange(&a, nullptr, &oa, ia.At(a, first), ia.At(a, last)), &oa);
                nilA = Nil()->parent == nullptr ? -4 : MapIndex(a).Of(Nil()->parent);
                Nil()->parent = nullptr;
                S3RE_EXPECT_EQ(ours.eraseRange(&b, nullptr, &ob, ib.At(b, first), ib.At(b, last)), &ob);
                nilB = Nil()->parent == nullptr ? -4 : MapIndex(b).Of(Nil()->parent);
                resultA = MapIndex(a).Of(oa);
                resultB = MapIndex(b).Of(ob);
            } else if (op <= 8) {
                const int k = static_cast<int>(rng.Below(n + 1)) - 1;  // -1: the head
                SiteTreeNode* ita = ia.At(a, k);
                SiteTreeNode* itb = ib.At(b, k);
                if (op == 7) {
                    original.increment(&ita, nullptr);
                    ours.increment(&itb, nullptr);
                } else {
                    original.decrement(&ita, nullptr);
                    ours.decrement(&itb, nullptr);
                }
                resultA = ia.Of(ita);
                resultB = ib.Of(itb);
            } else {
                const std::uint32_t color = rng.Chance(1, 2) ? kTreeRed : kTreeBlack;
                SiteTreeNode* const na = original.buyNode(nullptr, nullptr, ia.nodes[0], color);
                SiteTreeNode* const nb = ours.buyNode(nullptr, nullptr, ib.nodes[0], color);
                same &= S3RE_EXPECT_EQ(ia.Of(na->parent), ib.Of(nb->parent));
                same &= S3RE_EXPECT_EQ(na->color, nb->color);
                msvc6::GameOperatorDelete(na);
                msvc6::GameOperatorDelete(nb);
            }
            same &= S3RE_EXPECT_EQ(resultA, resultB);
            same &= S3RE_EXPECT_EQ(nilA, nilB);
            same &= S3RE_EXPECT_EQ(Nil()->color, kTreeBlack);
            same &= SameMap(ctx, a, b);
            if (!same) {
                ctx.Fail(__FILE__, __LINE__, "  case %d, step %d, operation %d", i, step, op);
            }
        }
        original.destruct(&a, nullptr);
        ours.destruct(&b, nullptr);
        S3RE_EXPECT_EQ(g_aiFieldMapNilRefs.get(), refs);
    }
}

// The nil node's creation by the first map and release by the last one.
void CompareFieldMapNil(test::Context& ctx, const FieldMapFns& ours) {
    SiteTreeNode* const savedNil = g_aiFieldMapNil;
    const std::uint32_t savedRefs = g_aiFieldMapNilRefs;
    const FieldMapFns original = OriginalFieldMapFns();
    struct Seen {
        std::uint32_t refs;
        SiteTreeNode nil;
        std::uint32_t headColor;
        std::uint32_t size;
        std::uint32_t refsAfter;
        bool released;
    };
    const auto run = [&](const FieldMapFns& f) {
        g_aiFieldMapNil = nullptr;
        g_aiFieldMapNilRefs = 0;
        SiteTree map{};
        map.size = 77;
        f.init(&map, nullptr);
        Seen seen{};
        seen.refs = g_aiFieldMapNilRefs;
        seen.nil = *g_aiFieldMapNil.get();
        seen.headColor = map.head->color;
        seen.size = map.size;
        S3RE_EXPECT(map.head->left == map.head && map.head->right == map.head);
        S3RE_EXPECT(map.head->parent == g_aiFieldMapNil.get());
        f.destruct(&map, nullptr);
        seen.refsAfter = g_aiFieldMapNilRefs;
        seen.released = g_aiFieldMapNil.get() == nullptr;
        return seen;
    };
    const Seen a = run(original);
    const Seen b = run(ours);
    S3RE_EXPECT_EQ(a.refs, b.refs);
    S3RE_EXPECT_EQ(a.nil.left, b.nil.left);
    S3RE_EXPECT_EQ(a.nil.parent, b.nil.parent);
    S3RE_EXPECT_EQ(a.nil.right, b.nil.right);
    S3RE_EXPECT_EQ(a.nil.color, b.nil.color);
    S3RE_EXPECT_EQ(a.headColor, b.headColor);
    S3RE_EXPECT_EQ(a.size, b.size);
    S3RE_EXPECT_EQ(a.refsAfter, b.refsAfter);
    S3RE_EXPECT_EQ(a.released, b.released);
    g_aiFieldMapNil = savedNil;
    g_aiFieldMapNilRefs = savedRefs;
}

// Wrong: equal keys go to the left in the unique-key check.
SiteTreeInsertResult* __fastcall WrongFieldMapInsert(SiteTree* self, void* edx, SiteTreeInsertResult* out,
                                                     const SiteValue* value) {
    SiteValue changed = *value;
    if (changed.key > 0 && changed.key < 8) {
        changed.key = static_cast<std::uint8_t>(changed.key - 1);
    }
    return AI_FieldMap_insert(self, edx, out, &changed);
}

}  // namespace

S3RE_TEST(AiFieldMap_MatchOriginal) {
    CompareFieldMaps(ctx, OurFieldMapFns(), 400);
    CompareFieldMapNil(ctx, OurFieldMapFns());
}

S3RE_TEST(AiFieldMap_ComparisonDetectsWrongImplementation) {
    FieldMapFns wrong = OurFieldMapFns();
    wrong.insert = &WrongFieldMapInsert;
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareFieldMaps(probe, wrong, 40);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
