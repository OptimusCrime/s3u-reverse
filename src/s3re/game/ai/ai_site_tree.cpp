// AI::SiteTree: the MSVC 6.0 std::_Tree instance (a red-black tree; the
// game's <xtree> code compiled into Rainer\Cevaland.cpp) that holds the
// CEvaLand area records' site candidates: 6-byte values (SiteValue) ordered
// by their first byte, equal keys allowed (_Multi = 1). Layout in
// ai_layout.h (SiteTree, SiteTreeNode); all trees share the nil node
// g_aiSiteTreeNil (0x7e0570, refcount g_aiSiteTreeNilRefs 0x7e0574).
//
// Written after the MSVC 6.0 <xtree> code the binary was compiled from
// (the order of operations, links and colours follow the disassembly).
// Every std::_Lockit of the original is taken at the same place
// (msvc6::GameLockit, including the nested ones of the inlined _Min, _Max,
// _Lrotate and _Rrotate), and the calls the original makes to the other
// tree functions go through their S3.EXE addresses.
//
//   0x005590a0 SiteTree(const less* pred, const allocator* alloc) thiscall,
//              ret 8: allocator byte = *alloc, comparator byte = *pred,
//              _Multi = 1, then _Init inlined; EAX = this.
//   0x00559170 ~SiteTree() thiscall: erase(begin, end) 0x5593a0, delete
//              the head, head = size = 0, then under the lock
//              --g_aiSiteTreeNilRefs (deletes the nil node at 0).
//   0x00559270 insert(SiteTreeInsertResult* out, const SiteValue* v)
//              thiscall, ret 8: descends by key (v->key < node key: left)
//              under the lock; with _Multi always _Insert 0x559f60; else
//              the unique-key checks with --iterator 0x55a260. out->where,
//              out->inserted; bytes 5..7 of `out` are stack leftovers of
//              the original's frame (ours 0). EAX = out.
//   0x005593a0 erase(SiteTreeNode** out, first, last) thiscall, ret 0xc:
//              the whole tree (size != 0, first = begin, last = end):
//              _Erase of the root inlined, root = nil, size 0, leftmost =
//              rightmost = head; otherwise erase(it++) 0x5599b0 one by one
//              (++ through 0x55a320). *out = the result; EAX = out.
//   0x005594d0 clear() thiscall: erase(begin, end) 0x5593a0 into a stack
//              slot; EAX = that slot's address (callers don't use it).
//   0x005599b0 erase(SiteTreeNode** out, where) thiscall, ret 8: ++where
//              (0x55a320), unlink with rebalancing, delete, --size; *out =
//              the next node; EAX = out.
//   0x00559ed0 _Erase(node) thiscall, ret 4: frees a subtree without
//              rebalancing (right subtrees recursively through 0x559ed0).
//   0x00559f60 _Insert(SiteTreeNode** out, x, y, const SiteValue* v)
//              thiscall, ret 0x10: new red node below y (value copied with
//              AI::CopySixBytes 0x55a420), ++size, rebalancing; *out = the
//              node; EAX = out.
//   0x0055a260 iterator::_Dec() thiscall (this = SiteTreeNode**).
//   0x0055a320 iterator::_Inc() thiscall.
//   0x0055a970 _Init() thiscall: makes the nil node on first use,
//              ++refs, a new head (red, parent nil, left = right = itself),
//              size 0.
//   0x0055aa20 SiteTree(const SiteTree& other) thiscall, ret 4: copies
//              the allocator, comparator and _Multi bytes, _Init 0x55a970,
//              _Copy 0x55aa50; EAX = this.
//   0x0055aa50 _Copy(const SiteTree& other) thiscall, ret 4: copies the
//              nodes (the root's left spine inline, right subtrees with
//              0x55abc0), size, leftmost and rightmost.
//   0x0055abc0 _Copy(node, parent) thiscall, ret 8: copies a subtree below
//              parent; EAX = its root (nil for an empty one).
//   0x00580240 erase(SiteTreeNode** out, where) thiscall, ret 8: a
//              second copy of erase's wrapper (std::multimap::erase as
//              T_MAP_WORKER_AGENT::MakeBuildOrders 0x57ce90 calls it):
//              erase 0x5599b0 into the argument slot, *out = the result;
//              EAX = out.
//   0x00580270 iterator::operator--(int) (SiteTreeNode** out, int)
//              thiscall, ret 8: *out = the old node, then _Dec 0x55a260;
//              EAX = out (MakeBuildOrders: --end(), the last candidate).
//
// EAX of _Init, _Erase, ~SiteTree, _Inc and _Dec is a leftover (the
// lock's), not used by the callers.

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/lockit.h"

