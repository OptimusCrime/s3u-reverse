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
#include "test/difftest.h"
#include "watcom/vector_lifetime.h"
#include "watcom/vector_lifetime_test_support.h"

#include <cstdint>
#include <cstring>

namespace s3re::watcom {

namespace vt = game::vtables;

// Purpose: Destructors of the vectors of numbers: free the element block.
std::uint32_t __fastcall VectorDestructor_4143b0(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_int);
}
std::uint32_t __fastcall VectorDestructor_437570(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_int);
}
std::uint32_t __fastcall VectorDestructor_44caa0(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_uint);
}
std::uint32_t __fastcall VectorDestructor_457a10(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_uint);
}
std::uint32_t __fastcall VectorDestructor_466190(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_uint);
}
std::uint32_t __fastcall VectorDestructor_4145f0(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_int);
}
std::uint32_t __fastcall VectorDestructor_42f8c0(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_int);
}
std::uint32_t __fastcall VectorDestructor_499630(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_int);
}
std::uint32_t __fastcall VectorDestructor_5de270(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_uint);
}
std::uint32_t __fastcall VectorDestructor_5de2d0(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_uint);
}

// Purpose: Constructors of the vectors of numbers and strings, with room for
// `capacity` elements and a growth step.
VectorBase* __fastcall VectorConstructor_437630(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 4, vt::kWCBareVectorBase_int, vt::kWCOrderedVectorBase_int);
}
VectorBase* __fastcall VectorConstructor_44ce10(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 4, vt::kWCBareVectorBase_uint, vt::kWCVectorBase_uint);
}
VectorBase* __fastcall VectorConstructor_466110(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 4, vt::kWCBareVectorBase_uint, vt::kWCOrderedVectorBase_uint);
}
VectorBase* __fastcall VectorConstructor_457ea0(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 16, vt::kWCBareVectorBase_String, vt::kWCOrderedVectorBase_String);
}
VectorBase* __fastcall VectorConstructor_414410(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 4, vt::kWCBareVectorBase_int, vt::kWCSortedVectorBase_int);
}
VectorBase* __fastcall VectorConstructor_609f50(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 4, vt::kWCBareVectorBase_uint, vt::kWCSortedVectorBase_uint);
}
VectorBase* __fastcall VectorConstructor_414510(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 16, vt::kWCBareVectorBase_String, vt::kWCVectorBase_String);
}
VectorBase* __fastcall VectorConstructor_4993f0(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 16, vt::kWCBareVectorBase_String, vt::kWCSortedVectorBase_String);
}
VectorBase* __fastcall VectorConstructor_5fda00(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 16, vt::kWCBareVectorBase_String, vt::kWCValOrderedVector_String);
}

// Purpose: Constructors of the bare part of the vectors of numbers and
// strings; the derived constructors inlined around them set the rest.
VectorBase* __fastcall BareVectorConstructor_428c10(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVector(self, capacity, 16, vt::kWCBareVectorBase_String);
}
VectorBase* __fastcall BareVectorConstructor_5de130(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVector(self, capacity, 4, vt::kWCBareVectorBase_uint);
}

using CopyConstructorFn = VectorBase*(__fastcall*)(VectorBase* self, void* edx, const VectorBase* from);

namespace {
VectorBase* CopyWordVector(VectorBase* self, const VectorBase* from, std::uint32_t vtable) {
    return CopyVector(self, from, vtable, 4, [](std::int32_t, void* to, const void* source) {
        *static_cast<std::uint32_t*>(to) = *static_cast<const std::uint32_t*>(source);
    });
}
}  // namespace

