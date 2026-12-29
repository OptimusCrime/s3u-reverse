// Constructors and destructors of the vectors of numbers and strings: int,
// unsigned int, String. What they do: watcom/vector_lifetime.h.
//
// Destructors of vectors with trivially destructible elements (their
// WCBareVectorBase<T>, and the class where another one is known):
//   0x004143b0 kWCBareVectorBase_int                    WCValSortedVector<int>
//   0x00437570 kWCBareVectorBase_int                    WCValOrderedVector<int>
//   0x0044caa0 kWCBareVectorBase_uint                   WCValOrderedVector<unsigned int>
//   0x00457a10 kWCBareVectorBase_uint                   WCValSortedVector<unsigned int>
//   0x00466190 kWCBareVectorBase_uint                   WCBareVectorBase<unsigned int>
//   0x004145f0 kWCBareVectorBase_int                        (wip/watcom-r6)
//   0x0042f8c0 kWCBareVectorBase_int                        (wip/watcom-r6)
//   0x00499630 kWCBareVectorBase_int                        (wip/watcom-r6)
//   0x005de270 kWCBareVectorBase_uint                       (wip/watcom-r6)
//   0x005de2d0 kWCBareVectorBase_uint                       (wip/watcom-r6)
// (capacity, grow) constructors; element size, T, class:
//   0x00437630 4  int                   WCOrderedVectorBase_int
//   0x0044ce10 4  uint                  WCVectorBase_uint
//   0x00466110 4  uint                  WCOrderedVectorBase_uint
//   0x00457ea0 16  String                WCOrderedVectorBase_String
//   0x00414410 4  int                   WCSortedVectorBase_int
//   0x00609f50 4  uint                  WCSortedVectorBase_uint
//   0x00414510 16  String                WCVectorBase_String
//   0x004993f0 16  String                WCSortedVectorBase_String
//   0x005fda00 16  String                WCValOrderedVector_String
// (capacity) constructors, the bare part only; element size, T:
//   0x00428c10 16  String
//   0x005de130 4  uint
// Copy constructors; class, vtable:
//   0x005f3cc0 WCValSortedVector<unsigned int>   0x6571b8
//   0x005f3e40 WCValOrderedVector<unsigned int>  0x656d44

#include "game/vtables.h"
#include "hooks.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>
#include <cstring>

namespace s3re::watcom {

// Purpose: Destructors of the vectors of numbers: free the element block.
std::uint32_t __fastcall VectorDestructor_4143b0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<int>>(self);
}
std::uint32_t __fastcall VectorDestructor_437570(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<int>>(self);
}
std::uint32_t __fastcall VectorDestructor_44caa0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<unsigned int>>(self);
}
std::uint32_t __fastcall VectorDestructor_457a10(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<unsigned int>>(self);
}
std::uint32_t __fastcall VectorDestructor_466190(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<unsigned int>>(self);
}
std::uint32_t __fastcall VectorDestructor_4145f0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<int>>(self);
}
std::uint32_t __fastcall VectorDestructor_42f8c0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<int>>(self);
}
std::uint32_t __fastcall VectorDestructor_499630(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<int>>(self);
}
std::uint32_t __fastcall VectorDestructor_5de270(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<unsigned int>>(self);
}
std::uint32_t __fastcall VectorDestructor_5de2d0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<unsigned int>>(self);
}

// Purpose: Constructors of the vectors of numbers and strings, with room for
// `capacity` elements and a growth step (all but 0x5fda00: of the abstract
// bases, whose vtables they leave).
VectorBase* __fastcall VectorConstructor_437630(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValOrderedVector<int>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_int);
    return self;
}
VectorBase* __fastcall VectorConstructor_44ce10(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValOrderedVector<unsigned int>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_uint);
    return self;
}
VectorBase* __fastcall VectorConstructor_466110(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValOrderedVector<unsigned int>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_uint);
    return self;
}
VectorBase* __fastcall VectorConstructor_457ea0(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValOrderedVector<msvc6::String>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_String);
    return self;
}
VectorBase* __fastcall VectorConstructor_414410(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValSortedVector<int>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCSortedVectorBase_int);
    return self;
}
VectorBase* __fastcall VectorConstructor_609f50(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValSortedVector<unsigned int>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCSortedVectorBase_uint);
    return self;
}
VectorBase* __fastcall VectorConstructor_414510(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValOrderedVector<msvc6::String>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_String);
    return self;
}
VectorBase* __fastcall VectorConstructor_4993f0(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValSortedVector<msvc6::String>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCSortedVectorBase_String);
    return self;
}
VectorBase* __fastcall VectorConstructor_5fda00(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVectorOf<WCValOrderedVector<msvc6::String>>(self, capacity, grow);
}

// Purpose: Constructors of the bare part of the vectors of numbers and
// strings; the derived constructors inlined around them set the rest.
VectorBase* __fastcall BareVectorConstructor_428c10(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVectorOf<msvc6::String>(self, capacity);
}
VectorBase* __fastcall BareVectorConstructor_5de130(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVectorOf<unsigned int>(self, capacity);
}

