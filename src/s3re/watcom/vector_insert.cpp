// Watcom value vectors of plain elements: resize and insertAt (layout in
// vector_base.h). The elements are copied as raw bytes; the library's empty
// error hook 0x59f200 calls are left out.
//
// resize(n) ret 4 (WCBareVectorBase<T>::resize): keep = min(filled, n)
//   (signed); n != 0: a block of n * size bytes from operator new (null:
//   return 0, nothing changed) and the first `keep` elements copied into it
//   (each destination null-checked); n == 0: no block. The old block is
//   freed; data, filled = keep, capacity = n. The WCValOrderedVector
//   version also clamps length to n (unsigned). EAX = 1.
//     0x00499790 WCBareVectorBase<GameChunkDescription> (0x120 bytes)
//     0x00499fb0 WCValOrderedVector<GameChunkDescription> (clamps length)
//     0x00463d30 WCBareVectorBase<unsigned short> (MenuNetThread.cpp's copy; wip/net-r14)
//     0x004731e0 WCValOrderedVector<unsigned short> (clamps length; Net.cpp's copy)
// insertAt(index, const T* value) ret 8 (WCValOrderedVector<T>): an index
//   past the length becomes the length, a negative one 0. A full vector
//   (length == capacity) grows by its step (+0x18; 0: return 0) through the
//   resize above (with the length clamp; operator new failing: return 0).
//   Then at the end: the value copied to element `index` (the address
//   null-checked); else the last element is copied one up (the destination
//   null-checked), elements length-2 down to index one up each, and the
//   value copied to `index`. length and filled grow by one. EAX = 1.
//     0x00428d10 4-byte elements (pointers, ids; shared by 31 callers)
//     0x00499980 GameChunkDescription (0x120 bytes)
//     0x005419f0 Lobby::CGamePlayerStatus (0x18 bytes; WCValSortedVector,
//                small-r9: the same code with the resize inlined)
//     0x004a1000 unsigned short (WCValOrderedVector<unsigned short>, the
//                resize inlined; DirkPlayer's vector at +0x38; wip/net-r14)
// lobby-r16, the vector of Lobby::CGamePlayerStatus (0x18 bytes) that
// CLMGameStatus 0x5ec280 reads (between Dirk\Lobby.cpp and graphicsdata.cpp):
//     0x005f4830 resize (bare: no length clamp)
//     0x005f4740 resize (clamps length)
//     0x005f4610 the checked index (index) ret 4: CheckedIndex (vector_base.h)
//                with the bare resize to 1 inlined; EAX = the index.
// WCValSortedVector<unsigned int>::insert (0x005f3fc0, lobby-r16) (const
//   unsigned* value) ret 4: the index from vtable slot 3 (base_find_with_
//   index (value, 3, &index)) when the length is not 0, else 0; then as
//   insertAt above, growing through PtrVector::resize 0x429a00 (then the
//   length clamped to the new capacity). EAX = 1, or 0 when it can't grow.

#include "watcom/vector_base.h"

#include "game/call.h"
#include "watcom/ptr_vector.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

// Our replacement called here (S3RE_CALL, game/call.h; watcom/ptr_vector.cpp).
struct PtrVector;

namespace {

constexpr std::uint32_t kChunkDescriptionSize = 0x120;
constexpr std::uint32_t kGamePlayerStatusSize = 0x18;
constexpr std::uint32_t kUShortSize = 2;

void CopyElement(std::uint32_t to, std::uint32_t from, std::uint32_t size) {
    std::memmove(reinterpret_cast<void*>(to), reinterpret_cast<const void*>(from), size);
}

// The resize part (also the growth step of insertAt). False when operator
// new returned null.
bool Reallocate(VectorBase* self, std::uint32_t n, std::uint32_t size, bool clampLength) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    std::uint32_t block = 0;
    if (n != 0) {
        block = reinterpret_cast<std::uintptr_t>(msvc6::GameOperatorNew(n * size));
        if (block == 0) {
            return false;
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            const std::uint32_t to = block + static_cast<std::uint32_t>(i) * size;
            if (to != 0) {
                CopyElement(to, self->data + static_cast<std::uint32_t>(i) * size, size);
            }
        }
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(self->data));
    self->data = block;
    self->filled = keep;
    self->capacity = n;
    if (clampLength && self->length > n) {
        self->length = n;
    }
    return true;
}

