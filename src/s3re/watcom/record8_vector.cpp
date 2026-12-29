// The index fix of a Watcom WCValOrderedVector with 8-byte plain elements
// (wip/net-r16; Dirk\Net.cpp's code range; used by Net_sub_471a60 on the
// net thread's sync list and by DirectX::CDirectPlay::GetPlayers on the
// player list at CDirectPlay +0x10). Layout in vector_base.h. thiscall.
//
// Record8Vector_FixIndex (0x004729a0; was Net_sub_4729a0): (index) ret 4:
//   an index in 0..length-1 is returned as it is; a non-empty vector clamps
//   it (below 0: 0, else length - 1). An empty one without capacity first
//   gets room for one element (the inlined resize(1): operator new(8), the
//   kept elements, min(filled, 1), copied as two dwords, the old block
//   freed, filled = kept, capacity 1; on failure 0 is returned at once);
//   then vtable slot 1 (0) (the "length changed" call), length = 1, and 0
//   is returned. The resize's clamp of a length above 1 is dead (the length
//   was 0). The library's empty error hook 0x59f200 calls are left out (as
//   in the other vectors, lobby_record_vectors.cpp).

#include "watcom/vector_base.h"

#include "hooks.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

namespace {

// An element: two dwords, copied one by one.
struct Record8 {
    std::uint32_t words[2];
};
static_assert(sizeof(Record8) == 8);

// resize(1) of an empty vector, inlined: false when operator new fails.
bool MakeRoomForOne(VectorBase* self) {
    const std::int32_t keep = self->filled < 1 ? self->filled : 1;
    Record8* const block = static_cast<Record8*>(msvc6::GameOperatorNew(sizeof(Record8)));
    if (block == nullptr) {
        return false;
    }
    for (std::int32_t i = 0; i < keep; ++i) {
        Record8* const to = block + i;
        if (to != nullptr) {
            const Record8* const from = static_cast<const Record8*>(self->data) + i;
            to->words[0] = from->words[0];
            to->words[1] = from->words[1];
        }
    }
    msvc6::GameOperatorDelete(self->data);
    self->filled = keep;
    self->data = block;
    self->capacity = 1;
    return true;
}

void LengthChanged(VectorBase* self) {
    self->LengthChanged();
}

}  // namespace

std::uint32_t __fastcall Record8Vector_FixIndex(VectorBase* self, void* edx, std::uint32_t index);
using Record8FixIndexFn = decltype(&Record8Vector_FixIndex);

S3RE_HOOK(0x004729a0, Record8Vector_FixIndex, Record8FixIndexFn, Original_Record8Vector_FixIndex,
          Record8Vector_FixIndex);

// Purpose: Clamps an index into a vector of 8-byte records (the DirectPlay
// player list, the net thread's sync list), making room for one record
// when the vector is empty.
std::uint32_t __fastcall Record8Vector_FixIndex(VectorBase* self, void*, std::uint32_t index) {
    const auto signedIndex = static_cast<std::int32_t>(index);
    const std::uint32_t length = self->length;
    const auto last = static_cast<std::int32_t>(length - 1);
    if (signedIndex >= 0 && signedIndex <= last) {
        return index;
    }
    if (length != 0) {
        return signedIndex < 0 ? 0 : static_cast<std::uint32_t>(last);
    }
    if (self->capacity == 0 && !MakeRoomForOne(self)) {
        return 0;
    }
    LengthChanged(self);
    self->length = 1;
    return 0;
}

}  // namespace s3re::watcom
