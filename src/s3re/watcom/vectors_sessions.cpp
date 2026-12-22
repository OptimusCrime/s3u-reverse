// Constructors and destructors of the network menus' and sessions' vectors:
// running sessions, connection shortcuts, player indices, pointers, 16-bit
// numbers. What they do: watcom/vector_lifetime.h.
//
// Destructors of vectors with trivially destructible elements (their
// WCBareVectorBase<T>, and the class where another one is known):
//   0x00462870 kWCBareVectorBase_ushort                 WCValOrderedVector<unsigned short>
//   0x00462b00 kWCBareVectorBase_voidp                  WCPtrSortedVector<DirectX::CPlayer>
//   0x00462eb0 kWCBareVectorBase_voidp                  WCBareVectorBase<void*>
//   0x00462f10 kWCBareVectorBase_voidp                  WCBareVectorBase<void*>
//   0x004a1140 kWCBareVectorBase_ushort                 WCBareVectorBase<unsigned short>
//   0x005bdf70 kWCBareVectorBase_voidp                      (libs-r7)
//   0x005bdbd0 kWCBareVectorBase_NetPlayerIndex             (~T is the empty hook: left out)
// Destructors, each element through its scalar deleting destructor (vtable
// slot 0) with flags 0; element size, T, class:
//   0x004627b0 0x40  DirectX::CConnectionShortcut   WCValOrderedVector<DirectX::CConnectionShortcut>
//   0x00468420 0x40  DirectX::CConnectionShortcut   WCBareVectorBase<DirectX::CConnectionShortcut>
//   0x00472b10 0x40  DirectX::CConnectionShortcut   WCBareVectorBase<DirectX::CConnectionShortcut>
// Destructors, each element's string members destroyed inline (~string:
// erase(0, npos), then the buffer released, as 0x401b60 does) in the order
// given; element size, strings, class:
//   0x004629a0 0x60  strings at +0x50          WCValSortedVector<DirectX::CRunningSession>
//   0x00463730 0x60  strings at +0x50          WCBareVectorBase<DirectX::CRunningSession>
//   0x005bde60 0x60  strings at +0x50          WCBareVectorBase<DirectX::CRunningSession>
//   0x004633d0 0x60  strings at +0x50          WCBareVectorBase<DirectX::CRunningSession>
// (capacity, grow) constructors; element size, T, class:
//   0x00462c70 4  voidp                 WCSortedVectorBase_voidp
//   0x00472820 64  CConnectionShortcut   WCVectorBase_CConnectionShortcut
//   0x00462cf0 96  CRunningSession       WCVectorBase_CRunningSession
//   0x00468330 4  voidp                 WCVectorBase_voidp
// (capacity) constructors, the bare part only; element size, T:
//   0x004683b0 64  CConnectionShortcut
//   0x00499690 96  CRunningSession (libs-r7)

#include "game/framework/running_session.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"
#include "watcom/vector_lifetime.h"
#include "watcom/vector_lifetime_test_support.h"

#include <cstdint>

namespace s3re::watcom {

namespace vt = game::vtables;

using game::framework::CRunningSession;

namespace {

constexpr std::uint32_t kConnectionShortcutSize = 0x40;

}  // namespace

// Purpose: Destructors of the network menus' and sessions' vectors of plain
// values and pointers: free the element block.
std::uint32_t __fastcall VectorDestructor_462870(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_ushort);
}
std::uint32_t __fastcall VectorDestructor_462b00(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_voidp);
}
std::uint32_t __fastcall VectorDestructor_462eb0(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_voidp);
}
std::uint32_t __fastcall VectorDestructor_462f10(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_voidp);
}
std::uint32_t __fastcall VectorDestructor_4a1140(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_ushort);
}
std::uint32_t __fastcall VectorDestructor_5bdf70(VectorBase* self, void*) {  // (libs-r7; was a "constructor")
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_voidp);
}
std::uint32_t __fastcall VectorDestructor_5bdbd0(VectorBase* self, void*) {
    return DestroyTrivialVector(self, vt::kWCBareVectorBase_NetPlayerIndex);
}

// Purpose: Destructors of the network's vectors of connection shortcuts:
// destroy each element, then free the block.
std::uint32_t __fastcall ElementVectorDestructor_4627b0(VectorBase* self, void*) {
    return DestroyVirtualElementVector(self, vt::kWCBareVectorBase_CConnectionShortcut, kConnectionShortcutSize);
}
std::uint32_t __fastcall ElementVectorDestructor_468420(VectorBase* self, void*) {
    return DestroyVirtualElementVector(self, vt::kWCBareVectorBase_CConnectionShortcut, kConnectionShortcutSize);
}
std::uint32_t __fastcall ElementVectorDestructor_472b10(VectorBase* self, void*) {
    return DestroyVirtualElementVector(self, vt::kWCBareVectorBase_CConnectionShortcut, kConnectionShortcutSize);
}