std::uint32_t InsertAt(VectorBase* self, std::int32_t index, std::uint32_t value, std::uint32_t size) {
    if (index > static_cast<std::int32_t>(self->length)) {
        index = static_cast<std::int32_t>(self->length);
    } else if (index < 0) {
        index = 0;
    }
    if (self->length == self->capacity) {
        if (self->grow == 0) {
            return 0;
        }
        if (!Reallocate(self, self->capacity + self->grow, size, true)) {
            return 0;
        }
    }
    const auto at = static_cast<std::uint32_t>(index);
    if (at == self->length) {
        const std::uint32_t to = self->data + at * size;
        if (to != 0) {
            CopyElement(to, value, size);
        }
    } else {
        const std::uint32_t last = self->data + self->length * size;
        if (last != 0) {
            CopyElement(last, last - size, size);
        }
        for (std::int32_t k = static_cast<std::int32_t>(self->length) - 2; k >= index; --k) {
            const std::uint32_t from = self->data + static_cast<std::uint32_t>(k) * size;
            CopyElement(from + size, from, size);
        }
        CopyElement(self->data + at * size, value, size);
    }
    ++self->length;
    ++self->filled;
    return 1;
}

constexpr std::uint32_t kSlotFindWithIndex = 3;             // WCSortedVectorBase::base_find_with_index
constexpr std::uint32_t kFindInsertPoint = 3;               // its mode, as the insert passes it

}  // namespace

using VectorResizeFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t n);
using InsertAtFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::int32_t index, std::uint32_t value);

// Purpose: Resizes the map file's vector of chunk descriptions (its bare
// part / the ordered vector, which also shortens its length).
std::uint32_t __fastcall ChunkDescriptionBareResize(VectorBase* self, void*, std::uint32_t n) {
    return Reallocate(self, n, kChunkDescriptionSize, false) ? 1 : 0;
}
std::uint32_t __fastcall ChunkDescriptionResize(VectorBase* self, void*, std::uint32_t n) {
    return Reallocate(self, n, kChunkDescriptionSize, true) ? 1 : 0;
}

// Purpose: Inserts a value into a Watcom vector at a position (the UI's
// child and font lists, id lists of the menus and the network; the map
// file's chunk descriptions), growing it by its step when full.
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value) {
    return InsertAt(self, index, value, 4);
}
std::uint32_t __fastcall ChunkDescriptionInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value) {
    return InsertAt(self, index, value, kChunkDescriptionSize);
}

// Purpose: Inserts a player status into the game setup's sorted vector of
// Lobby::CGamePlayerStatus records (Volker\LogicInit.cpp).
std::uint32_t __fastcall GamePlayerStatusInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value) {
    return InsertAt(self, index, value, kGamePlayerStatusSize);
}

// Purpose: Resizes a Watcom vector of 16-bit values (its bare part / the
// ordered vector, which also shortens its length; network and menu ids).
std::uint32_t __fastcall UShortVectorBareResize(VectorBase* self, void*, std::uint32_t n) {
    return Reallocate(self, n, kUShortSize, false) ? 1 : 0;
}
std::uint32_t __fastcall UShortVectorResize(VectorBase* self, void*, std::uint32_t n) {
    return Reallocate(self, n, kUShortSize, true) ? 1 : 0;
}

// Purpose: Inserts a 16-bit value into a Watcom vector (the player setup's
// id list).
std::uint32_t __fastcall UShortVectorInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value) {
    return InsertAt(self, index, value, kUShortSize);
}

