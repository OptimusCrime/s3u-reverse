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

#include "registration.h"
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

}  // namespace

}  // namespace s3re::watcom
