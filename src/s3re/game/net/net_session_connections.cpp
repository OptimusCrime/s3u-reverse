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
#include "registration.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"
#include "watcom/vector_lifetime.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <string>

namespace s3re::game {

namespace {

constexpr std::int32_t kProtocolVersion = 4;  // IDirectPlay4
constexpr std::uint32_t kCapsBytes = 0x28;
constexpr std::uint32_t kGetCapsGuaranteed = 1;           // DPGETCAPS_GUARANTEED
constexpr std::uint32_t kCapsGuaranteedSupported = 0x40;  // DPCAPS_GUARANTEEDSUPPORTED

// dplay.h's service provider GUIDs (S3.EXE's copies).
const std::uintptr_t kGuidModem = g_dpspGuidModem.address();    // DPSPGUID_MODEM (code constant of 0x46fd38)
const std::uintptr_t kGuidSerial = g_dpspGuidSerial.address();  // DPSPGUID_SERIAL (code constant of 0x46fd66)

struct DpCaps {  // DPCAPS
    std::uint32_t size;
    std::uint32_t flags;
    std::uint32_t rest[8];
};
static_assert(sizeof(DpCaps) == kCapsBytes);

bool IsProvider(framework::CConnectionShortcut& connection, const void* guid) {
    return std::memcmp(connection.GetServiceProvider(), guid, sizeof(framework::Guid)) == 0;
}

}  // namespace

S3RE_METHOD(0x0046fca0, net::NetSession::GetUsableConnections);

// Purpose: The connection types (DirectPlay service providers) the
// multiplayer menu offers: the system's list without modem and serial
// connections and, without DirectPlay 4's own protocol, without providers
// that can't send guaranteed messages.
watcom::WCValOrderedVector<framework::CConnectionShortcut> net::NetSession::GetUsableConnections() {
    watcom::WCValOrderedVector<framework::CConnectionShortcut> list = GetConnections();
    // 0x46fd0f: no modem or serial connections.
    for (std::uint32_t i = 0; i < list.length;) {
        if (IsProvider(list[i], &g_dpspGuidModem) || IsProvider(list[i], &g_dpspGuidSerial)) {
            list.RemoveAt(static_cast<std::int32_t>(i));
        } else {
            ++i;
        }
    }
    // 0x46fdf2: before DirectPlay 4, only providers with guaranteed messages.
    if (static_cast<std::int32_t>(version) < kProtocolVersion) {
        const bool connected = play == nullptr;
        if (connected) {
            DPConnect();
        }
        for (std::uint32_t i = 0; i < list.length;) {
            Connect(list[i]);
            DpCaps caps{};
            caps.size = kCapsBytes;
            DPGetCaps(&caps, kGetCapsGuaranteed);
            if ((caps.flags & kCapsGuaranteedSupported) != 0) {
                ++i;
            } else {
                list.RemoveAt(static_cast<std::int32_t>(i));
            }
        }
        if (connected) {
            DPDisconnect();
        }
    }
    return list;
}

}  // namespace s3re::game