// Purpose: Resizes the vector of player states that the lobby's game status
// message carries (its bare part / the ordered vector, which also shortens
// its length).
std::uint32_t __fastcall GamePlayerStatusBareResize(VectorBase* self, void*, std::uint32_t n) {
    return Reallocate(self, n, kGamePlayerStatusSize, false) ? 1 : 0;
}
std::uint32_t __fastcall GamePlayerStatusResize(VectorBase* self, void*, std::uint32_t n) {
    return Reallocate(self, n, kGamePlayerStatusSize, true) ? 1 : 0;
}

// Purpose: The index of an entry of the player state vector: an index
// outside it becomes the nearest valid one, and an empty vector first gets
// one entry.
std::uint32_t __fastcall GamePlayerStatusIndex(VectorBase* self, void*, std::int32_t index) {
    return CheckedIndex(self, index,
                        [&] { return Reallocate(self, 1, kGamePlayerStatusSize, false) ? 1u : 0u; });
}

// Purpose: Inserts a value into a sorted vector of dwords at its place (the
// lobby's id lists read from server messages, 0x5e9b70).
std::uint32_t __fastcall DwordSortedVectorInsert(VectorBase* self, void*, const std::uint32_t* value) {
    std::int32_t index = 0;
    if (self->length != 0) {
        using FindFn = std::uint32_t(__fastcall*)(VectorBase*, void*, const std::uint32_t*, std::uint32_t,
                                                  std::int32_t*);
        reinterpret_cast<const FindFn*>(static_cast<std::uintptr_t>(self->vtable))[kSlotFindWithIndex](
            self, nullptr, value, kFindInsertPoint, &index);
    }
    if (index > static_cast<std::int32_t>(self->length)) {
        index = static_cast<std::int32_t>(self->length);
    } else if (index < 0) {
        index = 0;
    }
    if (self->length == self->capacity) {
        if (self->grow == 0) {
            return 0;
        }
        const std::uint32_t capacity = self->capacity + self->grow;
        if (reinterpret_cast<PtrVector*>(self)->Resize(capacity) == 0) {
            return 0;
        }
        if (self->length > capacity) {
            self->length = capacity;
        }
    }
    const auto at = static_cast<std::uint32_t>(index);
    auto* const slots = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(self->data));
    if (at == self->length) {
        if (slots + at != nullptr) {
            slots[at] = *value;
        }
    } else {
        if (slots + self->length != nullptr) {
            slots[self->length] = slots[self->length - 1];
        }
        for (std::int32_t k = static_cast<std::int32_t>(self->length) - 2; k >= index; --k) {
            slots[k + 1] = slots[k];
        }
        slots[at] = *value;
    }
    ++self->length;
    ++self->filled;
    return 1;
}

S3RE_HOOK(0x005f4830, GamePlayerStatusBareResize, decltype(&GamePlayerStatusBareResize), Original_GamePlayerStatusBareResize,
          GamePlayerStatusBareResize);
S3RE_HOOK(0x005f4740, GamePlayerStatusResize, decltype(&GamePlayerStatusResize), Original_GamePlayerStatusResize, GamePlayerStatusResize);
using VectorIndexFn = decltype(&GamePlayerStatusIndex);
S3RE_HOOK(0x005f4610, GamePlayerStatusIndex, VectorIndexFn, Original_GamePlayerStatusIndex, GamePlayerStatusIndex);
using SortedInsertFn = decltype(&DwordSortedVectorInsert);
S3RE_HOOK(0x005f3fc0, DwordSortedVectorInsert, SortedInsertFn, Original_DwordSortedVectorInsert,
          DwordSortedVectorInsert);