#include <cstdint>
#include <cstring>
#include <map>
#include <utility>
#include <vector>

namespace s3re::game {

using namespace ai;
using msvc6::GameLockit;

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall AI_SiteTree_iterator_Inc(ai::SiteTreeNode** self, void*);  // below
void __fastcall AI_SiteTree_iterator_Dec(ai::SiteTreeNode** self, void*);  // below
void __fastcall AI_CopySixBytes(void* dst, const void* src);  // ai/ai_helpers.cpp

namespace {

constexpr std::uint32_t kNodeBytes = sizeof(SiteTreeNode);

// The other tree functions, called through their S3.EXE addresses.
constexpr std::uintptr_t kInsertBelow = 0x00559f60;
constexpr std::uintptr_t kDecrement = 0x0055a260;
constexpr std::uintptr_t kIncrement = 0x0055a320;
constexpr std::uintptr_t kCopySixBytes = 0x0055a420;  // AI::CopySixBytes (fastcall dst, src)

SiteTreeNode* Nil() { return g_aiSiteTreeNil; }
SiteTreeNode*& Root(SiteTree* tree) { return tree->head->parent; }
SiteTreeNode*& Leftmost(SiteTree* tree) { return tree->head->left; }
SiteTreeNode*& Rightmost(SiteTree* tree) { return tree->head->right; }

SiteTreeNode* NewNode() { return static_cast<SiteTreeNode*>(msvc6::GameOperatorNew(kNodeBytes)); }

void Increment(SiteTreeNode** it) {
    S3RE_CALL(kIncrement, AI_SiteTree_iterator_Inc)(it, nullptr);
}

void Decrement(SiteTreeNode** it) {
    S3RE_CALL(kDecrement, AI_SiteTree_iterator_Dec)(it, nullptr);
}

void CopySixBytes(SiteValue* to, const SiteValue* from) {
    S3RE_CALL(kCopySixBytes, AI_CopySixBytes)(to, from);
}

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
void RotateLeft(SiteTree* tree, SiteTreeNode* x) {
    GameLockit lock;
    SiteTreeNode* y = x->right;
    x->right = y->left;
    if (y->left != Nil()) {
        y->left->parent = x;
    }
    y->parent = x->parent;
    if (x == Root(tree)) {
        Root(tree) = y;
    } else if (x == x->parent->left) {
        x->parent->left = y;
    } else {
        x->parent->right = y;
    }
    y->left = x;
    x->parent = y;
}

void RotateRight(SiteTree* tree, SiteTreeNode* x) {
    GameLockit lock;
    SiteTreeNode* y = x->left;
    x->left = y->right;
    if (y->right != Nil()) {
        y->right->parent = x;
    }
    y->parent = x->parent;
    if (x == Root(tree)) {
        Root(tree) = y;
    } else if (x == x->parent->right) {
        x->parent->right = y;
    } else {
        x->parent->left = y;
    }
    y->right = x;
    x->parent = y;
}

// The inlined _Init of the constructor 0x5590a0 and of 0x55a970.
void InitHead(SiteTree* tree) {
    GameLockit lock;
    if (Nil() == nullptr) {
        SiteTreeNode* nil = NewNode();
        nil->parent = nullptr;
        nil->color = kTreeBlack;
        g_aiSiteTreeNil = nil;
        nil->left = nullptr;
        nil->right = nullptr;
    }
    ++g_aiSiteTreeNilRefs;
    SiteTreeNode* head = NewNode();
    head->parent = Nil();
    head->color = kTreeRed;
    tree->head = head;
    tree->size = 0;
    head->left = head;
    head->right = head;
}

}  // namespace

using SiteTreeVoidFn = void(__fastcall*)(SiteTree* self, void* edx);
using SiteTreeEraseFn = SiteTreeNode**(__fastcall*)(SiteTree* self, void* edx, SiteTreeNode** out,
                                                    SiteTreeNode* where);
using SiteTreeIteratorFn = void(__fastcall*)(SiteTreeNode** self, void* edx);

SiteTree* __fastcall AI_SiteTree_Construct(SiteTree* self, void* edx, const std::uint8_t* pred,
                                           const std::uint8_t* alloc);
void __fastcall AI_SiteTree_Destruct(SiteTree* self, void* edx);
SiteTreeInsertResult* __fastcall AI_SiteTree_insert(SiteTree* self, void* edx, SiteTreeInsertResult* out,
                                                    const SiteValue* value);
SiteTreeNode** __fastcall AI_SiteTree_erase_range(SiteTree* self, void* edx, SiteTreeNode** out,
                                                  SiteTreeNode* first, SiteTreeNode* last);
SiteTreeNode** __fastcall AI_SiteTree_clear(SiteTree* self, void* edx);
SiteTreeNode** __fastcall AI_SiteTree_erase(SiteTree* self, void* edx, SiteTreeNode** out, SiteTreeNode* where);
void __fastcall AI_SiteTree_EraseSubtree(SiteTree* self, void* edx, SiteTreeNode* node);
SiteTreeNode** __fastcall AI_SiteTree_InsertBelow(SiteTree* self, void* edx, SiteTreeNode** out, SiteTreeNode* x,
                                                  SiteTreeNode* y, const SiteValue* value);
void __fastcall AI_SiteTree_iterator_Dec(SiteTreeNode** self, void* edx);
void __fastcall AI_SiteTree_iterator_Inc(SiteTreeNode** self, void* edx);
void __fastcall AI_SiteTree_Init(SiteTree* self, void* edx);
SiteTree* __fastcall AI_SiteTree_CopyConstruct(SiteTree* self, void* edx, const SiteTree* other);
void __fastcall AI_SiteTree_Copy(SiteTree* self, void* edx, const SiteTree* other);
SiteTreeNode* __fastcall AI_SiteTree_CopySubtree(SiteTree* self, void* edx, SiteTreeNode* node, SiteTreeNode* parent);

using SiteTreeCtorFn = decltype(&AI_SiteTree_Construct);
S3RE_HOOK(0x005590a0, AI_SiteTree_Construct, SiteTreeCtorFn, Original_AI_SiteTree_Construct, AI_SiteTree_Construct);
S3RE_HOOK(0x00559170, AI_SiteTree_Destruct, decltype(&AI_SiteTree_Destruct), Original_AI_SiteTree_Destruct, AI_SiteTree_Destruct);
using SiteTreeInsertFn = decltype(&AI_SiteTree_insert);
S3RE_HOOK(0x00559270, AI_SiteTree_insert, SiteTreeInsertFn, Original_AI_SiteTree_insert, AI_SiteTree_insert);
using SiteTreeEraseRangeFn = decltype(&AI_SiteTree_erase_range);
S3RE_HOOK(0x005593a0, AI_SiteTree_erase_range, SiteTreeEraseRangeFn, Original_AI_SiteTree_erase_range,
          AI_SiteTree_erase_range);
using SiteTreeClearFn = decltype(&AI_SiteTree_clear);
S3RE_HOOK(0x005594d0, AI_SiteTree_clear, SiteTreeClearFn, Original_AI_SiteTree_clear, AI_SiteTree_clear);
S3RE_HOOK(0x005599b0, AI_SiteTree_erase, decltype(&AI_SiteTree_erase), Original_AI_SiteTree_erase, AI_SiteTree_erase);
using SiteTreeEraseSubtreeFn = decltype(&AI_SiteTree_EraseSubtree);
S3RE_HOOK(0x00559ed0, AI_SiteTree_EraseSubtree, SiteTreeEraseSubtreeFn, Original_AI_SiteTree_EraseSubtree,
          AI_SiteTree_EraseSubtree);
using SiteTreeInsertBelowFn = decltype(&AI_SiteTree_InsertBelow);
S3RE_HOOK(0x00559f60, AI_SiteTree_InsertBelow, SiteTreeInsertBelowFn, Original_AI_SiteTree_InsertBelow,
          AI_SiteTree_InsertBelow);
S3RE_HOOK(0x0055a260, AI_SiteTree_iterator_Dec, decltype(&AI_SiteTree_iterator_Dec), Original_AI_SiteTree_iterator_Dec,
          AI_SiteTree_iterator_Dec);
S3RE_HOOK(0x0055a320, AI_SiteTree_iterator_Inc, decltype(&AI_SiteTree_iterator_Inc), Original_AI_SiteTree_iterator_Inc,
          AI_SiteTree_iterator_Inc);
S3RE_HOOK(0x0055a970, AI_SiteTree_Init, decltype(&AI_SiteTree_Init), Original_AI_SiteTree_Init, AI_SiteTree_Init);
using SiteTreeCopyCtorFn = decltype(&AI_SiteTree_CopyConstruct);
S3RE_HOOK(0x0055aa20, AI_SiteTree_CopyConstruct, SiteTreeCopyCtorFn, Original_AI_SiteTree_CopyConstruct,
          AI_SiteTree_CopyConstruct);
using SiteTreeCopyFn = decltype(&AI_SiteTree_Copy);
S3RE_HOOK(0x0055aa50, AI_SiteTree_Copy, SiteTreeCopyFn, Original_AI_SiteTree_Copy, AI_SiteTree_Copy);
SiteTreeNode** __fastcall AI_SiteTree_EraseIterator(SiteTree* self, void* edx, SiteTreeNode** out,
                                                    SiteTreeNode* where);
SiteTreeNode** __fastcall AI_SiteTree_iterator_PostDecrement(SiteTreeNode** self, void* edx, SiteTreeNode** out,
                                                             std::uint32_t unused);
S3RE_HOOK(0x00580240, AI_SiteTree_EraseIterator, decltype(&AI_SiteTree_EraseIterator), Original_AI_SiteTree_EraseIterator,
          AI_SiteTree_EraseIterator);
using SiteTreePostDecrementFn = decltype(&AI_SiteTree_iterator_PostDecrement);
S3RE_HOOK(0x00580270, AI_SiteTree_iterator_PostDecrement, SiteTreePostDecrementFn,
          Original_AI_SiteTree_iterator_PostDecrement, AI_SiteTree_iterator_PostDecrement);
using SiteTreeCopySubtreeFn = decltype(&AI_SiteTree_CopySubtree);
S3RE_HOOK(0x0055abc0, AI_SiteTree_CopySubtree, SiteTreeCopySubtreeFn, Original_AI_SiteTree_CopySubtree,
          AI_SiteTree_CopySubtree);

// Purpose: Constructs an empty site tree of a CEvaLand area record (AddArea
// 0x555260 makes 38 per record).
SiteTree* __fastcall AI_SiteTree_Construct(SiteTree* self, void* /*edx*/, const std::uint8_t* pred,
                                           const std::uint8_t* alloc) {
    self->allocator = *alloc;
    self->comparator = *pred;
    self->multi = 1;
    InitHead(self);
    return self;
}

// Purpose: Destroys a site tree: frees its nodes and head, and the shared
// nil node with the last tree.
void __fastcall AI_SiteTree_Destruct(SiteTree* self, void* /*edx*/) {
    SiteTreeNode* result;
    self->erase_range(&result, Leftmost(self), self->head);
    msvc6::GameOperatorDelete(self->head);
    self->head = nullptr;
    self->size = 0;
    GameLockit lock;
    if (--g_aiSiteTreeNilRefs == 0) {
        msvc6::GameOperatorDelete(Nil());
        g_aiSiteTreeNil = nullptr;
    }
}

// Purpose: Adds a site candidate to a site tree, in key order (std::_Tree::
// insert; the site trees allow equal keys).
SiteTreeInsertResult* __fastcall AI_SiteTree_insert(SiteTree* self, void* /*edx*/, SiteTreeInsertResult* out,
                                                    const SiteValue* value) {
    SiteTreeNode* y = self->head;
    SiteTreeNode* x = Root(self);
    bool goLeft = true;
    {
        GameLockit lock;
        while (x != Nil()) {
            y = x;
            goLeft = value->key < x->value.key;
            x = goLeft ? x->left : x->right;
        }
    }
    const auto insertBelow = [&]() {
        SiteTreeNode* node;
        S3RE_CALL(kInsertBelow, AI_SiteTree_InsertBelow)(self, nullptr, &node, x, y, value);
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
    if (p->value.key < value->key) {
        out->where = insertBelow();
        out->inserted = 1;
        return out;
    }
    out->where = p;
    out->inserted = 0;
    return out;
}

// Purpose: Erases the site candidates from first up to last (all of them
// at once when the range is the whole tree).
SiteTreeNode** __fastcall AI_SiteTree_erase_range(SiteTree* self, void* /*edx*/, SiteTreeNode** out,
                                                  SiteTreeNode* first, SiteTreeNode* last) {
    if (self->size == 0 || first != Leftmost(self) || last != self->head) {
        while (first != last) {
            SiteTreeNode* where = first;
            Increment(&first);
            SiteTreeNode* next;
            self->erase(&next, where);
        }
        *out = first;
        return out;
    }
    GameLockit lock;
    {
        // _Erase(_Root()) inlined: the root's left spine here, the right
        // subtrees through 0x559ed0.
        GameLockit eraseLock;
        SiteTreeNode* node = Root(self);
        while (node != Nil()) {
            self->EraseSubtree(node->right);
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

// Purpose: Empties a site tree (RefillAreaSiteList 0x5579d0 clears 15 of
// them before refilling).
SiteTreeNode** __fastcall AI_SiteTree_clear(SiteTree* self, void* /*edx*/) {
    SiteTreeNode* result;
    // EAX is the address of this stack slot in the original; no caller
    // uses it.
    return self->erase_range(&result, Leftmost(self), self->head);
}

namespace {

// 0x559b7e..0x559e80: the rebalancing after a black node was taken out;
// x is the node that took its place (possibly the nil node).
void FixAfterErase(SiteTree* tree, SiteTreeNode* x) {
    while (x != Root(tree) && x->color == kTreeBlack) {
        if (x == x->parent->left) {
            SiteTreeNode* w = x->parent->right;
            if (w->color == kTreeRed) {
                w->color = kTreeBlack;
                x->parent->color = kTreeRed;
                RotateLeft(tree, x->parent);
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
                RotateRight(tree, w);
                w = x->parent->right;
            }
            w->color = x->parent->color;
            x->parent->color = kTreeBlack;
            w->right->color = kTreeBlack;
            RotateLeft(tree, x->parent);
            break;
        }
        SiteTreeNode* w = x->parent->left;
        if (w->color == kTreeRed) {
            w->color = kTreeBlack;
            x->parent->color = kTreeRed;
            RotateRight(tree, x->parent);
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
            RotateLeft(tree, w);
            w = x->parent->left;
        }
        w->color = x->parent->color;
        x->parent->color = kTreeBlack;
        w->left->color = kTreeBlack;
        RotateRight(tree, x->parent);
        break;
    }
    x->color = kTreeBlack;
}

}  // namespace

// Purpose: Takes one site candidate out of a site tree (T_MAP_WORKER_AGENT
// takes the best one when it orders a building); returns the next one.
SiteTreeNode** __fastcall AI_SiteTree_erase(SiteTree* self, void* /*edx*/, SiteTreeNode** out, SiteTreeNode* where) {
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
        // 0x559a58: y (z's successor) takes z's place.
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
        // 0x5599fe: z had at most one child, x.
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

// Purpose: Frees a subtree of site tree nodes without rebalancing (the
// whole-tree erase).
void __fastcall AI_SiteTree_EraseSubtree(SiteTree* self, void* /*edx*/, SiteTreeNode* node) {
    GameLockit lock;
    while (node != Nil()) {
        self->EraseSubtree(node->right);
        SiteTreeNode* left = node->left;
        msvc6::GameOperatorDelete(node);
        node = left;
    }
}

// Purpose: Links a new site tree node with the value below y (insert has
// found the place) and rebalances the tree.
SiteTreeNode** __fastcall AI_SiteTree_InsertBelow(SiteTree* self, void* /*edx*/, SiteTreeNode** out, SiteTreeNode* x,
                                                  SiteTreeNode* y, const SiteValue* value) {
    GameLockit lock;
    SiteTreeNode* const z = NewNode();
    z->parent = y;
    z->color = kTreeRed;
    z->left = Nil();
    z->right = Nil();
    CopySixBytes(&z->value, value);
    ++self->size;
    if (y == self->head || x != Nil() || value->key < y->value.key) {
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

// Purpose: Steps a site tree iterator back to the previous candidate (from
// the head: to the last one).
void __fastcall AI_SiteTree_iterator_Dec(SiteTreeNode** self, void* /*edx*/) {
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

// Purpose: Steps a site tree iterator on to the next candidate.
void __fastcall AI_SiteTree_iterator_Inc(SiteTreeNode** self, void* /*edx*/) {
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
    if ((*self)->right != parent) {  // (not the head of a one-node tree)
        *self = parent;
    }
}

// Purpose: Gives a site tree its head node (and makes the shared nil node
// on first use); the start of the copy constructor.
void __fastcall AI_SiteTree_Init(SiteTree* self, void* /*edx*/) {
    InitHead(self);
}

// Purpose: Copies a site tree (the area record copy 0x55a440 copies all
// of a record's trees).
SiteTree* __fastcall AI_SiteTree_CopyConstruct(SiteTree* self, void* /*edx*/, const SiteTree* other) {
    self->allocator = other->allocator;
    self->comparator = other->comparator;
    self->multi = other->multi;
    self->Init();
    self->Copy(other);
    return self;
}

// Purpose: Copies another site tree's nodes into this (empty) one.
void __fastcall AI_SiteTree_Copy(SiteTree* self, void* /*edx*/, const SiteTree* other) {
    GameLockit lock;
    SiteTreeNode* root;
    {
        // _Copy(other's root, head) inlined: the root's left spine here.
        SiteTreeNode* parent = self->head;
        SiteTreeNode* node = other->head->parent;
        GameLockit copyLock;
        root = node;
        for (; node != Nil(); node = node->left) {
            const std::uint32_t color = node->color;
            SiteTreeNode* const copy = NewNode();
            copy->color = color;
            if (root == node) {
                root = copy;
            }
            copy->parent = parent;
            copy->right = self->CopySubtree(node->right, copy);
            CopySixBytes(&copy->value, &node->value);
            parent->left = copy;
            parent = copy;
        }
        parent->left = Nil();
    }
    Root(self) = root;
    self->size = other->size;
    if (Root(self) != Nil()) {
        Leftmost(self) = Min(Root(self));
        Rightmost(self) = Max(Root(self));
    } else {
        Leftmost(self) = self->head;
        Rightmost(self) = self->head;
    }
}

// Purpose: Copies a subtree of a site tree below `parent` (recursively for
// the right subtrees); returns the copy's root.
SiteTreeNode* __fastcall AI_SiteTree_CopySubtree(SiteTree* self, void* /*edx*/, SiteTreeNode* node,
                                                 SiteTreeNode* parent) {
    GameLockit lock;
    SiteTreeNode* root = node;
    for (; node != Nil(); node = node->left) {
        const std::uint32_t color = node->color;
        SiteTreeNode* const copy = NewNode();
        copy->parent = parent;
        copy->color = color;
        if (root == node) {
            root = copy;
        }
        copy->right = self->CopySubtree(node->right, copy);
        std::memcpy(&copy->value, &node->value, sizeof(SiteValue));  // (inline dword + word copy)
        parent->left = copy;
        parent = copy;
    }
    parent->left = Nil();
    return root;
}

// Purpose: Takes a site candidate out of an area's site tree for
// T_MAP_WORKER_AGENT's build orders; returns the next one.
SiteTreeNode** __fastcall AI_SiteTree_EraseIterator(SiteTree* self, void* /*edx*/, SiteTreeNode** out,
                                                    SiteTreeNode* where) {
    SiteTreeNode* next;
    self->erase(&next, where);
    *out = next;
    return out;
}

// Purpose: it-- on a site tree iterator (T_MAP_WORKER_AGENT steps back from
// end() to the best candidate).
SiteTreeNode** __fastcall AI_SiteTree_iterator_PostDecrement(SiteTreeNode** self, void* /*edx*/, SiteTreeNode** out,
                                                             std::uint32_t /*unused*/) {
    SiteTreeNode* const old = *self;
    Decrement(self);
    *out = old;
    return out;
}

}  // namespace s3re::game
