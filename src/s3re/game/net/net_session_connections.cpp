// CNetSession::GetUsableConnections (0x0046fca0; was Net_sub_46fca0;
// Dirk\Net.cpp, r20-part3): (WCValOrderedVector<CConnectionShortcut>*
// result) ret 4, thiscall on the CNetSession (a DirectX::CGameNetSession,
// whose CDirectPlay part is at +0: +4 the IDirectPlay4A, +0xc the interface
// version). Only caller Menus::CNetThread::RefreshConnectionShortcuts
// 0x460120.
//
// A local WCValOrderedVector<CConnectionShortcut> (bare constructor
// 0x472820(10, 5), vtable 0x6574d0) assigned from the session's connection
// list (CGameNetSession::GetConnections 0x5bbb00, which returns its member)
// unless that is the local itself: resize 0x4685b0(0), Assign 0x472ad0.
// Then:
// 1. 0x46fd0f: every connection whose service provider (GetServiceProvider
//    0x5bac80, through the checked operator[] 0x4684c0) is DPSPGUID_MODEM
//    (0x65b518) or DPSPGUID_SERIAL (0x65b508) is removed (the inlined
//    removeAt, below); the element is looked up again for the second
//    compare.
// 2. 0x46fdf2: with an interface version below 4 (signed): DPConnect 0x5c07f0
//    first when there is no IDirectPlay4A (and 0x5c2030, which releases it,
//    at the end); every connection is tried (CGameNetSession::Connect
//    0x5bb810) and asked for its capabilities (a zeroed DPCAPS, dwSize 0x28,
//    DPGetCaps(caps, DPGETCAPS_GUARANTEED) 0x5c0a20); one without
//    DPCAPS_GUARANTEEDSUPPORTED (0x40) is removed.
// The result is built like a copy: bare constructor 0x472820(0, 0), vtable
// 0x6574d0, CopyPart 0x473120(&local), grow copied, the length copied when
// a block exists (else 0); the local destroyed (vtable 0x6574e4,
// ~WCBareVectorBase 0x468420). EAX = result.
//
// The inlined removeAt(i) (0x46fd74..0x46fde4): with length 0 the
// library's empty error hook 0x59f200; otherwise from the checked index
// on, each element assigned from the next (CConnectionShortcut::operator=
// 0x5ba9c0; signed compare with length - 1), the last one destroyed (its
// slot 0 with 0), length and filled decremented.
//
// Unwinding (EH map 0x6761d0, handler 0x63b1c7) when a callee throws
// (DirectPlay errors, out of memory; the caller's caller catches the
// DirectPlay exception and reports the error): the local vector (state 1,
// ~WCValOrderedVector<CConnectionShortcut> 0x4627b0), the result while it
// is copied (2, 0x472b10) and, while the local is destroyed, the built
// result (0, 0x4627b0); ours: framework::UndoOnUnwind per state (c5).

#include "game/call.h"
#include "game/framework/directx_sound.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/tables.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <string>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall WCValOrderedVector_CConnectionShortcut_IndexCheck(
    watcom::VectorBase* self, void*, std::int32_t index);  // game/net/menu_shared_data.cpp
::s3re::game::framework::Guid* __fastcall DirectX_CConnectionShortcut_GetServiceProvider(
    void* self, void*);  // game/framework/directx_netsession.cpp
void NoOp();             // game/ai/ai_constant_slots.cpp
void* __fastcall DirectX_CConnectionShortcut_Assign(
    void* self, void*,
    const ::s3re::game::framework::CConnectionShortcut* other);  // game/framework/directx_netsession.cpp
::s3re::watcom::VectorBase* __fastcall DirectX_CGameNetSession_GetConnections(
    void* self, void*);  // game/framework/directx_netsession_game.cpp
std::uint32_t __fastcall WCValOrderedVector_CConnectionShortcut_resize(
    watcom::VectorBase* self, void*, std::uint32_t n);  // game/net/menu_shared_data.cpp
