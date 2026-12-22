// Constructors and destructors of the user interface's vectors: list views'
// columns and lines, a group's elements, the map dialogs' chunk descriptions
// and numbers. What they do: watcom/vector_lifetime.h.
//
// Destructors of vectors with trivially destructible elements (their
// WCBareVectorBase<T>, and the class where another one is known):
//   0x00427e40 kWCBareVectorBase_CScreenElementP        WCValOrderedVector<CScreenElement*>
//   0x004990c0 kWCBareVectorBase_GameChunkDescription   WCValOrderedVector<GameChunkDescription>
//   0x004992f0 kWCBareVectorBase_long                   WCValOrderedVector<long>
//   0x0049b7f0 kWCBareVectorBase_GameChunkDescription       (wip/watcom-r6)
// Destructors, each element by a direct call of its destructor (~CColumn
// 0x4275e0, ~CLine 0x4277d0); element size, T, class:
//   0x00427fe0 0x20  CListView::CColumn (~CColumn 0x4275e0)  WCValOrderedVector<CListView::CColumn>
//   0x004290f0 0x20  CListView::CColumn                      WCBareVectorBase<CListView::CColumn>
//   0x00428070 0x14  CListView::CLine (~CLine 0x4277d0)      WCValOrderedVector<CListView::CLine>
//   0x00429480 0x14  CListView::CLine                        WCBareVectorBase<CListView::CLine>
// (capacity, grow) constructors; element size, T, class:
//   0x00499580 4  long                  WCOrderedVectorBase_long
// (capacity) constructors, the bare part only; element size, T:
//   0x00428e70 4  CScreenElement*
//   0x00429080 32  CListView::CColumn
//   0x00429410 20  CListView::CLine

#include "game/ui/ui_control_fields.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"
#include "watcom/vector_lifetime.h"
#include "watcom/vector_lifetime_test_support.h"

#include <cstdint>

namespace s3re::watcom {

namespace vt = game::vtables;

// Purpose: Destructors of the vectors of screen elements, map chunk
// descriptions and numbers: free the element block.
std::uint32_t __fastcall VectorDestructor_427e40(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_CScreenElementP);
}
std::uint32_t __fastcall VectorDestructor_4990c0(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_GameChunkDescription);
}
std::uint32_t __fastcall VectorDestructor_4992f0(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_long);
}
std::uint32_t __fastcall VectorDestructor_49b7f0(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_GameChunkDescription);
}

// Purpose: Destructors of the list views' vectors of columns and lines.
std::uint32_t __fastcall ElementVectorDestructor_427fe0(VectorBase* self, void*) {
    return DestroyDirectElementVector<game::ListColumn>(self, vt::kWCBareVectorBase_CColumn);
}
std::uint32_t __fastcall ElementVectorDestructor_4290f0(VectorBase* self, void*) {
    return DestroyDirectElementVector<game::ListColumn>(self, vt::kWCBareVectorBase_CColumn);
}
std::uint32_t __fastcall ElementVectorDestructor_428070(VectorBase* self, void*) {
    return DestroyDirectElementVector<game::ListLine>(self, vt::kWCBareVectorBase_CLine);
}
std::uint32_t __fastcall ElementVectorDestructor_429480(VectorBase* self, void*) {
    return DestroyDirectElementVector<game::ListLine>(self, vt::kWCBareVectorBase_CLine);
}

// Purpose: Constructor of a vector of numbers with room for `capacity`
// elements and a growth step.
VectorBase* __fastcall VectorConstructor_499580(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 4, vt::kWCBareVectorBase_long, vt::kWCOrderedVectorBase_long);
}

// Purpose: Constructors of the bare part of the list views' and screen
// groups' vectors; the derived constructors inlined around them set the rest.
VectorBase* __fastcall BareVectorConstructor_428e70(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVector(self, capacity, 4, vt::kWCBareVectorBase_CScreenElementP);
}
VectorBase* __fastcall BareVectorConstructor_429080(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVector(self, capacity, 32, vt::kWCBareVectorBase_CColumn);
}
VectorBase* __fastcall BareVectorConstructor_429410(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVector(self, capacity, 20, vt::kWCBareVectorBase_CLine);
}

S3RE_HOOK(0x00427e40, VectorDestructor_427e40, decltype(&VectorDestructor_427e40), Original_VectorDestructor_427e40,
          VectorDestructor_427e40);
S3RE_HOOK(0x004990c0, VectorDestructor_4990c0, decltype(&VectorDestructor_4990c0), Original_VectorDestructor_4990c0,
          VectorDestructor_4990c0);
