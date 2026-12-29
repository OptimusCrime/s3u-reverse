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

#include "common/word_size.h"
#include "watcom/vector_base.h"

#include "game/call.h"
#include "watcom/ptr_vector.h"
#include "hooks.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

namespace {

constexpr std::uint32_t kChunkDescriptionSize = 0x120;
constexpr std::uint32_t kGamePlayerStatusSize = 0x18;
constexpr std::uint32_t kUShortSize = 2;

void CopyElement(void* to, const void* from, std::uint32_t size) {
    std::memmove(to, from, size);
}

// The resize part (also the growth step of insertAt). False when operator
// new returned null.
bool Reallocate(VectorBase* self, std::uint32_t n, std::uint32_t size, bool clampLength) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    std::uint8_t* block = nullptr;
    if (n != 0) {
        block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(n * size));
        if (block == nullptr) {
            return false;
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            std::uint8_t* const to = block + static_cast<std::uint32_t>(i) * size;
            if (to != nullptr) {
                CopyElement(to, self->BytesAt(static_cast<std::uint32_t>(i), size), size);
            }
        }
    }
    msvc6::GameOperatorDelete(self->data);
    self->data = block;
    self->filled = keep;
    self->capacity = n;
    if (clampLength && self->length > n) {
        self->length = n;
    }
    return true;
}

// (source: the element to insert.)
std::uint32_t InsertAt(VectorBase* self, std::int32_t index, const void* source, std::uint32_t size) {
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
        std::uint8_t* const to = self->BytesAt(at, size);
        if (to != nullptr) {
            CopyElement(to, source, size);
        }
    } else {
        std::uint8_t* const last = self->BytesAt(self->length, size);
        if (last != nullptr) {
            CopyElement(last, last - size, size);
        }
        for (std::int32_t k = static_cast<std::int32_t>(self->length) - 2; k >= index; --k) {
            std::uint8_t* const from = self->BytesAt(static_cast<std::uint32_t>(k), size);
            CopyElement(from + size, from, size);
        }
        CopyElement(self->BytesAt(at, size), source, size);
    }
    ++self->length;
    ++self->filled;
    return 1;
}

constexpr std::uint32_t kFindInsertPoint = 3;               // its mode, as the insert passes it

}  // namespace

using VectorResizeFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t n);
using InsertAtFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::int32_t index, const void* value);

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
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, const void* value) {
    return InsertAt(self, index, value, 4);
}
std::uint32_t __fastcall ChunkDescriptionInsertAt(VectorBase* self, void*, std::int32_t index, const void* value) {
    return InsertAt(self, index, value, kChunkDescriptionSize);
}

std::uint32_t __fastcall ResizePointers(PtrVector* self, void*, std::uint32_t n) {
    return Reallocate(static_cast<VectorBase*>(self), n, sizeof(void*), false) ? 1 : 0;
}
std::uint32_t InsertPointerAt(VectorBase* self, std::int32_t index, const void* value) {
    return InsertAt(self, index, value, sizeof(void*));
}
std::uint32_t PointerIndex(VectorBase* self, std::int32_t index) {
    return CheckedIndex(self, index, [&] { return ResizePointers(self, nullptr, 1); });
}

// Purpose: Inserts a player status into the game setup's sorted vector of
// Lobby::CGamePlayerStatus records (Volker\LogicInit.cpp).
std::uint32_t __fastcall GamePlayerStatusInsertAt(VectorBase* self, void*, std::int32_t index, const void* value) {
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
std::uint32_t __fastcall UShortVectorInsertAt(VectorBase* self, void*, std::int32_t index, const void* value) {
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
        self->Find(value, kFindInsertPoint, &index);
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
        if (self->Resize(capacity) == 0) {
            return 0;
        }
        if (self->length > capacity) {
            self->length = capacity;
        }
    }
    const auto at = static_cast<std::uint32_t>(index);
    auto* const slots = static_cast<std::uint32_t*>(self->data);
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

}  // namespace s3re::watcom