std::uint32_t __fastcall ConnectionShortcutVector_Assign(std::uintptr_t self, void*,
                                                         std::uint32_t other);  // game/net/net_small.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPConnect(void* self, void*);      // game/framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CGameNetSession_Connect(
    void* self, void*,
    const ::s3re::game::framework::CConnectionShortcut* shortcut);  // game/framework/directx_netsession_game.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_DPGetCaps(void* self, void*, std::uint32_t a,
                                                       std::uint32_t b);  // game/framework/directx_play.cpp
}  // namespace s3re::game
namespace s3re::watcom {
::s3re::watcom::VectorBase* __fastcall VectorConstructor_472820(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall ConnectionShortcutVector_CopyPart(
    ::s3re::watcom::VectorBase* self, void*, const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t __fastcall ElementVectorDestructor_472b10(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_4627b0(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_468420(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kVectorConstruct = 0x00472820;   // WCBareVectorBase<CConnectionShortcut>(capacity, grow)
constexpr std::uintptr_t kGetConnections = 0x005bbb00;    // DirectX::CGameNetSession::GetConnections
constexpr std::uintptr_t kVectorResize = 0x004685b0;      // WCValOrderedVector<CConnectionShortcut>::resize
constexpr std::uintptr_t kVectorAssign = 0x00472ad0;      // ConnectionShortcutVector_Assign
constexpr std::uintptr_t kIndexCheck = 0x004684c0;        // the checked operator[]: the index
constexpr std::uintptr_t kServiceProvider = 0x005bac80;   // CConnectionShortcut::GetServiceProvider
constexpr std::uintptr_t kShortcutAssign = 0x005ba9c0;    // CConnectionShortcut::operator=
constexpr std::uintptr_t kEmptyErrorHook = 0x0059f200;    // the library's (empty) error hook
constexpr std::uintptr_t kDPConnect = 0x005c07f0;         // DirectX::CDirectPlay::DPConnect
constexpr std::uintptr_t kReleasePlay = 0x005c2030;       // releases the IDirectPlay4A at +4
constexpr std::uintptr_t kSessionConnect = 0x005bb810;    // DirectX::CGameNetSession::Connect
constexpr std::uintptr_t kGetCaps = 0x005c0a20;           // DirectX::CDirectPlay::DPGetCaps
constexpr std::uintptr_t kVectorCopyPart = 0x00473120;    // WCValOrderedVector<CConnectionShortcut>::CopyPart
constexpr std::uintptr_t kVectorDestroy = 0x00468420;     // ~WCBareVectorBase<CConnectionShortcut>
constexpr std::uintptr_t kOrderedDestroy = 0x004627b0;    // ~WCValOrderedVector<CConnectionShortcut> (unwinding)
constexpr std::uintptr_t kBareDestroy = 0x00472b10;       // ~WCBareVectorBase<CConnectionShortcut> (unwinding)

const std::uint32_t kListVtable = vtables::kConnectionShortcutVector;
const std::uint32_t kListDestroyVtable = vtables::kWCVectorBase_CConnectionShortcut;
constexpr std::uint32_t kShortcutBytes = 0x40;
constexpr std::uint32_t kLocalCapacity = 10;
constexpr std::uint32_t kLocalGrow = 5;
constexpr std::int32_t kProtocolVersion = 4;  // IDirectPlay4
constexpr std::uint32_t kCapsBytes = 0x28;
constexpr std::uint32_t kGetCapsGuaranteed = 1;        // DPGETCAPS_GUARANTEED
constexpr std::uint32_t kCapsGuaranteedSupported = 0x40;  // DPCAPS_GUARANTEEDSUPPORTED

// dplay.h's service provider GUIDs (S3.EXE's copies).
const std::uintptr_t kGuidModem = g_dpspGuidModem.address();   // DPSPGUID_MODEM (code constant of 0x46fd38)
const std::uintptr_t kGuidSerial = g_dpspGuidSerial.address();  // DPSPGUID_SERIAL (code constant of 0x46fd66)

#pragma pack(push, 1)
struct DpCaps {  // DPCAPS
    std::uint32_t size;
    std::uint32_t flags;
    std::uint32_t rest[8];
};
#pragma pack(pop)
static_assert(sizeof(DpCaps) == kCapsBytes);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Call1(std::uintptr_t fn, std::uint32_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(fn)(self, nullptr, a);
}

// The address of element `i` through the checked operator[].
std::uint32_t ElementAt(VectorBase* list, std::uint32_t i) {
    const std::uint32_t index = S3RE_CALL(kIndexCheck, WCValOrderedVector_CConnectionShortcut_IndexCheck)(
        reinterpret_cast<watcom::VectorBase*>(list), nullptr, i);
    return list->data + (index << 6);
}

bool IsProvider(std::uint32_t element, std::uintptr_t guid) {
    const std::uint32_t provider =
        Word(S3RE_CALL(kServiceProvider, DirectX_CConnectionShortcut_GetServiceProvider)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(element)), nullptr));
    return std::memcmp(reinterpret_cast<const void*>(static_cast<std::uintptr_t>(provider)),
                       reinterpret_cast<const void*>(guid), 16) == 0;
}

// The inlined WCValOrderedVector::removeAt (0x46fd74..0x46fde4).
void RemoveAt(VectorBase* list, std::uint32_t i) {
    if (list->length == 0) {
        S3RE_CALL_AS(kEmptyErrorHook, NoOp, Member0)(Word(list), nullptr);
        return;
    }
    for (std::int32_t j =
             static_cast<std::int32_t>(S3RE_CALL(kIndexCheck, WCValOrderedVector_CConnectionShortcut_IndexCheck)(
                 reinterpret_cast<watcom::VectorBase*>(list), nullptr, i));
         j < static_cast<std::int32_t>(list->length - 1); ++j) {
        const std::uint32_t at = list->data + (static_cast<std::uint32_t>(j) << 6);
        S3RE_CALL(kShortcutAssign, DirectX_CConnectionShortcut_Assign)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(at)), nullptr,
            reinterpret_cast<const framework::CConnectionShortcut*>(
                static_cast<std::uintptr_t>(at + kShortcutBytes)));
    }
    const std::uint32_t last = list->data + (list->length << 6) - kShortcutBytes;
    const std::uint32_t vtable = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(last));
    Call1(*reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(vtable)), last, 0);
    --list->length;
    --list->filled;
}

}  // namespace