S3RE_HOOK(0x00463d30, UShortVectorBareResize, decltype(&UShortVectorBareResize), Original_UShortVectorBareResize, UShortVectorBareResize);
S3RE_HOOK(0x004731e0, UShortVectorResize, decltype(&UShortVectorResize), Original_UShortVectorResize, UShortVectorResize);
S3RE_HOOK(0x004a1000, UShortVectorInsertAt, decltype(&UShortVectorInsertAt), Original_UShortVectorInsertAt, UShortVectorInsertAt);
S3RE_HOOK(0x00499790, ChunkDescriptionBareResize, decltype(&ChunkDescriptionBareResize), Original_ChunkDescriptionBareResize,
          ChunkDescriptionBareResize);
S3RE_HOOK(0x00499fb0, ChunkDescriptionResize, decltype(&ChunkDescriptionResize), Original_ChunkDescriptionResize, ChunkDescriptionResize);
S3RE_HOOK(0x00428d10, WordVectorInsertAt, decltype(&WordVectorInsertAt), Original_WordVectorInsertAt, WordVectorInsertAt);
S3RE_HOOK(0x00499980, ChunkDescriptionInsertAt, decltype(&ChunkDescriptionInsertAt), Original_ChunkDescriptionInsertAt,
          ChunkDescriptionInsertAt);
S3RE_HOOK(0x005419f0, GamePlayerStatusInsertAt, decltype(&GamePlayerStatusInsertAt), Original_GamePlayerStatusInsertAt,
          GamePlayerStatusInsertAt);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the same random vector twice (own blocks from the game's heap with
// the same contents; capacity 0..6, filled -1..capacity, length 0..capacity,
// grow 0..3, sometimes no block), resized or inserted into by the original
// and by ours; compared: EAX, the fields (data only as null or not) and the
// first max(filled, length) elements of the blocks.
// ---------------------------------------------------------------------------

namespace {

struct Setup {
    VectorBase vector;
    std::vector<std::uint8_t> contents;
    bool block;
};

Setup MakeSetup(test::Rng& rng, std::uint32_t size) {
    Setup s{};
    rng.Fill(&s.vector, sizeof(s.vector));
    s.vector.capacity = rng.Below(7);
    s.vector.filled = rng.Range(-1, static_cast<std::int32_t>(s.vector.capacity));
    s.vector.length = rng.Below(s.vector.capacity + 1);
    s.vector.grow = rng.Chance(1, 5) ? 0 : rng.Below(4);
    s.block = s.vector.capacity != 0 || rng.Chance(1, 2);
    s.contents.resize((s.vector.capacity + 1) * size);
    rng.Fill(s.contents.data(), s.contents.size());
    return s;
}

VectorBase Instantiate(const Setup& s) {
    VectorBase v = s.vector;
    v.data = 0;
    if (s.block) {
        v.data = reinterpret_cast<std::uintptr_t>(msvc6::GameOperatorNew(static_cast<std::uint32_t>(s.contents.size())));
        std::memcpy(reinterpret_cast<void*>(v.data), s.contents.data(), s.contents.size());
    }
    return v;
}

// Compares the vectors and the elements marked in `defined` (a new block's
// elements past the copied ones are heap leftovers, different on each side).
bool SameVectors(test::Context& ctx, VectorBase& a, VectorBase& b, std::uint32_t size,
                 const std::vector<bool>& defined) {
    bool same = S3RE_EXPECT_EQ(a.data == 0, b.data == 0);
    for (std::uint32_t k = 0; same && a.data != 0 && k < defined.size() && k < a.capacity; ++k) {
        if (defined[k]) {
            same = S3RE_EXPECT_MEM_EQ(reinterpret_cast<void*>(a.data + k * size),
                                      reinterpret_cast<void*>(b.data + k * size), size);
        }
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(a.data));
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(b.data));
    a.data = b.data = 0;
    return S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a)) && same;
}

