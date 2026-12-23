// Constructors and destructors of the network thread's vectors: request,
// announce, acknowledge and execute types (by pointer), ids. What they do:
// watcom/vector_lifetime.h.
//
// Destructors of vectors with trivially destructible elements (their
// WCBareVectorBase<T>, and the class where another one is known):
//   0x004721c0 kWCBareVectorBase_voidp                  WCPtrSortedVector<CExecuteType>
//   0x00472240 kWCBareVectorBase_voidp                  WCPtrOrderedVector<CRequestType>
//   0x004722e0 kWCBareVectorBase_voidp                  WCPtrSortedVector<CAnnounceType>
//   0x00472360 kWCBareVectorBase_voidp                  WCPtrOrderedVector<CAcknowledgeType>
//   0x00472440 kWCBareVectorBase_ulong                  WCValSortedVector<unsigned long>
//   0x00472660 kWCBareVectorBase_voidp                  WCBareVectorBase<void*>
//   0x00472bb0 kWCBareVectorBase_voidp                  WCBareVectorBase<void*>
//   0x00472c10 kWCBareVectorBase_voidp                  WCBareVectorBase<void*>
//   0x00472e00 kWCBareVectorBase_voidp                  WCBareVectorBase<void*>
//   0x00473000 kWCBareVectorBase_ulong                  WCBareVectorBase<unsigned long>
//   0x00473060 kWCBareVectorBase_ulong                  WCBareVectorBase<unsigned long>
//   0x00473290 kWCBareVectorBase_voidp                  the pair <key, WCPtrSortedVector<CExecuteType>>
// (capacity, grow) constructors; element size, T, class:
//   0x00472700 4  ulong                 WCSortedVectorBase_ulong
//   0x004727a0 4  voidp                 WCOrderedVectorBase_voidp
//   0x004728a0 4  voidp                 WCPtrSortedVector_CExecuteType
//   0x00472920 4  ulong                 WCVectorBase_ulong

#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"
#include "watcom/skip_list.h"
#include "watcom/vector_lifetime.h"
#include "watcom/vector_lifetime_test_support.h"

#include <cstdint>

namespace s3re::watcom {

using game::net::CAcknowledgeType;
using game::net::CAnnounceType;
using game::net::CExecuteType;
using game::net::CRequestType;

// Purpose: Destructors of the network thread's vectors of ids and request
// types: free the element block.
std::uint32_t __fastcall VectorDestructor_4721c0(VectorBase* self, void*) {
    return DestroyVectorOf<WCPtrSortedVector<CExecuteType>>(self);
}
std::uint32_t __fastcall VectorDestructor_472240(VectorBase* self, void*) {
    return DestroyVectorOf<WCPtrOrderedVector<CRequestType>>(self);
}
std::uint32_t __fastcall VectorDestructor_4722e0(VectorBase* self, void*) {
    return DestroyVectorOf<WCPtrSortedVector<CAnnounceType>>(self);
}
std::uint32_t __fastcall VectorDestructor_472360(VectorBase* self, void*) {
    return DestroyVectorOf<WCPtrOrderedVector<CAcknowledgeType>>(self);
}
std::uint32_t __fastcall VectorDestructor_472440(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<unsigned long>>(self);
}
std::uint32_t __fastcall VectorDestructor_472660(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<void*>>(self);
}
std::uint32_t __fastcall VectorDestructor_472bb0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<void*>>(self);
}
std::uint32_t __fastcall VectorDestructor_472c10(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<void*>>(self);
}
std::uint32_t __fastcall VectorDestructor_472e00(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<void*>>(self);
}
std::uint32_t __fastcall VectorDestructor_473000(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<unsigned long>>(self);
}
std::uint32_t __fastcall VectorDestructor_473060(VectorBase* self, void*) {
    return DestroyVectorOf<WCValSortedVector<unsigned long>>(self);
}
// The network's request-table pairs <key, WCPtrSortedVector<CExecuteType>>:
// the pair's destructor destroys the vector at +4.
std::uint32_t __fastcall VectorDestructor_473290(s3re::watcom::KeyValue<s3re::watcom::VectorBase>* self, void*) {
    return DestroyVectorOf<WCPtrSortedVector<CExecuteType>>(&self->value);
}

// Purpose: Constructors of the network thread's vectors, with room for
// `capacity` elements and a growth step (all but 0x4728a0: of an abstract
// base, whose vtable they leave).
VectorBase* __fastcall VectorConstructor_472700(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValSortedVector<unsigned long>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCSortedVectorBase_ulong);
    return self;
}
VectorBase* __fastcall VectorConstructor_4727a0(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValOrderedVector<void*>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCOrderedVectorBase_voidp);
    return self;
}
VectorBase* __fastcall VectorConstructor_4728a0(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVectorOf<WCPtrSortedVector<CExecuteType>>(self, capacity, grow);
}
VectorBase* __fastcall VectorConstructor_472920(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValSortedVector<unsigned long>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_ulong);
    return self;
}

S3RE_HOOK(0x004721c0, VectorDestructor_4721c0, decltype(&VectorDestructor_4721c0), Original_VectorDestructor_4721c0,
          VectorDestructor_4721c0);