using GetUsableConnectionsFn = VectorBase*(__fastcall*)(std::uint32_t self, void* edx, VectorBase* result);
VectorBase* __fastcall CNetSession_GetUsableConnections(std::uint32_t self, void* edx, VectorBase* result);

S3RE_HOOK(0x0046fca0, CNetSession_GetUsableConnections, GetUsableConnectionsFn,
          Original_CNetSession_GetUsableConnections, CNetSession_GetUsableConnections);

// Purpose: The connection types (DirectPlay service providers) the
// multiplayer menu offers: the system's list without modem and serial
// connections and, without DirectPlay 4's own protocol, without providers
// that can't send guaranteed messages.
VectorBase* __fastcall CNetSession_GetUsableConnections(std::uint32_t self, void*, VectorBase* result) {
    VectorBase list;
    S3RE_CALL(kVectorConstruct, watcom::VectorConstructor_472820)(reinterpret_cast<watcom::VectorBase*>(&list),
                                                                  nullptr, kLocalCapacity, kLocalGrow);
    list.vtable = kListVtable;
    framework::UndoOnUnwind(  // state 1
        [&] {
            bool connected = false;
            const std::uint32_t from = Word(S3RE_CALL(kGetConnections, DirectX_CGameNetSession_GetConnections)(
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr));
            if (Word(&list) != from) {
                S3RE_CALL(kVectorResize, WCValOrderedVector_CConnectionShortcut_resize)(
                    reinterpret_cast<watcom::VectorBase*>(&list), nullptr, 0);
                S3RE_CALL(kVectorAssign, ConnectionShortcutVector_Assign)(Word(&list), nullptr, from);
            }
            // 0x46fd0f: no modem or serial connections.
            for (std::uint32_t i = 0; i < list.length;) {
                if (IsProvider(ElementAt(&list, i), kGuidModem) || IsProvider(ElementAt(&list, i), kGuidSerial)) {
                    RemoveAt(&list, i);
                } else {
                    ++i;
                }
            }
            // 0x46fdf2: before DirectPlay 4, only providers with guaranteed messages.
            auto* const directPlay = reinterpret_cast<framework::CDirectPlay*>(static_cast<std::uintptr_t>(self));
            if (static_cast<std::int32_t>(directPlay->version) < kProtocolVersion) {
                if (directPlay->play == nullptr) {
                    connected = true;
                    S3RE_CALL(kDPConnect, DirectX_CDirectPlay_DPConnect)(
                        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr);
                }
                for (std::uint32_t i = 0; i < list.length;) {
                    S3RE_CALL(kSessionConnect, DirectX_CGameNetSession_Connect)(
                        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr,
                        reinterpret_cast<const framework::CConnectionShortcut*>(
                            static_cast<std::uintptr_t>(ElementAt(&list, i))));
                    DpCaps caps{};
                    caps.size = kCapsBytes;
                    S3RE_CALL(kGetCaps, DirectX_CDirectPlay_DPGetCaps)(
                        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr, Word(&caps),
                        kGetCapsGuaranteed);
                    if ((caps.flags & kCapsGuaranteedSupported) != 0) {
                        ++i;
                    } else {
                        RemoveAt(&list, i);
                    }
                }
                if (connected) {
                    S3RE_CALL(kReleasePlay, DirectX_CDirectSoundBuffer_Release)(
                        reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), nullptr);
                }
            }
            // 0x46fefb: the result built as a copy of the local.
            S3RE_CALL(kVectorConstruct, watcom::VectorConstructor_472820)(
                reinterpret_cast<watcom::VectorBase*>(result), nullptr, 0, 0);
            framework::UndoOnUnwind(  // state 2
                [&] {
                    result->vtable = kListVtable;
                    S3RE_CALL(kVectorCopyPart, watcom::ConnectionShortcutVector_CopyPart)(
                        reinterpret_cast<watcom::VectorBase*>(result), nullptr,
                        reinterpret_cast<const watcom::VectorBase*>(&list));
                },
                [&] {
                    S3RE_CALL(kBareDestroy, watcom::ElementVectorDestructor_472b10)(
                        reinterpret_cast<watcom::VectorBase*>(result), nullptr);
                });
            result->grow = list.grow;
            result->length = result->data != 0 ? list.length : 0;
        },
        [&] {
            S3RE_CALL(kOrderedDestroy, watcom::ElementVectorDestructor_4627b0)(
                reinterpret_cast<watcom::VectorBase*>(&list), nullptr);
        });
    framework::UndoOnUnwind(  // state 0 (the result built)
        [&] {
            list.vtable = kListDestroyVtable;
            S3RE_CALL(kVectorDestroy, watcom::ElementVectorDestructor_468420)(
                reinterpret_cast<watcom::VectorBase*>(&list), nullptr);
        },
        [&] {
            S3RE_CALL(kOrderedDestroy, watcom::ElementVectorDestructor_4627b0)(
                reinterpret_cast<watcom::VectorBase*>(result), nullptr);
        });
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the scene kit (test/scene.h). The session at kSession, its
// connection list (what GetConnections returns) at kList with up to 8
// elements at kListBlock (service providers: modem, serial or others; the
// fake thiscall vtable, whose slot 0 records the destruction). The
// containers' members that copy or free elements are stubs (their effects
// copy the header fields), the checked operator[] and GetServiceProvider
// run. DPGetCaps' flags come from the case; in some cases (c5) its n-th
// call throws a game exception (the vector destructors the unwinding calls
// are recording stubs, scene::Run catches the exception).
// ---------------------------------------------------------------------------

