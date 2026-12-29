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

#include "game/framework/running_session.h"
#include "game/call.h"
#include "game/framework/directx_sound.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/net/net_session_layout.h"
#include "game/tables.h"
#include "game/vtables.h"
#include "hooks.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"
#include "msvc6/throw.h"
#include "watcom/vector_lifetime.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <string>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall WCValOrderedVector_CConnectionShortcut_IndexCheck(
    watcom::VectorBase* self, void*, std::int32_t index);  // game/net/menu_shared_data.cpp
void NoOp();             // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall WCValOrderedVector_CConnectionShortcut_resize(
    watcom::VectorBase* self, void*, std::uint32_t n);  // game/net/menu_shared_data.cpp
void* __fastcall ConnectionShortcutVector_Assign(s3re::watcom::VectorBase* self, void*,
                                                         const s3re::watcom::VectorBase* other);  // game/net/net_small.cpp
}  // namespace s3re::game
namespace s3re::watcom {
::s3re::watcom::VectorBase* __fastcall VectorConstructor_472820(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/vectors_sessions.cpp
std::uint32_t __fastcall ConnectionShortcutVector_CopyPart(
    ::s3re::watcom::VectorBase* self, void*, const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t __fastcall ElementVectorDestructor_472b10(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/vectors_sessions.cpp
std::uint32_t __fastcall ElementVectorDestructor_4627b0(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/vectors_sessions.cpp
std::uint32_t __fastcall ElementVectorDestructor_468420(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/vectors_sessions.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kGetConnections = 0x005bbb00;    // DirectX::CGameNetSession::GetConnections
constexpr std::uintptr_t kVectorResize = 0x004685b0;      // WCValOrderedVector<CConnectionShortcut>::resize
constexpr std::uintptr_t kVectorAssign = 0x00472ad0;      // ConnectionShortcutVector_Assign
constexpr std::uintptr_t kIndexCheck = 0x004684c0;        // the checked operator[]: the index
constexpr std::uintptr_t kShortcutAssign = 0x005ba9c0;    // CConnectionShortcut::operator=
constexpr std::uintptr_t kEmptyErrorHook = 0x0059f200;    // the library's (empty) error hook
constexpr std::uintptr_t kDPConnect = 0x005c07f0;         // DirectX::CDirectPlay::DPConnect
constexpr std::uintptr_t kReleasePlay = 0x005c2030;       // releases the IDirectPlay4A at +4
constexpr std::uintptr_t kSessionConnect = 0x005bb810;    // DirectX::CGameNetSession::Connect
constexpr std::uintptr_t kGetCaps = 0x005c0a20;           // DirectX::CDirectPlay::DPGetCaps
constexpr std::uintptr_t kVectorCopyPart = 0x00473120;    // WCValOrderedVector<CConnectionShortcut>::CopyPart
constexpr std::uintptr_t kOrderedDestroy = 0x004627b0;    // ~WCValOrderedVector<CConnectionShortcut> (unwinding)
constexpr std::uintptr_t kBareDestroy = 0x00472b10;       // ~WCBareVectorBase<CConnectionShortcut> (unwinding)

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

struct DpCaps {  // DPCAPS
    std::uint32_t size;
    std::uint32_t flags;
    std::uint32_t rest[8];
};
static_assert(sizeof(DpCaps) == kCapsBytes);

// Element `i` through the checked operator[].
framework::CConnectionShortcut* ElementAt(VectorBase* list, std::uint32_t i) {
    const std::uint32_t index = S3RE_CALL(kIndexCheck, WCValOrderedVector_CConnectionShortcut_IndexCheck)(
        list, nullptr, i);
    return static_cast<framework::CConnectionShortcut*>(list->data) + index;
}

bool IsProvider(framework::CConnectionShortcut* element, const void* guid) {
    return std::memcmp(element->GetServiceProvider(), guid, sizeof(framework::Guid)) == 0;
}

// The inlined WCValOrderedVector::removeAt (0x46fd74..0x46fde4).
void RemoveAt(VectorBase* list, std::uint32_t i) {
    if (list->length == 0) {
        watcom::ErrorHook(list);
        return;
    }
    for (std::int32_t j =
             static_cast<std::int32_t>(S3RE_CALL(kIndexCheck, WCValOrderedVector_CConnectionShortcut_IndexCheck)(
                 list, nullptr, i));
         j < static_cast<std::int32_t>(list->length - 1); ++j) {
        framework::CConnectionShortcut* const at = static_cast<framework::CConnectionShortcut*>(list->data) + j;
        at->Assign(at + 1);
    }
    framework::CConnectionShortcut* const last =
        static_cast<framework::CConnectionShortcut*>(list->data) + (list->length - 1);
    framework::DestructorOf(last).DeletingDestructor(0);
    --list->length;
    --list->filled;
}

}  // namespace

using GetUsableConnectionsFn = VectorBase*(__fastcall*)(net::NetSession* self, void* edx, VectorBase* result);
VectorBase* __fastcall CNetSession_GetUsableConnections(net::NetSession* self, void* edx, VectorBase* result);

S3RE_HOOK(0x0046fca0, CNetSession_GetUsableConnections, decltype(&CNetSession_GetUsableConnections),
          Original_CNetSession_GetUsableConnections, CNetSession_GetUsableConnections);

// Purpose: The connection types (DirectPlay service providers) the
// multiplayer menu offers: the system's list without modem and serial
// connections and, without DirectPlay 4's own protocol, without providers
// that can't send guaranteed messages.
VectorBase* __fastcall CNetSession_GetUsableConnections(net::NetSession* self, void*, VectorBase* result) {
    VectorBase list;
    watcom::ConstructVectorOf<watcom::WCValOrderedVector<framework::CConnectionShortcut>>(&list, kLocalCapacity, kLocalGrow);
    framework::UndoOnUnwind(  // state 1
        [&] {
            bool connected = false;
            const watcom::VectorBase* const from = self->GetConnections();
            if (&list != from) {
                S3RE_CALL(kVectorResize, WCValOrderedVector_CConnectionShortcut_resize)(
                    &list, nullptr, 0);
                S3RE_CALL(kVectorAssign, ConnectionShortcutVector_Assign)(&list, nullptr, from);
            }
            // 0x46fd0f: no modem or serial connections.
            for (std::uint32_t i = 0; i < list.length;) {
                if (IsProvider(ElementAt(&list, i), &g_dpspGuidModem) || IsProvider(ElementAt(&list, i), &g_dpspGuidSerial)) {
                    RemoveAt(&list, i);
                } else {
                    ++i;
                }
            }
            // 0x46fdf2: before DirectPlay 4, only providers with guaranteed messages.
            auto* const directPlay = self;
            if (static_cast<std::int32_t>(directPlay->version) < kProtocolVersion) {
                if (directPlay->play == nullptr) {
                    connected = true;
                    self->DPConnect();
                }
                for (std::uint32_t i = 0; i < list.length;) {
                    self->Connect(ElementAt(&list, i));
                    DpCaps caps{};
                    caps.size = kCapsBytes;
                    self->DPGetCaps(&caps, kGetCapsGuaranteed);
                    if ((caps.flags & kCapsGuaranteedSupported) != 0) {
                        ++i;
                    } else {
                        RemoveAt(&list, i);
                    }
                }
                if (connected) {
                    self->DPDisconnect();
                }
            }
            // 0x46fefb: the result built as a copy of the local.
            watcom::ConstructVectorOf<watcom::WCValOrderedVector<framework::CConnectionShortcut>>(result, 0, 0);
            framework::UndoOnUnwind(  // state 2
                [&] {
                    S3RE_CALL(kVectorCopyPart, watcom::ConnectionShortcutVector_CopyPart)(
                        result, nullptr,
                        &list);
                },
                [&] {
                    S3RE_CALL(kBareDestroy, watcom::ElementVectorDestructor_472b10)(
                        result, nullptr);
                });
            result->grow = list.grow;
            result->length = result->data != 0 ? list.length : 0;
        },
        [&] {
            S3RE_CALL(kOrderedDestroy, watcom::ElementVectorDestructor_4627b0)(
                &list, nullptr);
        });
    framework::UndoOnUnwind(  // state 0 (the result built)
        [&] {
            watcom::DestroyVectorOf<watcom::WCValOrderedVector<framework::CConnectionShortcut>>(&list);
        },
        [&] {
            S3RE_CALL(kOrderedDestroy, watcom::ElementVectorDestructor_4627b0)(
                result, nullptr);
        });
    return result;
}

}  // namespace s3re::game