bool CompareResize(test::Context& ctx, VectorResizeFn original, VectorResizeFn candidate, int cases,
                   std::uint32_t size = kChunkDescriptionSize) {
    for (int i = 0; i < cases; ++i) {
        const Setup s = MakeSetup(ctx.rng(), size);
        const std::uint32_t n = ctx.rng().Below(8);
        VectorBase a = Instantiate(s), b = Instantiate(s);
        const std::uint32_t ra = original(&a, nullptr, n);
        const std::uint32_t rb = candidate(&b, nullptr, n);
        // The copied elements (all of the old block when nothing changed).
        std::vector<bool> defined(8);
        for (std::uint32_t k = 0; k < 8; ++k) {
            defined[k] = ra == 0 ? k <= s.vector.capacity : static_cast<std::int32_t>(k) < a.filled;
        }
        if (!S3RE_EXPECT_EQ(ra, rb) || !SameVectors(ctx, a, b, size, defined)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: n %u", i, n);
            return false;
        }
    }
    return true;
}

bool CompareInsert(test::Context& ctx, InsertAtFn original, InsertAtFn candidate, std::uint32_t size, int cases) {
    for (int i = 0; i < cases; ++i) {
        const Setup s = MakeSetup(ctx.rng(), size);
        const std::int32_t index = ctx.rng().Range(-2, 8);
        std::vector<std::uint8_t> value(size);
        ctx.rng().Fill(value.data(), value.size());
        VectorBase a = Instantiate(s), b = Instantiate(s);
        const auto pointer = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(value.data()));
        const std::uint32_t ra = original(&a, nullptr, index, pointer);
        const std::uint32_t rb = candidate(&b, nullptr, index, pointer);
        // Defined elements: the old block's (or after a reallocation the
        // copied ones), then moved one up from the insertion point on.
        std::vector<bool> defined(s.vector.capacity + 8);
        const bool reallocated = a.capacity != s.vector.capacity;
        for (std::size_t k = 0; k < defined.size(); ++k) {
            defined[k] = reallocated ? static_cast<std::int32_t>(k) < s.vector.filled : k <= s.vector.capacity;
        }
        if (ra != 0) {
            std::int32_t at = index > static_cast<std::int32_t>(s.vector.length)
                                  ? static_cast<std::int32_t>(s.vector.length) : index < 0 ? 0 : index;
            for (std::int32_t k = static_cast<std::int32_t>(s.vector.length); k > at; --k) {
                defined[k] = defined[k - 1];
            }
            defined[at] = true;
        }
        if (!S3RE_EXPECT_EQ(ra, rb) || !SameVectors(ctx, a, b, size, defined)) {
            ctx.Fail(__FILE__, __LINE__, "  size 0x%x case %d: index %d", size, i, index);
            return false;
        }
    }
    return true;
}

// The vtable of the test vectors: slot 1 (length changed) and slot 3
// (base_find_with_index: writes g_findIndex) record their calls.
std::vector<std::uint32_t> g_calls;
std::int32_t g_findIndex = 0;
VectorBase* g_vectorAt = 0;

std::uint32_t __fastcall RecordLengthChanged(VectorBase* self, void*, std::uint32_t argument) {
    g_calls.insert(g_calls.end(), {1, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self) - reinterpret_cast<std::uintptr_t>(g_vectorAt)),
                                   argument, self->length});
    return 0x5eed;
}
std::uint32_t __fastcall RecordFind(VectorBase* self, void*, const std::uint32_t* value, std::uint32_t mode,
                                    std::int32_t* index) {
    g_calls.insert(g_calls.end(), {3, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self) - reinterpret_cast<std::uintptr_t>(g_vectorAt)),
                                   *value, mode, static_cast<std::uint32_t>(*index)});
    *index = g_findIndex;
    return 0x5eed;
}
const void* const kTestVtable[4] = {nullptr, reinterpret_cast<const void*>(&RecordLengthChanged), nullptr,
                                    reinterpret_cast<const void*>(&RecordFind)};

Setup MakeVirtualSetup(test::Rng& rng, std::uint32_t size) {
    Setup s = MakeSetup(rng, size);
    s.vector.vtable = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(kTestVtable));
    if (rng.Chance(1, 2)) {
        s.vector.length = 0;
    }
    return s;
}