using CopyConstructorFn = VectorBase*(__fastcall*)(VectorBase* self, void* edx, const VectorBase* from);

// Purpose: Copy constructors of the lobby's vectors of ids.
VectorBase* __fastcall VectorCopy_5f3cc0(VectorBase* self, void*, const VectorBase* from) {
    return CopyConstructVectorOf<WCValSortedVector<unsigned int>>(self, from);
}
VectorBase* __fastcall VectorCopy_5f3e40(VectorBase* self, void*, const VectorBase* from) {
    return CopyConstructVectorOf<WCValOrderedVector<unsigned int>>(self, from);
}

S3RE_HOOK(0x004143b0, VectorDestructor_4143b0, decltype(&VectorDestructor_4143b0), Original_VectorDestructor_4143b0,
          VectorDestructor_4143b0);
S3RE_HOOK(0x00437570, VectorDestructor_437570, decltype(&VectorDestructor_437570), Original_VectorDestructor_437570,
          VectorDestructor_437570);
S3RE_HOOK(0x0044caa0, VectorDestructor_44caa0, decltype(&VectorDestructor_44caa0), Original_VectorDestructor_44caa0,
          VectorDestructor_44caa0);
S3RE_HOOK(0x00457a10, VectorDestructor_457a10, decltype(&VectorDestructor_457a10), Original_VectorDestructor_457a10,
          VectorDestructor_457a10);
S3RE_HOOK(0x00466190, VectorDestructor_466190, decltype(&VectorDestructor_466190), Original_VectorDestructor_466190,
          VectorDestructor_466190);
S3RE_HOOK(0x004145f0, VectorDestructor_4145f0, decltype(&VectorDestructor_4145f0), Original_VectorDestructor_4145f0,
          VectorDestructor_4145f0);
S3RE_HOOK(0x0042f8c0, VectorDestructor_42f8c0, decltype(&VectorDestructor_42f8c0), Original_VectorDestructor_42f8c0,
          VectorDestructor_42f8c0);
S3RE_HOOK(0x00499630, VectorDestructor_499630, decltype(&VectorDestructor_499630), Original_VectorDestructor_499630,
          VectorDestructor_499630);
S3RE_HOOK(0x005de270, VectorDestructor_5de270, decltype(&VectorDestructor_5de270), Original_VectorDestructor_5de270,
          VectorDestructor_5de270);
S3RE_HOOK(0x005de2d0, VectorDestructor_5de2d0, decltype(&VectorDestructor_5de2d0), Original_VectorDestructor_5de2d0,
          VectorDestructor_5de2d0);
S3RE_HOOK(0x00437630, VectorConstructor_437630, decltype(&VectorConstructor_437630), Original_VectorConstructor_437630,
          VectorConstructor_437630);
S3RE_HOOK(0x0044ce10, VectorConstructor_44ce10, decltype(&VectorConstructor_44ce10), Original_VectorConstructor_44ce10,
          VectorConstructor_44ce10);
S3RE_HOOK(0x00466110, VectorConstructor_466110, decltype(&VectorConstructor_466110), Original_VectorConstructor_466110,
          VectorConstructor_466110);
S3RE_HOOK(0x00457ea0, VectorConstructor_457ea0, decltype(&VectorConstructor_457ea0), Original_VectorConstructor_457ea0,
          VectorConstructor_457ea0);
S3RE_HOOK(0x00414410, VectorConstructor_414410, decltype(&VectorConstructor_414410), Original_VectorConstructor_414410,
          VectorConstructor_414410);
S3RE_HOOK(0x00609f50, VectorConstructor_609f50, decltype(&VectorConstructor_609f50), Original_VectorConstructor_609f50,
          VectorConstructor_609f50);
S3RE_HOOK(0x00414510, VectorConstructor_414510, decltype(&VectorConstructor_414510), Original_VectorConstructor_414510,
          VectorConstructor_414510);
S3RE_HOOK(0x004993f0, VectorConstructor_4993f0, decltype(&VectorConstructor_4993f0), Original_VectorConstructor_4993f0,
          VectorConstructor_4993f0);
S3RE_HOOK(0x005fda00, VectorConstructor_5fda00, decltype(&VectorConstructor_5fda00), Original_VectorConstructor_5fda00,
          VectorConstructor_5fda00);
S3RE_HOOK(0x00428c10, BareVectorConstructor_428c10, decltype(&BareVectorConstructor_428c10),
          Original_BareVectorConstructor_428c10,
          BareVectorConstructor_428c10);
S3RE_HOOK(0x005de130, BareVectorConstructor_5de130, decltype(&BareVectorConstructor_5de130),
          Original_BareVectorConstructor_5de130,
          BareVectorConstructor_5de130);
S3RE_HOOK(0x005f3cc0, VectorCopy_5f3cc0, decltype(&VectorCopy_5f3cc0), Original_VectorCopy_5f3cc0, VectorCopy_5f3cc0);
S3RE_HOOK(0x005f3e40, VectorCopy_5f3e40, decltype(&VectorCopy_5f3e40), Original_VectorCopy_5f3e40, VectorCopy_5f3e40);

}  // namespace s3re::watcom