// Purpose: Destructors of the network's vectors of running sessions: destroy
// each element's name, then free the block.
std::uint32_t __fastcall ElementVectorDestructor_4629a0(VectorBase* self, void*) {
    return DestroyStringElementVector<CRunningSession, &CRunningSession::name>(self,
                                                                               vt::kWCBareVectorBase_CRunningSession);
}
std::uint32_t __fastcall ElementVectorDestructor_463730(VectorBase* self, void*) {
    return DestroyStringElementVector<CRunningSession, &CRunningSession::name>(self,
                                                                               vt::kWCBareVectorBase_CRunningSession);
}
std::uint32_t __fastcall ElementVectorDestructor_5bde60(VectorBase* self, void*) {
    return DestroyStringElementVector<CRunningSession, &CRunningSession::name>(self,
                                                                               vt::kWCBareVectorBase_CRunningSession);
}
std::uint32_t __fastcall ElementVectorDestructor_4633d0(VectorBase* self, void*) {
    return DestroyStringElementVector<CRunningSession, &CRunningSession::name>(self,
                                                                               vt::kWCBareVectorBase_CRunningSession);
}

// Purpose: Constructors of the network menus' vectors, with room for
// `capacity` elements and a growth step (the elements are constructed later).
VectorBase* __fastcall VectorConstructor_462c70(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 4, vt::kWCBareVectorBase_voidp, vt::kWCSortedVectorBase_voidp);
}
VectorBase* __fastcall VectorConstructor_472820(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 64, vt::kWCBareVectorBase_CConnectionShortcut,
                           vt::kWCVectorBase_CConnectionShortcut);
}
VectorBase* __fastcall VectorConstructor_462cf0(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 96, vt::kWCBareVectorBase_CRunningSession,
                           vt::kWCVectorBase_CRunningSession);
}
VectorBase* __fastcall VectorConstructor_468330(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    return ConstructVector(self, capacity, grow, 4, vt::kWCBareVectorBase_voidp, vt::kWCVectorBase_voidp);
}

// Purpose: Constructors of the bare part of the network menus' vectors; the
// derived constructors inlined around them set the rest.
VectorBase* __fastcall BareVectorConstructor_4683b0(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVector(self, capacity, 64, vt::kWCBareVectorBase_CConnectionShortcut);
}
VectorBase* __fastcall BareVectorConstructor_499690(VectorBase* self, void*, std::uint32_t capacity) {
    return ConstructBareVector(self, capacity, 0x60, vt::kWCBareVectorBase_CRunningSession);
}

S3RE_HOOK(0x00462870, VectorDestructor_462870, decltype(&VectorDestructor_462870), Original_VectorDestructor_462870,
          VectorDestructor_462870);
S3RE_HOOK(0x00462b00, VectorDestructor_462b00, decltype(&VectorDestructor_462b00), Original_VectorDestructor_462b00,
          VectorDestructor_462b00);
S3RE_HOOK(0x00462eb0, VectorDestructor_462eb0, decltype(&VectorDestructor_462eb0), Original_VectorDestructor_462eb0,
          VectorDestructor_462eb0);
S3RE_HOOK(0x00462f10, VectorDestructor_462f10, decltype(&VectorDestructor_462f10), Original_VectorDestructor_462f10,
          VectorDestructor_462f10);
S3RE_HOOK(0x004a1140, VectorDestructor_4a1140, decltype(&VectorDestructor_4a1140), Original_VectorDestructor_4a1140,
          VectorDestructor_4a1140);
S3RE_HOOK(0x005bdf70, VectorDestructor_5bdf70, decltype(&VectorDestructor_5bdf70), Original_VectorDestructor_5bdf70,
          VectorDestructor_5bdf70);
S3RE_HOOK(0x005bdbd0, VectorDestructor_5bdbd0, decltype(&VectorDestructor_5bdbd0), Original_VectorDestructor_5bdbd0,
          VectorDestructor_5bdbd0);
S3RE_HOOK(0x004627b0, ElementVectorDestructor_4627b0, decltype(&ElementVectorDestructor_4627b0),
          Original_ElementVectorDestructor_4627b0, ElementVectorDestructor_4627b0);
S3RE_HOOK(0x00468420, ElementVectorDestructor_468420, decltype(&ElementVectorDestructor_468420),
          Original_ElementVectorDestructor_468420, ElementVectorDestructor_468420);
S3RE_HOOK(0x00472b10, ElementVectorDestructor_472b10, decltype(&ElementVectorDestructor_472b10),
          Original_ElementVectorDestructor_472b10, ElementVectorDestructor_472b10);
S3RE_HOOK(0x004629a0, ElementVectorDestructor_4629a0, decltype(&ElementVectorDestructor_4629a0),
          Original_ElementVectorDestructor_4629a0, ElementVectorDestructor_4629a0);
S3RE_HOOK(0x00463730, ElementVectorDestructor_463730, decltype(&ElementVectorDestructor_463730),
          Original_ElementVectorDestructor_463730, ElementVectorDestructor_463730);