// Purpose: Copy constructors of the lobby's vectors of ids.
VectorBase* __fastcall VectorCopy_5f3cc0(VectorBase* self, void*, const VectorBase* from) {
    return CopyWordVector(self, from, vt::kWCValSortedVector_uint);
}
VectorBase* __fastcall VectorCopy_5f3e40(VectorBase* self, void*, const VectorBase* from) {
    return CopyWordVector(self, from, vt::kWCValOrderedVector_uint);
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

#if S3RE_WITH_TESTS
namespace {

// Wrong: another EAX. (The first vtable store is overwritten by the last one,
// so it is not observable.)
std::uint32_t __fastcall WrongDestructor(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_int) | 1;
}

// The copy constructors: a source with 0..6 random words in a block (or
// a capacity <= 0); compared: EAX, the copy's fields (data as null or not)
// and its words.
bool CompareCopies(test::Context& ctx, CopyConstructorFn original, CopyConstructorFn ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        VectorBase from;
        ctx.rng().Fill(&from, sizeof(from));
        std::uint32_t words[6];
        ctx.rng().Fill(words, sizeof(words));
        from.capacity = ctx.rng().Chance(1, 8) ? 0x80000000u + ctx.rng().Below(3) : ctx.rng().Below(7);
        from.filled = static_cast<std::int32_t>(from.capacity <= 6 ? ctx.rng().Below(from.capacity + 1) : 0);
        from.data = words;
        VectorBase a, b;
        ctx.rng().Fill(&a, sizeof(a));
        std::memcpy(&b, &a, sizeof(a));
        VectorBase* ra = original(&a, nullptr, &from);
        VectorBase* rb = ours(&b, nullptr, &from);
        bool same = S3RE_EXPECT(ra == &a && rb == &b) && S3RE_EXPECT_EQ(a.data == 0, b.data == 0);
        if (same && a.data != 0) {
            same = S3RE_EXPECT_MEM_EQ(reinterpret_cast<void*>(a.data), reinterpret_cast<void*>(b.data),
                                      4 * static_cast<std::uint32_t>(a.filled));
        }
        msvc6::GameOperatorDelete(a.data);
        msvc6::GameOperatorDelete(b.data);
        a.data = b.data = 0;
        same = same && S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: capacity 0x%x, filled %d", i, from.capacity, from.filled);
            return false;
        }
    }
    return true;
}

// Wrong: the length copied even without a block.
VectorBase* __fastcall WrongCopy(VectorBase* self, void* edx, const VectorBase* from) {
    VectorCopy_5f3cc0(self, edx, from);
    self->length = from->length;
    return self;
}

}  // namespace

S3RE_TEST(WatcomVectorsValues_MatchOriginal) {
    for (const DestructorPair& pair : std::initializer_list<DestructorPair>{
             {Original_VectorDestructor_4143b0, &VectorDestructor_4143b0, 0x4143b0},
             {Original_VectorDestructor_437570, &VectorDestructor_437570, 0x437570},
             {Original_VectorDestructor_44caa0, &VectorDestructor_44caa0, 0x44caa0},
             {Original_VectorDestructor_457a10, &VectorDestructor_457a10, 0x457a10},
             {Original_VectorDestructor_466190, &VectorDestructor_466190, 0x466190},
             {Original_VectorDestructor_4145f0, &VectorDestructor_4145f0, 0x4145f0},
             {Original_VectorDestructor_42f8c0, &VectorDestructor_42f8c0, 0x42f8c0},
             {Original_VectorDestructor_499630, &VectorDestructor_499630, 0x499630},
             {Original_VectorDestructor_5de270, &VectorDestructor_5de270, 0x5de270},
             {Original_VectorDestructor_5de2d0, &VectorDestructor_5de2d0, 0x5de2d0},
         }) {
        if (!CompareDestructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const ConstructorPair& pair : std::initializer_list<ConstructorPair>{
             {Original_VectorConstructor_437630, &VectorConstructor_437630, 0x437630},
             {Original_VectorConstructor_44ce10, &VectorConstructor_44ce10, 0x44ce10},
             {Original_VectorConstructor_466110, &VectorConstructor_466110, 0x466110},
             {Original_VectorConstructor_457ea0, &VectorConstructor_457ea0, 0x457ea0},
             {Original_VectorConstructor_414410, &VectorConstructor_414410, 0x414410},
             {Original_VectorConstructor_609f50, &VectorConstructor_609f50, 0x609f50},
             {Original_VectorConstructor_414510, &VectorConstructor_414510, 0x414510},
             {Original_VectorConstructor_4993f0, &VectorConstructor_4993f0, 0x4993f0},
             {Original_VectorConstructor_5fda00, &VectorConstructor_5fda00, 0x5fda00},
         }) {
        if (!CompareConstructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const BareConstructorPair& pair : std::initializer_list<BareConstructorPair>{
             {Original_BareVectorConstructor_428c10, &BareVectorConstructor_428c10, 0x428c10},
             {Original_BareVectorConstructor_5de130, &BareVectorConstructor_5de130, 0x5de130},
         }) {
        if (!CompareBareConstructors(ctx, pair, 300)) {
            return;
        }
    }
    CompareCopies(ctx, Original_VectorCopy_5f3cc0, &VectorCopy_5f3cc0, 300) &&
        CompareCopies(ctx, Original_VectorCopy_5f3e40, &VectorCopy_5f3e40, 300);
}
S3RE_TEST(WatcomVectorsValues_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareDestructors(probe, {Original_VectorDestructor_4143b0, &WrongDestructor, 0x4143b0}, 50);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareCopies(probe, Original_VectorCopy_5f3cc0, &WrongCopy, 100);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
