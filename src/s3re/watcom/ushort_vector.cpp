// Watcom WCBareVectorBase<unsigned short> constructor (0x00462df0): (n)
// thiscall, ret 4, EAX = this. vtable 0x657404, +4 = 0, +0xc (capacity) =
// n, +0x10 (filled) = 0, +8 (data) = operator new(n * 2) when n is not 0
// (the byte count wraps at 32 bits), else 0; when operator new fails the
// capacity becomes 0. The derived vectors set their own vtable and fields
// afterwards (e.g. DirkPlayer's vector at +0x38: length +0x14 = 0,
// +0x18 = 5, vtable 0x657410). Layout as in ptr_vector.h.

#include "hooks.h"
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

UShortVectorBase* __fastcall WCBareVectorBase_UShort_Construct(UShortVectorBase* self, void* edx, std::uint32_t n);

using UShortVectorConstructFn = decltype(&WCBareVectorBase_UShort_Construct);
S3RE_HOOK(0x00462df0, WCBareVectorBase_UShort_Construct, UShortVectorConstructFn,
          Original_WCBareVectorBase_UShort_Construct, WCBareVectorBase_UShort_Construct);

// Purpose: Sets up an empty Watcom vector of 16-bit values with room for n
// of them (a member of the player setups and of menu objects).
UShortVectorBase* __fastcall WCBareVectorBase_UShort_Construct(UShortVectorBase* self, void* /*edx*/,
                                                               std::uint32_t n) {
    ::new (static_cast<void*>(self)) BareVectorPart<unsigned short>(n);
    return self;
}

}  // namespace s3re::watcom
