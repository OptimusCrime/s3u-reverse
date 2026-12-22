// Constructors and destructors of the framework's vectors: fonts, DirectDraw
// devices and display modes, the views of a file mapping. What they do:
// watcom/vector_lifetime.h.
//
// Destructors of vectors with trivially destructible elements (their
// WCBareVectorBase<T>, and the class where another one is known):
//   0x00427de0 kWCBareVectorBase_HFONT                  WCValOrderedVector<HFONT>
//   0x005b7c10 kWCBareVectorBase_CDisplayMode               (wip/watcom-r6)
//   0x0061aab0 kWCBareVectorBase_voidp                      (wip/watcom-r6)
// Destructors, each element's string members destroyed inline (~string:
// erase(0, npos), then the buffer released, as 0x401b60 does) in the order
// given; element size, strings, class:
//   0x005b7ac0 0x30  strings at +0x20, +0x10   WCValOrderedVector<DirectX::CDirectDrawDevice>
// (capacity, grow) constructors; element size, T, class:
//   0x00427d60 4  HFONT                 WCValOrderedVector_HFONT
//   0x005b7ec0 48  CDirectDrawDevice     WCVectorBase_CDirectDrawDevice (wip/cursor-r7; CGameDrawer +0x40)
//   0x005b7f40 108  CDisplayMode          WCVectorBase_CDisplayMode (wip/cursor-r7; CGameDrawer +0x5c)

#include "game/framework/directdraw_device_layout.h"
#include "game/graphics/direct_draw.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"
#include "watcom/vector_lifetime.h"
#include "watcom/vector_lifetime_test_support.h"

#include <cstdint>

namespace s3re::watcom {

namespace vt = game::vtables;

using game::ddraw::SurfaceDesc;
using game::framework::DirectDrawDevice;

// Purpose: Destructors of the vectors of fonts, display modes and mapped
// views: free the element block.
std::uint32_t __fastcall VectorDestructor_427de0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<HFONT__*>>(self);
}
std::uint32_t __fastcall VectorDestructor_5b7c10(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<SurfaceDesc>>(self);
}
std::uint32_t __fastcall VectorDestructor_61aab0(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_voidp);
}

// Purpose: Destructor of the drawer's vector of DirectDraw devices: destroy
// each device's names, then free the block.
std::uint32_t __fastcall ElementVectorDestructor_5b7ac0(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<DirectDrawDevice>>(self);
}

// Purpose: Constructors of the vectors of fonts, DirectDraw devices and
// display modes, with room for `capacity` elements and a growth step (the
// last two: of the abstract WCVectorBase, whose vtable they leave).
VectorBase* __fastcall VectorConstructor_427d60(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVectorOf<WCValOrderedVector<HFONT__*>>(self, capacity, grow);
}
VectorBase* __fastcall VectorConstructor_5b7ec0(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValOrderedVector<DirectDrawDevice>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CDirectDrawDevice);
    return self;
}
VectorBase* __fastcall VectorConstructor_5b7f40(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    ConstructVectorOf<WCValOrderedVector<SurfaceDesc>>(self, capacity, grow);
    S3RE_ORIGINAL_VTABLE(self, kWCVectorBase_CDisplayMode);
    return self;
}

S3RE_HOOK(0x00427de0, VectorDestructor_427de0, decltype(&VectorDestructor_427de0), Original_VectorDestructor_427de0,
          VectorDestructor_427de0);
S3RE_HOOK(0x005b7c10, VectorDestructor_5b7c10, decltype(&VectorDestructor_5b7c10), Original_VectorDestructor_5b7c10,
          VectorDestructor_5b7c10);
S3RE_HOOK(0x0061aab0, VectorDestructor_61aab0, decltype(&VectorDestructor_61aab0), Original_VectorDestructor_61aab0,
          VectorDestructor_61aab0);
S3RE_HOOK(0x005b7ac0, ElementVectorDestructor_5b7ac0, decltype(&ElementVectorDestructor_5b7ac0),
          Original_ElementVectorDestructor_5b7ac0, ElementVectorDestructor_5b7ac0);
S3RE_HOOK(0x00427d60, VectorConstructor_427d60, decltype(&VectorConstructor_427d60), Original_VectorConstructor_427d60,
          VectorConstructor_427d60);
S3RE_HOOK(0x005b7ec0, VectorConstructor_5b7ec0, decltype(&VectorConstructor_5b7ec0), Original_VectorConstructor_5b7ec0,
          VectorConstructor_5b7ec0);
S3RE_HOOK(0x005b7f40, VectorConstructor_5b7f40, decltype(&VectorConstructor_5b7f40), Original_VectorConstructor_5b7f40,
          VectorConstructor_5b7f40);

#if S3RE_WITH_TESTS
S3RE_TEST(WatcomVectorsFramework_MatchOriginal) {
    for (const DestructorPair& pair : std::initializer_list<DestructorPair>{
             {Original_VectorDestructor_427de0, &VectorDestructor_427de0, 0x427de0},
             {Original_VectorDestructor_5b7c10, &VectorDestructor_5b7c10, 0x5b7c10},
             {Original_VectorDestructor_61aab0, &VectorDestructor_61aab0, 0x61aab0},
         }) {
        if (!CompareDestructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const ConstructorPair& pair : std::initializer_list<ConstructorPair>{
             {Original_VectorConstructor_427d60, &VectorConstructor_427d60, 0x427d60},
             {Original_VectorConstructor_5b7ec0, &VectorConstructor_5b7ec0, 0x5b7ec0},
             {Original_VectorConstructor_5b7f40, &VectorConstructor_5b7f40, 0x5b7f40},
         }) {
        if (!CompareConstructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const StringElementPair& pair : std::initializer_list<StringElementPair>{
             {Original_ElementVectorDestructor_5b7ac0, &ElementVectorDestructor_5b7ac0, 0x5b7ac0,
              sizeof(DirectDrawDevice), {0x20, 0x10}, 2},
         }) {
        if (!CompareStringElements(ctx, pair, 300)) {
            return;
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