S3RE_HOOK(0x00472240, VectorDestructor_472240, decltype(&VectorDestructor_472240), Original_VectorDestructor_472240,
          VectorDestructor_472240);
S3RE_HOOK(0x004722e0, VectorDestructor_4722e0, decltype(&VectorDestructor_4722e0), Original_VectorDestructor_4722e0,
          VectorDestructor_4722e0);
S3RE_HOOK(0x00472360, VectorDestructor_472360, decltype(&VectorDestructor_472360), Original_VectorDestructor_472360,
          VectorDestructor_472360);
S3RE_HOOK(0x00472440, VectorDestructor_472440, decltype(&VectorDestructor_472440), Original_VectorDestructor_472440,
          VectorDestructor_472440);
S3RE_HOOK(0x00472660, VectorDestructor_472660, decltype(&VectorDestructor_472660), Original_VectorDestructor_472660,
          VectorDestructor_472660);
S3RE_HOOK(0x00472bb0, VectorDestructor_472bb0, decltype(&VectorDestructor_472bb0), Original_VectorDestructor_472bb0,
          VectorDestructor_472bb0);
S3RE_HOOK(0x00472c10, VectorDestructor_472c10, decltype(&VectorDestructor_472c10), Original_VectorDestructor_472c10,
          VectorDestructor_472c10);
S3RE_HOOK(0x00472e00, VectorDestructor_472e00, decltype(&VectorDestructor_472e00), Original_VectorDestructor_472e00,
          VectorDestructor_472e00);
S3RE_HOOK(0x00473000, VectorDestructor_473000, decltype(&VectorDestructor_473000), Original_VectorDestructor_473000,
          VectorDestructor_473000);
S3RE_HOOK(0x00473060, VectorDestructor_473060, decltype(&VectorDestructor_473060), Original_VectorDestructor_473060,
          VectorDestructor_473060);
S3RE_HOOK(0x00473290, VectorDestructor_473290, decltype(&VectorDestructor_473290), Original_VectorDestructor_473290,
          VectorDestructor_473290);
S3RE_HOOK(0x00472700, VectorConstructor_472700, decltype(&VectorConstructor_472700), Original_VectorConstructor_472700,
          VectorConstructor_472700);
S3RE_HOOK(0x004727a0, VectorConstructor_4727a0, decltype(&VectorConstructor_4727a0), Original_VectorConstructor_4727a0,
          VectorConstructor_4727a0);
S3RE_HOOK(0x004728a0, VectorConstructor_4728a0, decltype(&VectorConstructor_4728a0), Original_VectorConstructor_4728a0,
          VectorConstructor_4728a0);
S3RE_HOOK(0x00472920, VectorConstructor_472920, decltype(&VectorConstructor_472920), Original_VectorConstructor_472920,
          VectorConstructor_472920);

#if S3RE_WITH_TESTS
namespace {

// 0x473290 on the destructor test's vectors: the pair around them.
std::uint32_t __fastcall Original473290OnVector(VectorBase* vector, void*) {
    return Original_VectorDestructor_473290(
        reinterpret_cast<KeyValue<VectorBase>*>(reinterpret_cast<std::uintptr_t>(vector) - 4), nullptr);
}
std::uint32_t __fastcall Ours473290OnVector(VectorBase* vector, void*) {
    return VectorDestructor_473290(
        reinterpret_cast<KeyValue<VectorBase>*>(reinterpret_cast<std::uintptr_t>(vector) - 4), nullptr);
}

}  // namespace

S3RE_TEST(WatcomVectorsNetThread_MatchOriginal) {
    for (const DestructorPair& pair : std::initializer_list<DestructorPair>{
             {Original_VectorDestructor_4721c0, &VectorDestructor_4721c0, 0x4721c0},
             {Original_VectorDestructor_472240, &VectorDestructor_472240, 0x472240},
             {Original_VectorDestructor_4722e0, &VectorDestructor_4722e0, 0x4722e0},
             {Original_VectorDestructor_472360, &VectorDestructor_472360, 0x472360},
             {Original_VectorDestructor_472440, &VectorDestructor_472440, 0x472440},
             {Original_VectorDestructor_472660, &VectorDestructor_472660, 0x472660},
             {Original_VectorDestructor_472bb0, &VectorDestructor_472bb0, 0x472bb0},
             {Original_VectorDestructor_472c10, &VectorDestructor_472c10, 0x472c10},
             {Original_VectorDestructor_472e00, &VectorDestructor_472e00, 0x472e00},
             {Original_VectorDestructor_473000, &VectorDestructor_473000, 0x473000},
             {Original_VectorDestructor_473060, &VectorDestructor_473060, 0x473060},
             {&Original473290OnVector, &Ours473290OnVector, 0x473290},
         }) {
        if (!CompareDestructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const ConstructorPair& pair : std::initializer_list<ConstructorPair>{
             {Original_VectorConstructor_472700, &VectorConstructor_472700, 0x472700},
             {Original_VectorConstructor_4727a0, &VectorConstructor_4727a0, 0x4727a0},
             {Original_VectorConstructor_4728a0, &VectorConstructor_4728a0, 0x4728a0},
             {Original_VectorConstructor_472920, &VectorConstructor_472920, 0x472920},
         }) {
        if (!CompareConstructors(ctx, pair, 300)) {
            return;
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