S3RE_HOOK(0x005bde60, ElementVectorDestructor_5bde60, decltype(&ElementVectorDestructor_5bde60),
          Original_ElementVectorDestructor_5bde60, ElementVectorDestructor_5bde60);
S3RE_HOOK(0x004633d0, ElementVectorDestructor_4633d0, decltype(&ElementVectorDestructor_4633d0),
          Original_ElementVectorDestructor_4633d0, ElementVectorDestructor_4633d0);
S3RE_HOOK(0x00462c70, VectorConstructor_462c70, decltype(&VectorConstructor_462c70), Original_VectorConstructor_462c70,
          VectorConstructor_462c70);
S3RE_HOOK(0x00472820, VectorConstructor_472820, decltype(&VectorConstructor_472820), Original_VectorConstructor_472820,
          VectorConstructor_472820);
S3RE_HOOK(0x00462cf0, VectorConstructor_462cf0, decltype(&VectorConstructor_462cf0), Original_VectorConstructor_462cf0,
          VectorConstructor_462cf0);
S3RE_HOOK(0x00468330, VectorConstructor_468330, decltype(&VectorConstructor_468330), Original_VectorConstructor_468330,
          VectorConstructor_468330);
S3RE_HOOK(0x004683b0, BareVectorConstructor_4683b0, decltype(&BareVectorConstructor_4683b0),
          Original_BareVectorConstructor_4683b0,
          BareVectorConstructor_4683b0);
S3RE_HOOK(0x00499690, BareVectorConstructor_499690, decltype(&BareVectorConstructor_499690),
          Original_BareVectorConstructor_499690,
          BareVectorConstructor_499690);

#if S3RE_WITH_TESTS
S3RE_TEST(WatcomVectorsSessions_MatchOriginal) {
    for (const DestructorPair& pair : std::initializer_list<DestructorPair>{
             {Original_VectorDestructor_462870, &VectorDestructor_462870, 0x462870},
             {Original_VectorDestructor_462b00, &VectorDestructor_462b00, 0x462b00},
             {Original_VectorDestructor_462eb0, &VectorDestructor_462eb0, 0x462eb0},
             {Original_VectorDestructor_462f10, &VectorDestructor_462f10, 0x462f10},
             {Original_VectorDestructor_4a1140, &VectorDestructor_4a1140, 0x4a1140},
             {Original_VectorDestructor_5bdf70, &VectorDestructor_5bdf70, 0x5bdf70},
             {Original_VectorDestructor_5bdbd0, &VectorDestructor_5bdbd0, 0x5bdbd0},
         }) {
        if (!CompareDestructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const ConstructorPair& pair : std::initializer_list<ConstructorPair>{
             {Original_VectorConstructor_462c70, &VectorConstructor_462c70, 0x462c70},
             {Original_VectorConstructor_472820, &VectorConstructor_472820, 0x472820},
             {Original_VectorConstructor_462cf0, &VectorConstructor_462cf0, 0x462cf0},
             {Original_VectorConstructor_468330, &VectorConstructor_468330, 0x468330},
         }) {
        if (!CompareConstructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const BareConstructorPair& pair : std::initializer_list<BareConstructorPair>{
             {Original_BareVectorConstructor_4683b0, &BareVectorConstructor_4683b0, 0x4683b0},
             {Original_BareVectorConstructor_499690, &BareVectorConstructor_499690, 0x499690},
         }) {
        if (!CompareBareConstructors(ctx, pair, 300)) {
            return;
        }
    }
    for (const ElementPair& pair : std::initializer_list<ElementPair>{
             {Original_ElementVectorDestructor_4627b0, &ElementVectorDestructor_4627b0, 0x4627b0,
              kConnectionShortcutSize},
             {Original_ElementVectorDestructor_468420, &ElementVectorDestructor_468420, 0x468420,
              kConnectionShortcutSize},
             {Original_ElementVectorDestructor_472b10, &ElementVectorDestructor_472b10, 0x472b10,
              kConnectionShortcutSize},
         }) {
        if (!CompareElementDestructor(ctx, pair, 300)) {
            return;
        }
    }
    for (const StringElementPair& pair : std::initializer_list<StringElementPair>{
             {Original_ElementVectorDestructor_4629a0, &ElementVectorDestructor_4629a0, 0x4629a0,
              sizeof(CRunningSession), {0x50}, 1},
             {Original_ElementVectorDestructor_463730, &ElementVectorDestructor_463730, 0x463730,
              sizeof(CRunningSession), {0x50}, 1},
             {Original_ElementVectorDestructor_5bde60, &ElementVectorDestructor_5bde60, 0x5bde60,
              sizeof(CRunningSession), {0x50}, 1},
             {Original_ElementVectorDestructor_4633d0, &ElementVectorDestructor_4633d0, 0x4633d0,
              sizeof(CRunningSession), {0x50}, 1},
         }) {
        if (!CompareStringElements(ctx, pair, 300)) {
            return;
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
