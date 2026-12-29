// Watcom WCBareVectorBase<unsigned short> constructor (0x00462df0): (n)
// thiscall, ret 4, EAX = this. vtable 0x657404, +4 = 0, +0xc (capacity) =
// n, +0x10 (filled) = 0, +8 (data) = operator new(n * 2) when n is not 0
// (the byte count wraps at 32 bits), else 0; when operator new fails the
// capacity becomes 0. The derived vectors set their own vtable and fields
// afterwards (e.g. DirkPlayer's vector at +0x38: length +0x14 = 0,
// +0x18 = 5, vtable 0x657410). Layout as in ptr_vector.h.

#include "registration.h"
#include "msvc6/game_heap.h"
#include "watcom/bare_vector.h"

#include <cstdint>
#include <cstring>
#include <new>

namespace s3re::watcom {

struct UShortVectorBase {
    std::uintptr_t vtable;
    std::uint32_t unk04;
    std::uint16_t* data;
    std::uint32_t capacity;
    std::int32_t filled;
};
static_assert(sizeof(UShortVectorBase) == sizeof(BareVectorPart<unsigned short>));

}  // namespace s3re::watcom