namespace {

using test::scene::Get32;
using test::scene::Put32;
using test::scene::SceneAt;
using test::scene::ScenePtr;

constexpr std::size_t kSession = 0x000;
constexpr std::size_t kList = 0x100;
constexpr std::size_t kResult = 0x140;
constexpr std::size_t kListBlock = 0x200;  // 8 elements of 0x40 bytes
constexpr std::size_t kElements = 8;

std::uint32_t g_capsFlags = 0;  // the bits DPGetCaps returns, one per call (rotated)
int g_capsThrowAt = -1;         // the DPGetCaps call that throws (-1: none; c5)
int g_capsCalls = 0;

// The header fields of a vector as the stubbed copies leave them: the
// source's block, capacity, filled, length and grow.
void CopyHeader(std::uint32_t to, std::uint32_t from) {
    auto* const target = reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(to));
    const auto* const source = reinterpret_cast<const VectorBase*>(static_cast<std::uintptr_t>(from));
    target->data = source->data;
    target->capacity = source->capacity;
    target->filled = source->filled;
    target->length = source->data != 0 ? source->length : 0;
    target->grow = source->grow;
}

std::uint32_t Raw(game::CGameData* world, std::uint32_t self) {
    return self + static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world));
}

void InstallStubs(test::CalleeStubs& stubs) {
    stubs.Install<2, kVectorConstruct>([](game::CGameData* world, std::uint32_t self, const std::uint32_t* args) {
        auto* const v = reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(Raw(world, self)));
        v->unk04 = 0;
        v->data = 0;
        v->capacity = args[0];
        v->filled = 0;
        v->length = 0;
        v->grow = 0x77;
        return Raw(world, self);
    });
    stubs.Install<0, kGetConnections>([](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        return SceneAt(kList);
    });
    stubs.Install<1, kVectorResize>([](game::CGameData*, std::uint32_t, const std::uint32_t*) { return 1u; });
    stubs.Install<1, kVectorAssign>([](game::CGameData* world, std::uint32_t self, const std::uint32_t* args) {
        CopyHeader(Raw(world, self), args[0]);
        return Raw(world, self);
    });
    stubs.Install<1, kVectorCopyPart>([](game::CGameData* world, std::uint32_t self, const std::uint32_t* args) {
        CopyHeader(Raw(world, self), args[0]);
        return Raw(world, self);
    });
    stubs.Install<1, kShortcutAssign>([](game::CGameData* world, std::uint32_t self, const std::uint32_t* args) {
        // The provider GUID and a tag move down (enough to see the order).
        std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(Raw(world, self) + 4)),
                    reinterpret_cast<const void*>(static_cast<std::uintptr_t>(args[0] + 4)), 20);
        return Raw(world, self);
    });
    stubs.Install<0, kEmptyErrorHook>();
    stubs.Install<0, kDPConnect>();
    stubs.Install<0, kReleasePlay>();
    stubs.Install<1, kSessionConnect>();
    stubs.Install<2, kGetCaps>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        if (g_capsCalls++ == g_capsThrowAt) {
            static std::uint32_t value = 0x7e57;
            using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t info);
            S3RE_CALL_AS(0x0061f027, msvc6::Crt_CxxThrowException, ThrowFn)(&value, throw_info::kInt);
        }
        auto* const caps = reinterpret_cast<DpCaps*>(static_cast<std::uintptr_t>(args[0]));
        caps->flags |= (g_capsFlags & 1) != 0 ? kCapsGuaranteedSupported : 0x80;
        g_capsFlags = (g_capsFlags >> 1) | (g_capsFlags << 31);
        return 0u;
    });
    stubs.Install<0, kVectorDestroy>();
    stubs.Install<0, kOrderedDestroy>();  // (only while unwinding)
    stubs.Install<0, kBareDestroy>();
}