bool CompareIndex(test::Context& ctx, VectorIndexFn original, VectorIndexFn candidate, int cases) {
    for (int i = 0; i < cases; ++i) {
        Setup s = MakeVirtualSetup(ctx.rng(), kGamePlayerStatusSize);
        if (ctx.rng().Chance(1, 2)) {
            s.vector.capacity = 0;  // the inlined resize to 1
            s.vector.filled = ctx.rng().Range(-1, s.block ? 1 : 0);
        }
        const std::int32_t index = ctx.rng().Chance(4, 5) ? ctx.rng().Range(-3, 8)
                                                           : static_cast<std::int32_t>(ctx.rng().Next32());
        VectorBase a = Instantiate(s), b = Instantiate(s);
        g_calls.clear();
        g_vectorAt = reinterpret_cast<VectorBase*>(&a);
        const std::uint32_t ra = original(&a, nullptr, index);
        const std::vector<std::uint32_t> callsA = g_calls;
        g_calls.clear();
        g_vectorAt = reinterpret_cast<VectorBase*>(&b);
        const std::uint32_t rb = candidate(&b, nullptr, index);
        std::vector<bool> defined(8);
        const bool reallocated = a.capacity != s.vector.capacity;
        for (std::uint32_t k = 0; k < 8; ++k) {
            defined[k] = reallocated ? static_cast<std::int32_t>(k) < a.filled : k <= s.vector.capacity;
        }
        if (!S3RE_EXPECT_EQ(ra, rb) || !S3RE_EXPECT(callsA == g_calls) ||
            !SameVectors(ctx, a, b, kGamePlayerStatusSize, defined)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: index %d", i, index);
            return false;
        }
    }
    return true;
}

bool CompareSortedInsert(test::Context& ctx, SortedInsertFn original, SortedInsertFn candidate, int cases) {
    for (int i = 0; i < cases; ++i) {
        const Setup s = MakeVirtualSetup(ctx.rng(), 4);
        g_findIndex = ctx.rng().Chance(4, 5) ? ctx.rng().Range(-2, 8) : static_cast<std::int32_t>(ctx.rng().Next32());
        const std::uint32_t value = ctx.rng().Next32();
        VectorBase a = Instantiate(s), b = Instantiate(s);
        g_calls.clear();
        g_vectorAt = reinterpret_cast<VectorBase*>(&a);
        const std::uint32_t ra = original(&a, nullptr, &value);
        const std::vector<std::uint32_t> callsA = g_calls;
        g_calls.clear();
        g_vectorAt = reinterpret_cast<VectorBase*>(&b);
        const std::uint32_t rb = candidate(&b, nullptr, &value);
        std::vector<bool> defined(s.vector.capacity + 8);
        const bool reallocated = a.capacity != s.vector.capacity;
        for (std::size_t k = 0; k < defined.size(); ++k) {
            defined[k] = reallocated ? static_cast<std::int32_t>(k) < s.vector.filled : k <= s.vector.capacity;
        }
        if (ra != 0) {
            const std::int32_t found = s.vector.length != 0 ? g_findIndex : 0;
            const std::int32_t at = found > static_cast<std::int32_t>(s.vector.length)
                                        ? static_cast<std::int32_t>(s.vector.length) : found < 0 ? 0 : found;
            for (std::int32_t k = static_cast<std::int32_t>(s.vector.length); k > at; --k) {
                defined[k] = defined[k - 1];
            }
            defined[at] = true;
        }
        if (!S3RE_EXPECT_EQ(ra, rb) || !S3RE_EXPECT(callsA == g_calls) || !SameVectors(ctx, a, b, 4, defined)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: found %d", i, g_findIndex);
            return false;
        }
    }
    return true;
}

