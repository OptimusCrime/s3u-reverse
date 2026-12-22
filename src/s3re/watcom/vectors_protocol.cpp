// Constructors and destructors of the lobby protocol's vectors: messages,
// message blocks, player indices. What they do: watcom/vector_lifetime.h.
//
// Destructors, each element through its scalar deleting destructor (vtable
// slot 0) with flags 0; element size, T, class:
//   0x00609940 0x14  Lobby::CLMGeneric              WCValOrderedVector<Lobby::CLMGeneric>
//   0x0060a130 0x14  Lobby::CLMGeneric              WCBareVectorBase<Lobby::CLMGeneric>
//   0x0060a590 0x14  Lobby::CLMGeneric              WCBareVectorBase<Lobby::CLMGeneric>
//   0x0060a630 0x14  Lobby::CLMGeneric              WCBareVectorBase<Lobby::CLMGeneric>
//   0x00609c40 0x0c  Lobby::priv::CPlayerIndex      WCValOrderedVector<Lobby::priv::CPlayerIndex>
//   0x00609d10 0x24  Lobby::CLMMessageBlock         WCValOrderedVector<Lobby::CLMMessageBlock>
// (capacity, grow) constructors; element size, T, class:
//   0x00609ff0 36  CLMMessageBlock       WCOrderedVectorBase_CLMMessageBlock
//   0x00609e50 20  CLMGeneric            WCOrderedVectorBase_CLMGeneric
//   0x0060a070 20  CLMGeneric            WCVectorBase_CLMGeneric

#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"
#include "watcom/vector_lifetime.h"
#include "watcom/vector_lifetime_test_support.h"

#include <cstdint>

namespace s3re::watcom {

namespace vt = game::vtables;

namespace {

constexpr std::uint32_t kGenericMessageSize = 0x14;
constexpr std::uint32_t kPlayerIndexSize = 0x0c;
constexpr std::uint32_t kMessageBlockSize = 0x24;

}  // namespace

// Purpose: Destructors of the lobby protocol's vectors of messages, message
// blocks and player indices: destroy each element, then free the block.
std::uint32_t __fastcall ElementVectorDestructor_609940(VectorBase* self, void*) {
    return DestroyVirtualElementVector(self, vt::kWCBareVectorBase_CLMGeneric, kGenericMessageSize);
}
std::uint32_t __fastcall ElementVectorDestructor_60a130(VectorBase* self, void*) {
    return DestroyVirtualElementVector(self, vt::kWCBareVectorBase_CLMGeneric, kGenericMessageSize);
}
std::uint32_t __fastcall ElementVectorDestructor_60a590(VectorBase* self, void*) {
    return DestroyVirtualElementVector(self, vt::kWCBareVectorBase_CLMGeneric, kGenericMessageSize);
}
std::uint32_t __fastcall ElementVectorDestructor_60a630(VectorBase* self, void*) {
    return DestroyVirtualElementVector(self, vt::kWCBareVectorBase_CLMGeneric, kGenericMessageSize);
}
std::uint32_t __fastcall ElementVectorDestructor_609c40(VectorBase* self, void*) {
    return DestroyVirtualElementVector(self, vt::kWCBareVectorBase_LobbyPlayerIndex, kPlayerIndexSize);
}
std::uint32_t __fastcall ElementVectorDestructor_609d10(VectorBase* self, void*) {
    return DestroyVirtualElementVector(self, vt::kWCBareVectorBase_CLMMessageBlock, kMessageBlockSize);
}

// Purpose: Constructors of the lobby protocol's vectors, with room for
// `capacity` elements and a growth step (the elements are constructed later).
VectorBase* __fastcall VectorConstructor_609ff0(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 0x24, vt::kWCBareVectorBase_CLMMessageBlock,
                           vt::kWCOrderedVectorBase_CLMMessageBlock);
}
VectorBase* __fastcall VectorConstructor_609e50(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 0x14, vt::kWCBareVectorBase_CLMGeneric,
                           vt::kWCOrderedVectorBase_CLMGeneric);
}
VectorBase* __fastcall VectorConstructor_60a070(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 0x14, vt::kWCBareVectorBase_CLMGeneric, vt::kWCVectorBase_CLMGeneric);
}

S3RE_HOOK(0x00609940, ElementVectorDestructor_609940, decltype(&ElementVectorDestructor_609940),
          Original_ElementVectorDestructor_609940, ElementVectorDestructor_609940);
S3RE_HOOK(0x0060a130, ElementVectorDestructor_60a130, decltype(&ElementVectorDestructor_60a130),
          Original_ElementVectorDestructor_60a130, ElementVectorDestructor_60a130);
S3RE_HOOK(0x0060a590, ElementVectorDestructor_60a590, decltype(&ElementVectorDestructor_60a590),
          Original_ElementVectorDestructor_60a590, ElementVectorDestructor_60a590);
S3RE_HOOK(0x0060a630, ElementVectorDestructor_60a630, decltype(&ElementVectorDestructor_60a630),
          Original_ElementVectorDestructor_60a630, ElementVectorDestructor_60a630);
S3RE_HOOK(0x00609c40, ElementVectorDestructor_609c40, decltype(&ElementVectorDestructor_609c40),
          Original_ElementVectorDestructor_609c40, ElementVectorDestructor_609c40);
S3RE_HOOK(0x00609d10, ElementVectorDestructor_609d10, decltype(&ElementVectorDestructor_609d10),
          Original_ElementVectorDestructor_609d10, ElementVectorDestructor_609d10);
S3RE_HOOK(0x00609ff0, VectorConstructor_609ff0, decltype(&VectorConstructor_609ff0), Original_VectorConstructor_609ff0,
          VectorConstructor_609ff0);
S3RE_HOOK(0x00609e50, VectorConstructor_609e50, decltype(&VectorConstructor_609e50), Original_VectorConstructor_609e50,
          VectorConstructor_609e50);
S3RE_HOOK(0x0060a070, VectorConstructor_60a070, decltype(&VectorConstructor_60a070), Original_VectorConstructor_60a070,
          VectorConstructor_60a070);

#if S3RE_WITH_TESTS
S3RE_TEST(WatcomVectorsProtocol_MatchOriginal) {
    for (const ConstructorPair& pair : std::initializer_list<ConstructorPair>{
             {Original_VectorConstructor_609ff0, &VectorConstructor_609ff0, 0x609ff0},
             {Original_VectorConstructor_609e50, &VectorConstructor_609e50, 0x609e50},
             {Original_VectorConstructor_60a070, &VectorConstructor_60a070, 0x60a070},
         }) {
        if (!CompareConstructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const ElementPair& pair : std::initializer_list<ElementPair>{
             {Original_ElementVectorDestructor_609940, &ElementVectorDestructor_609940, 0x609940, kGenericMessageSize},
             {Original_ElementVectorDestructor_60a130, &ElementVectorDestructor_60a130, 0x60a130, kGenericMessageSize},
             {Original_ElementVectorDestructor_60a590, &ElementVectorDestructor_60a590, 0x60a590, kGenericMessageSize},
             {Original_ElementVectorDestructor_60a630, &ElementVectorDestructor_60a630, 0x60a630, kGenericMessageSize},
             {Original_ElementVectorDestructor_609c40, &ElementVectorDestructor_609c40, 0x609c40, kPlayerIndexSize},
             {Original_ElementVectorDestructor_609d10, &ElementVectorDestructor_609d10, 0x609d10, kMessageBlockSize},
         }) {
        if (!CompareElementDestructor(ctx, pair, 300)) {
            return;
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