S3RE_HOOK(0x004992f0, VectorDestructor_4992f0, decltype(&VectorDestructor_4992f0), Original_VectorDestructor_4992f0,
          VectorDestructor_4992f0);
S3RE_HOOK(0x0049b7f0, VectorDestructor_49b7f0, decltype(&VectorDestructor_49b7f0), Original_VectorDestructor_49b7f0,
          VectorDestructor_49b7f0);
S3RE_HOOK(0x00427fe0, ElementVectorDestructor_427fe0, decltype(&ElementVectorDestructor_427fe0),
          Original_ElementVectorDestructor_427fe0, ElementVectorDestructor_427fe0);
S3RE_HOOK(0x004290f0, ElementVectorDestructor_4290f0, decltype(&ElementVectorDestructor_4290f0),
          Original_ElementVectorDestructor_4290f0, ElementVectorDestructor_4290f0);
S3RE_HOOK(0x00428070, ElementVectorDestructor_428070, decltype(&ElementVectorDestructor_428070),
          Original_ElementVectorDestructor_428070, ElementVectorDestructor_428070);
S3RE_HOOK(0x00429480, ElementVectorDestructor_429480, decltype(&ElementVectorDestructor_429480),
          Original_ElementVectorDestructor_429480, ElementVectorDestructor_429480);
S3RE_HOOK(0x00499580, VectorConstructor_499580, decltype(&VectorConstructor_499580), Original_VectorConstructor_499580,
          VectorConstructor_499580);
S3RE_HOOK(0x00428e70, BareVectorConstructor_428e70, decltype(&BareVectorConstructor_428e70),
          Original_BareVectorConstructor_428e70,
          BareVectorConstructor_428e70);
S3RE_HOOK(0x00429080, BareVectorConstructor_429080, decltype(&BareVectorConstructor_429080),
          Original_BareVectorConstructor_429080,
          BareVectorConstructor_429080);
S3RE_HOOK(0x00429410, BareVectorConstructor_429410, decltype(&BareVectorConstructor_429410),
          Original_BareVectorConstructor_429410,
          BareVectorConstructor_429410);

#if S3RE_WITH_TESTS
namespace {

// Wrong: the line vector with the column size.
std::uint32_t __fastcall WrongLineDestructor(VectorBase* self, void*) {
    return DestroyVector(self, vt::kWCBareVectorBase_CLine, vt::kWCExcept, sizeof(game::ListColumn),
                         [](void* element) { static_cast<game::ListLine*>(element)->Destroy(); });
}
}  // namespace

S3RE_TEST(WatcomVectorsUi_MatchOriginal) {
    for (const DestructorPair& pair : std::initializer_list<DestructorPair>{
             {Original_VectorDestructor_427e40, &VectorDestructor_427e40, 0x427e40},
             {Original_VectorDestructor_4990c0, &VectorDestructor_4990c0, 0x4990c0},
             {Original_VectorDestructor_4992f0, &VectorDestructor_4992f0, 0x4992f0},
             {Original_VectorDestructor_49b7f0, &VectorDestructor_49b7f0, 0x49b7f0},
         }) {
        if (!CompareDestructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const ConstructorPair& pair : std::initializer_list<ConstructorPair>{
             {Original_VectorConstructor_499580, &VectorConstructor_499580, 0x499580},
         }) {
        if (!CompareConstructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const BareConstructorPair& pair : std::initializer_list<BareConstructorPair>{
             {Original_BareVectorConstructor_428e70, &BareVectorConstructor_428e70, 0x428e70},
             {Original_BareVectorConstructor_429080, &BareVectorConstructor_429080, 0x429080},
             {Original_BareVectorConstructor_429410, &BareVectorConstructor_429410, 0x429410},
         }) {
        if (!CompareBareConstructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const ElementPair& pair : std::initializer_list<ElementPair>{
             {Original_ElementVectorDestructor_427fe0, &ElementVectorDestructor_427fe0, 0x427fe0,
              sizeof(game::ListColumn)},
             {Original_ElementVectorDestructor_4290f0, &ElementVectorDestructor_4290f0, 0x4290f0,
              sizeof(game::ListColumn)},
             {Original_ElementVectorDestructor_428070, &ElementVectorDestructor_428070, 0x428070,
              sizeof(game::ListLine)},
             {Original_ElementVectorDestructor_429480, &ElementVectorDestructor_429480, 0x429480,
              sizeof(game::ListLine)},
         }) {
        if (!CompareElementDestructor(ctx, pair, 300)) {
            return;
        }
    }
}
S3RE_TEST(WatcomVectorsUi_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareElementDestructor(probe, {Original_ElementVectorDestructor_428070, &WrongLineDestructor, 0x428070,
                                         sizeof(game::ListLine)}, 50);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