// Wrong: the sorted insert ignores a found index past the end.
std::uint32_t __fastcall WrongSortedInsert(VectorBase* self, void* edx, const std::uint32_t* value) {
    if (self->length != 0 && g_findIndex > static_cast<std::int32_t>(self->length)) {
        return 0;
    }
    return DwordSortedVectorInsert(self, edx, value);
}
// Wrong: the index check returns length for a too-large index.
std::uint32_t __fastcall WrongIndex(VectorBase* self, void* edx, std::int32_t index) {
    if (self->length != 0 && index > static_cast<std::int32_t>(self->length)) {
        return self->length;
    }
    return GamePlayerStatusIndex(self, edx, index);
}

// Wrong: a negative index is used as the length.
std::uint32_t __fastcall WrongInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value) {
    return InsertAt(self, index < 0 ? static_cast<std::int32_t>(self->length) : index, value, 4);
}
// Wrong: the bare resize clamps the length too.
std::uint32_t __fastcall WrongBareResize(VectorBase* self, void* edx, std::uint32_t n) {
    return ChunkDescriptionResize(self, edx, n);
}

}  // namespace

S3RE_TEST(WatcomVectorInsertResize_MatchOriginal) {
    CompareResize(ctx, Original_ChunkDescriptionBareResize, &ChunkDescriptionBareResize, 1000) &&
        CompareResize(ctx, Original_ChunkDescriptionResize, &ChunkDescriptionResize, 1000) &&
        CompareInsert(ctx, Original_WordVectorInsertAt, &WordVectorInsertAt, 4, 2000) &&
        CompareInsert(ctx, Original_ChunkDescriptionInsertAt, &ChunkDescriptionInsertAt, kChunkDescriptionSize, 1000) &&
        CompareInsert(ctx, Original_GamePlayerStatusInsertAt, &GamePlayerStatusInsertAt, kGamePlayerStatusSize, 1500);
}

S3RE_TEST(WatcomLobbyVectors_MatchOriginal) {
    CompareResize(ctx, Original_GamePlayerStatusBareResize, &GamePlayerStatusBareResize, 1000,
                  kGamePlayerStatusSize) &&
        CompareResize(ctx, Original_GamePlayerStatusResize, &GamePlayerStatusResize, 1000, kGamePlayerStatusSize) &&
        CompareIndex(ctx, Original_GamePlayerStatusIndex, &GamePlayerStatusIndex, 3000) &&
        CompareSortedInsert(ctx, Original_DwordSortedVectorInsert, &DwordSortedVectorInsert, 3000);
}

S3RE_TEST(WatcomLobbyVectors_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareResize(probe, Original_GamePlayerStatusBareResize, &GamePlayerStatusResize, 300, kGamePlayerStatusSize);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareIndex(probe, Original_GamePlayerStatusIndex, &WrongIndex, 300);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareSortedInsert(probe, Original_DwordSortedVectorInsert, &WrongSortedInsert, 300);
        S3RE_EXPECT(probe.failures() > 0);
    }
}

S3RE_TEST(WatcomUShortVectorInsertResize_MatchOriginal) {
    CompareResize(ctx, Original_UShortVectorBareResize, &UShortVectorBareResize, 1000, kUShortSize) &&
        CompareResize(ctx, Original_UShortVectorResize, &UShortVectorResize, 1000, kUShortSize) &&
        CompareInsert(ctx, Original_UShortVectorInsertAt, &UShortVectorInsertAt, kUShortSize, 2000);
}

S3RE_TEST(WatcomUShortVectorInsertResize_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareResize(probe, Original_UShortVectorBareResize, &UShortVectorResize, 300, kUShortSize);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareInsert(probe, Original_UShortVectorInsertAt, &WordVectorInsertAt, kUShortSize, 300);
        S3RE_EXPECT(probe.failures() > 0);
    }
}

S3RE_TEST(WatcomVectorInsertResize_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareInsert(probe, Original_WordVectorInsertAt, &WrongInsertAt, 4, 200);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareResize(probe, Original_ChunkDescriptionBareResize, &WrongBareResize, 200);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