void Setup(test::Rng& rng) {
    Put32(kSession + 4, rng.Chance(1, 3) ? 0 : rng.Next32());
    static const std::int32_t kVersions[] = {0, 2, 3, 4, 4, 4, 5, -1};
    Put32(kSession + 0xc, static_cast<std::uint32_t>(kVersions[rng.Below(8)]));
    const std::uint32_t count = rng.Chance(1, 8) ? 0 : rng.Below(kElements + 1);
    Put32(kList + 8, rng.Chance(1, 10) ? 0 : SceneAt(kListBlock));
    Put32(kList + 0xc, kElements);
    Put32(kList + 0x10, count);
    Put32(kList + 0x14, count);
    for (std::size_t i = 0; i < kElements; ++i) {
        const std::size_t element = kListBlock + kShortcutBytes * i;
        Put32(element, test::scene::ThisVtableAddress());
        const std::uint32_t roll = rng.Below(4);
        const std::uintptr_t guid = roll == 0 ? kGuidModem : roll == 1 ? kGuidSerial : 0;
        if (guid != 0) {
            std::memcpy(ScenePtr(element + 4), reinterpret_cast<const void*>(guid), 16);
            if (rng.Chance(1, 6)) {
                ScenePtr(element + 4)[rng.Below(16)] ^= 1;  // nearly the GUID
            }
        }
    }
}

using Fn = GetUsableConnectionsFn;

int Compare(test::Context& ctx, Fn ours, int cases) {
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(0x00, 1);
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        Setup(rng);
        std::memcpy(initial.data(), state.scene, initial.size());
        const std::uint32_t caps = rng.Next32();
        const int throwAt = rng.Chance(1, 4) ? static_cast<int>(rng.Below(4)) : -1;
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        const auto run = [&](Fn fn) {
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            g_capsFlags = caps;
            g_capsThrowAt = throwAt;
            g_capsCalls = 0;
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    return Word(fn(SceneAt(kSession), nullptr,
                                   reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(SceneAt(kResult)))));
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_CNetSession_GetUsableConnections);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xffffffffu, "GetUsableConnections", i)) {
            ++failures;
            for (const auto* r : {&a, &b}) {
                std::string line;
                for (const test::StubCall& c : r->stubs) {
                    char t[64];
                    std::snprintf(t, sizeof(t), " %x:%x:%x", static_cast<unsigned>(c.callee), c.self, c.args[0]);
                    line += t;
                }
                ctx.Fail(__FILE__, __LINE__, "DBG%s", line.c_str());
            }
        }
    }
    return failures;
}

// Wrong: the serial connections stay.
VectorBase* __fastcall WrongKeepsSerial(std::uint32_t self, void* edx, VectorBase* result) {
    const auto* const list = reinterpret_cast<const VectorBase*>(static_cast<std::uintptr_t>(SceneAt(kList)));
    for (std::uint32_t i = 0; i < kElements && list->data != 0; ++i) {
        std::uint8_t* const guid = reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(list->data)) +
                                   kShortcutBytes * i + 4;
        if (std::memcmp(guid, reinterpret_cast<const void*>(kGuidSerial), 16) == 0) {
            guid[15] ^= 0x80;
        }
    }
    return CNetSession_GetUsableConnections(self, edx, result);
}

}  // namespace

S3RE_TEST(NetSessionConnections_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CNetSession_GetUsableConnections, 3000), 0);
}

S3RE_TEST(NetSessionConnections_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongKeepsSerial, 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
