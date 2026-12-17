// Lobby::CSocketAddress (Dirk\Lobby.cpp; vtable 0x65d380, base
// Lobby::CAddress 0x65d388, Lobby::CWinsockLoader as an empty base at +4),
// the group records built on it, and small readers/writers of lobby
// message fields.
//
// CSocketAddress (0x24 bytes): +0 vtable, +4 a sockaddr_in (+4 family,
// +6 port in network order, +8 the IPv4 address, +0xc 8 bytes zero padding),
// +0x14 a host name (std::string; empty once resolved).
//
// CSocketAddress(address, port) (0x005ec9f0) ret 8: CAddress vtable,
//   CWinsockLoader(this + 4), host name empty (its allocator byte: the low
//   byte of `port`), CSocketAddress vtable, family AF_INET, port =
//   htons(port), address = htonl(address) (the lobby's wrappers 0x5ec830 /
//   0x5ec810). The padding is not written. EAX = this.
// CSocketAddress(const sockaddr*) (0x005ecd00) ret 4: the 16 bytes copied;
//   host name empty (allocator: the low byte of the pointer).
// CSocketAddress(const CSocketAddress&) (0x005ecd50) ret 4: the 16 bytes
//   and a copy of the host name (string(x, 0, npos) inlined; allocator: the
//   low byte of the other object's address).
// SetPort (0x005ecec0) (port) ret 4: +6 = htons(port).
// GetSockAddr (0x005ed200): Resolve (0x5ed710), EAX = this + 4.
// CopySockAddr (0x005ed1d0) (hidden result) ret 4: Resolve, the 16 bytes
//   copied to the result; EAX = result.
// vf00 (0x005ed210) (a) ret 4: forwards to 0x5ed220(a) (thiscall).
//
// The group records (names ours; the lobby's group descriptions, probably):
// CGroupInfo (0x40 bytes): a CSocketAddress, +0x24 a GUID, +0x34, +0x38,
//   +0x3c dwords. Its constructor (0x005e2d20): CSocketAddress(0, 0), GUID
//   = GUID_NULL (0x65c0b8), +0x34 = 0.
// CGroupEntry (0x48 bytes): a CGroupInfo and +0x40, +0x44. Its constructor
//   (0x005e3aa0): CGroupInfo's, then +0x40 = +0x44 = 0. Its copy
//   constructor (0x005e3af0) (other) ret 4: CSocketAddress(other), GUID and
//   +0x34..+0x3c copied, +0x40 = +0x44 = 0.
//
// Message fields (the protocol's reader 0x602e20 (this, cursor*) returns
// the dword at the cursor (null: from the start, probably)):
// 0x005e9b60: 0x602e20(this, null); 0x005eb160 / 0x005eb180 / 0x005eb1a0:
//   with a cursor at 4 / 8 / 12 (the field after the header, the second,
//   the third).
// AppendSizedBlock (0x005e3c90) (const void* p, n) ret 8: AppendDword(n),
//   AppendField(p, n).
// ReadGamePlayerStatus (0x005ebf10) (hidden result) ret 4: a zeroed 0x18-byte
//   CGamePlayerStatus (0x5ec1e0), filled by the reader 0x602850(this, &it,
//   0x18, null) (ret 0xc), copied to the result. EAX = result.
// CImageDescription::operator== (0x005ebfd0) (other) ret 4: the first two
//   dwords equal -> 1, else 0.
// CGamePlayerStatus::operator== (0x005ec200) (other) ret 4: all six dwords
//   equal -> 1, else 0. operator< (0x005ec250) (other) ret 4: by +0
//   (signed), ties by +4 (signed); AL is the result; on the first path the
//   upper bytes of EAX are those of this->+0 (EAX was loaded with it), on
//   the second they are 0.

#include "game/net/socket_address.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_ZeroSixDwords_5ec1e0(void* self, void*);  // game/framework/framework_helpers.cpp
}  // namespace s3re::game

namespace s3re::game {

void* __fastcall Lobby_CWinsockLoader_Construct(void* self, void* edx);
std::uint32_t __fastcall Lobby_Winsock_htonl(std::uint32_t value);
std::uint32_t __fastcall Lobby_Winsock_htons(std::uint32_t value);

namespace {

using msvc6::String;

#pragma pack(push, 1)
using lobby::SocketAddress;


struct GroupInfo {
    SocketAddress address;  // +0x00
    std::uint32_t guid[4];  // +0x24
    std::uint32_t a34;      // +0x34
    std::uint32_t a38;      // +0x38
    std::uint32_t a3c;      // +0x3c
};
static_assert(sizeof(GroupInfo) == 0x40);

struct GroupEntry {
    GroupInfo info;      // +0x00
    std::uint32_t a40;   // +0x40
    std::uint32_t a44;   // +0x44
};
static_assert(sizeof(GroupEntry) == 0x48);
#pragma pack(pop)

constexpr std::uint16_t kAfInet = 2;
constexpr std::uintptr_t kResolve = 0x005ed710;        // CSocketAddress: resolve the host name
constexpr std::uintptr_t kSocketAddressVf00 = 0x005ed220;
constexpr std::uintptr_t kReadDword = 0x00602e20;      // protocol: the dword at a cursor
constexpr std::uintptr_t kReadField = 0x00602850;      // protocol: n bytes at a cursor
constexpr std::uintptr_t kAppendField = 0x006027f0;
constexpr std::uintptr_t kAppendDword = 0x006038e0;
constexpr std::uintptr_t kZeroSixDwords = 0x005ec1e0;  // CGamePlayerStatus's constructor
constexpr std::uint32_t kGamePlayerStatusBytes = 0x18;

SocketAddress* Address(void* self) {
    return static_cast<SocketAddress*>(self);
}

// The parts all three constructors share: the CAddress vtable, the loader,
// an empty host name with `allocator`.
void BeginAddress(SocketAddress* self, std::uint8_t allocator) {
    self->vtable = vtables::kCAddress;
    Lobby_CWinsockLoader_Construct(&self->family, nullptr);
    self->host.allocator = allocator;
    self->host.ptr = nullptr;
    self->host.len = 0;
    self->host.res = 0;
}

std::uint8_t LowByte(std::uint32_t value) {
    return static_cast<std::uint8_t>(value);
}

std::uint8_t LowByte(const void* pointer) {
    return static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(pointer));
}

}  // namespace

// Purpose: Makes a lobby socket address from an IPv4 address and a port
// (host order).
void* __fastcall Lobby_CSocketAddress_Construct(s3re::game::lobby::SocketAddress* self, void*, std::uint32_t address, std::uint32_t port) {
    SocketAddress* a = Address(self);
    BeginAddress(a, LowByte(port));
    a->vtable = vtables::kCSocketAddress;
    a->family = kAfInet;
    a->port = static_cast<std::uint16_t>(Lobby_Winsock_htons(port));
    a->address = Lobby_Winsock_htonl(address);
    return self;
}

// Purpose: Makes a lobby socket address from a WinSock sockaddr (e.g. the
// sender of a received packet).
void* __fastcall Lobby_CSocketAddress_ConstructFromSockAddr(s3re::game::lobby::SocketAddress* self, void*, const void* sockaddr) {
    SocketAddress* a = Address(self);
    a->vtable = vtables::kCAddress;
    Lobby_CWinsockLoader_Construct(&a->family, nullptr);
    std::memcpy(&a->family, sockaddr, 16);
    a->host.allocator = LowByte(sockaddr);
    a->host.ptr = nullptr;
    a->host.len = 0;
    a->host.res = 0;
    a->vtable = vtables::kCSocketAddress;
    return self;
}

// Purpose: Copies a lobby socket address (the sockaddr and the host name).
s3re::game::lobby::SocketAddress* __fastcall Lobby_CSocketAddress_Copy(lobby::SocketAddress* self, void*, const s3re::game::lobby::SocketAddress* other) {
    SocketAddress* a = self;
    const auto* o = other;
    a->vtable = vtables::kCAddress;
    Lobby_CWinsockLoader_Construct(&a->family, nullptr);
    std::memcpy(&a->family, &o->family, 16);
    const std::uint8_t allocator = LowByte(other);
    msvc6::String_FromSubstr(&a->host, nullptr, &o->host, 0, g_stringNpos.get(), &allocator);
    a->vtable = vtables::kCSocketAddress;
    return self;
}

// Purpose: Sets the port of a lobby socket address (host order in).
void __fastcall Lobby_CSocketAddress_SetPort(lobby::SocketAddress* self, void*, std::uint32_t port) {
    const std::uint32_t network = Lobby_Winsock_htons(port);
    self->port = static_cast<std::uint16_t>(network);
}

// Purpose: The address as a WinSock sockaddr, after resolving a pending
// host name.
void* __fastcall Lobby_CSocketAddress_GetSockAddr(lobby::SocketAddress* self, void*) {
    self->Resolve();
    return &self->family;
}

// Purpose: A copy of the address as a WinSock sockaddr, after resolving a
// pending host name (the lobby messages that carry an address).
void* __fastcall Lobby_CSocketAddress_CopySockAddr(lobby::SocketAddress* self, void*, void* result) {
    self->Resolve();
    std::memcpy(result, &self->family, 16);
    return result;
}

// Purpose: The socket address's virtual slot 0 (forwards to 0x5ed220).
std::uint32_t __fastcall Lobby_CSocketAddress_vf00(lobby::SocketAddress* self, void*, const s3re::game::lobby::SocketAddress* a) {
    return self->Equal(a);
}

// Purpose: Constructor of a lobby group description (an empty address,
// a null GUID).
void* __fastcall Lobby_CGroupInfo_Construct(void* self, void*) {
    Lobby_CSocketAddress_Construct(static_cast<s3re::game::lobby::SocketAddress*>(self), nullptr, 0, 0);
    auto* g = static_cast<GroupInfo*>(self);
    std::memcpy(g->guid, &g_guidNull.get(), sizeof(g->guid));
    g->a34 = 0;
    return self;
}

// Purpose: Constructor of a lobby group entry (a group description with
// two more values, cleared).
void* __fastcall Lobby_CGroupEntry_Construct(void* self, void*) {
    Lobby_CSocketAddress_Construct(static_cast<s3re::game::lobby::SocketAddress*>(self), nullptr, 0, 0);
    auto* g = static_cast<GroupEntry*>(self);
    std::memcpy(g->info.guid, &g_guidNull.get(), sizeof(g->info.guid));
    g->info.a34 = 0;
    g->a40 = 0;
    g->a44 = 0;
    return self;
}

// Purpose: Copy constructor of a lobby group entry (the two extra values
// are cleared, not copied).
void* __fastcall Lobby_CGroupEntry_Copy(void* self, void*, const void* other) {
    Lobby_CSocketAddress_Copy(reinterpret_cast<lobby::SocketAddress*>(self), nullptr, reinterpret_cast<const s3re::game::lobby::SocketAddress*>(other));
    auto* g = static_cast<GroupEntry*>(self);
    const auto* o = static_cast<const GroupEntry*>(other);
    std::memcpy(g->info.guid, o->info.guid, sizeof(g->info.guid));
    g->info.a34 = o->info.a34;
    g->info.a38 = o->info.a38;
    g->info.a3c = o->info.a3c;
    g->a40 = 0;
    g->a44 = 0;
    return self;
}

namespace {

std::uint32_t ReadDwordAt(void* self, std::uint32_t* cursor) {
    return (reinterpret_cast<framework::CLMGeneric*>(self))->ReadDword(reinterpret_cast<std::int32_t*>(cursor));
}

constexpr std::uint32_t kFirstField = 4;   // after the message header
constexpr std::uint32_t kSecondField = 8;
constexpr std::uint32_t kThirdField = 12;

}  // namespace

// Purpose (the four readers): a dword field of a received lobby message.
std::uint32_t __fastcall Lobby_ReadMessageDword(s3re::game::framework::CLMGeneric* self, void*) {
    return ReadDwordAt(self, nullptr);
}
std::uint32_t __fastcall Lobby_ReadMessageDword4(s3re::game::framework::CLMGeneric* self, void*) {
    std::uint32_t cursor = kFirstField;
    return ReadDwordAt(self, &cursor);
}
std::uint32_t __fastcall Lobby_ReadMessageDword8(s3re::game::framework::CLMGeneric* self, void*) {
    std::uint32_t cursor = kSecondField;
    return ReadDwordAt(self, &cursor);
}
std::uint32_t __fastcall Lobby_ReadMessageDword12(s3re::game::framework::CLMGeneric* self, void*) {
    std::uint32_t cursor = kThirdField;
    return ReadDwordAt(self, &cursor);
}

// Purpose: Appends a block of bytes with its size in front to a lobby
// message.
void __fastcall Lobby_AppendSizedBlock(framework::CLMGeneric* self, void*, const void* bytes, std::uint32_t size) {
    self->WriteDword(size);
    self->Write(bytes, size);
}

// Purpose: Reads a game player's status record (0x18 bytes) from a lobby
// message.
void* __fastcall Lobby_ReadGamePlayerStatus(s3re::game::framework::CLMGeneric* self, void*, void* result) {
    std::uint32_t status[kGamePlayerStatusBytes / 4];
    S3RE_CALL(kZeroSixDwords, Lobby_ZeroSixDwords_5ec1e0)(status, nullptr);
    self->Read(status, kGamePlayerStatusBytes,
               nullptr);  // ret 0xc
    std::memcpy(result, status, kGamePlayerStatusBytes);
    return result;
}

// Purpose: Compares two lobby image descriptions (their two ids).
std::uint32_t __fastcall Lobby_CImageDescription_Equal(const void* self, void*, const void* other) {
    const auto* a = static_cast<const std::uint32_t*>(self);
    const auto* b = static_cast<const std::uint32_t*>(other);
    return a[0] == b[0] && a[1] == b[1] ? 1 : 0;
}

// Purpose: Compares two lobby game-player status records (all six values).
std::uint32_t __fastcall Lobby_CGamePlayerStatus_Equal(const void* self, void*, const void* other) {
    const auto* a = static_cast<const std::uint32_t*>(self);
    const auto* b = static_cast<const std::uint32_t*>(other);
    for (int k = 0; k < 6; ++k) {
        if (a[k] != b[k]) {
            return 0;
        }
    }
    return 1;
}

// Purpose: Orders lobby game-player status records (by the first value,
// then the second; the sorted vector of statuses).
std::uint32_t __fastcall Lobby_CGamePlayerStatus_Less(const void* self, void*, const void* other) {
    const auto* a = static_cast<const std::int32_t*>(self);
    const auto* b = static_cast<const std::int32_t*>(other);
    if (a[0] != b[0]) {
        const std::uint32_t upper = static_cast<std::uint32_t>(a[0]) & 0xFFFFFF00u;  // EAX held this->+0
        return upper | (a[0] < b[0] ? 1u : 0u);
    }
    return a[1] < b[1] ? 1u : 0u;
}

using SetPortFn = std::uint32_t(__fastcall*)(void*, void*, std::uint32_t);
using ThisFn = void*(__fastcall*)(void*, void*);
using ReadFn = std::uint32_t(__fastcall*)(framework::CLMGeneric*, void*);
using BlockFn = std::uint32_t(__fastcall*)(s3re::game::framework::CLMGeneric*, void*, const void*, std::uint32_t);
using EqualFn = std::uint32_t(__fastcall*)(const void*, void*, const void*);

using AddressFn = decltype(&Lobby_CSocketAddress_Construct);
S3RE_HOOK(0x005ec9f0, Lobby_CSocketAddress_Construct, AddressFn, Original_Lobby_CSocketAddress_Construct,
          Lobby_CSocketAddress_Construct);
S3RE_HOOK(0x005ecd00, Lobby_CSocketAddress_ConstructFromSockAddr, decltype(&Lobby_CSocketAddress_ConstructFromSockAddr),
          Original_Lobby_CSocketAddress_ConstructFromSockAddr, Lobby_CSocketAddress_ConstructFromSockAddr);
S3RE_HOOK(0x005ecd50, Lobby_CSocketAddress_Copy, decltype(&Lobby_CSocketAddress_Copy), Original_Lobby_CSocketAddress_Copy,
          Lobby_CSocketAddress_Copy);
S3RE_HOOK(0x005ecec0, Lobby_CSocketAddress_SetPort,decltype(&Lobby_CSocketAddress_SetPort), Original_Lobby_CSocketAddress_SetPort,
          Lobby_CSocketAddress_SetPort);
S3RE_HOOK(0x005ed200, Lobby_CSocketAddress_GetSockAddr, decltype(&Lobby_CSocketAddress_GetSockAddr), Original_Lobby_CSocketAddress_GetSockAddr,
          Lobby_CSocketAddress_GetSockAddr);
S3RE_HOOK(0x005ed1d0, Lobby_CSocketAddress_CopySockAddr, decltype(&Lobby_CSocketAddress_CopySockAddr), Original_Lobby_CSocketAddress_CopySockAddr,
          Lobby_CSocketAddress_CopySockAddr);
S3RE_HOOK(0x005ed210, Lobby_CSocketAddress_vf00, decltype(&Lobby_CSocketAddress_vf00), Original_Lobby_CSocketAddress_vf00,
          Lobby_CSocketAddress_vf00);
S3RE_HOOK(0x005e2d20, Lobby_CGroupInfo_Construct, decltype(&Lobby_CGroupInfo_Construct), Original_Lobby_CGroupInfo_Construct,
          Lobby_CGroupInfo_Construct);
S3RE_HOOK(0x005e3aa0, Lobby_CGroupEntry_Construct, decltype(&Lobby_CGroupEntry_Construct), Original_Lobby_CGroupEntry_Construct,
          Lobby_CGroupEntry_Construct);
using PointerFn = decltype(&Lobby_CGroupEntry_Copy);
S3RE_HOOK(0x005e3af0, Lobby_CGroupEntry_Copy, PointerFn, Original_Lobby_CGroupEntry_Copy, Lobby_CGroupEntry_Copy);
S3RE_HOOK(0x005e9b60, Lobby_ReadMessageDword, decltype(&Lobby_ReadMessageDword), Original_Lobby_ReadMessageDword, Lobby_ReadMessageDword);
S3RE_HOOK(0x005eb160, Lobby_ReadMessageDword4, decltype(&Lobby_ReadMessageDword4), Original_Lobby_ReadMessageDword4, Lobby_ReadMessageDword4);
S3RE_HOOK(0x005eb180, Lobby_ReadMessageDword8, decltype(&Lobby_ReadMessageDword8), Original_Lobby_ReadMessageDword8, Lobby_ReadMessageDword8);
S3RE_HOOK(0x005eb1a0, Lobby_ReadMessageDword12, decltype(&Lobby_ReadMessageDword12), Original_Lobby_ReadMessageDword12,
          Lobby_ReadMessageDword12);
S3RE_HOOK(0x005e3c90, Lobby_AppendSizedBlock, decltype(&Lobby_AppendSizedBlock), Original_Lobby_AppendSizedBlock, Lobby_AppendSizedBlock);
using ResultFn = decltype(&Lobby_ReadGamePlayerStatus);
S3RE_HOOK(0x005ebf10, Lobby_ReadGamePlayerStatus, ResultFn, Original_Lobby_ReadGamePlayerStatus,
          Lobby_ReadGamePlayerStatus);
S3RE_HOOK(0x005ebfd0, Lobby_CImageDescription_Equal, decltype(&Lobby_CImageDescription_Equal), Original_Lobby_CImageDescription_Equal,
          Lobby_CImageDescription_Equal);
S3RE_HOOK(0x005ec200, Lobby_CGamePlayerStatus_Equal, decltype(&Lobby_CGamePlayerStatus_Equal), Original_Lobby_CGamePlayerStatus_Equal,
          Lobby_CGamePlayerStatus_Equal);
S3RE_HOOK(0x005ec250, Lobby_CGamePlayerStatus_Less, decltype(&Lobby_CGamePlayerStatus_Less), Original_Lobby_CGamePlayerStatus_Less,
          Lobby_CGamePlayerStatus_Less);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests. The WinSock pointers are recording fakes for htons/htonl (the
// loader's flags set, so it does nothing); the callees of other groups
// (Resolve 0x5ed710, 0x5ed220, the protocol readers/appenders 0x602e20,
// 0x602850, 0x6027f0, 0x6038e0) are recording stubs whose results (and the
// bytes the field reader writes) come from the case. Objects: two copies
// of the same random bytes (with a guard after them); the other object's
// host name a fresh buffer (or none) with a random count byte. Compared:
// EAX (as an offset from the object, when it points into it), the object
// bytes (the host name's buffer by contents and count byte), the stub calls
// (pointers into the object or the stack replaced by markers).
// ---------------------------------------------------------------------------

namespace {

std::uint32_t __stdcall FakeHtons(std::uint32_t value) {
    return ((value & 0xff) << 8) | ((value >> 8) & 0xff) | 0xabcd0000u;
}

std::uint32_t __stdcall FakeHtonl(std::uint32_t value) {
    return ((value & 0xff) << 24 | (value & 0xff00) << 8 | (value >> 8 & 0xff00) | value >> 24) ^ 0x01020304u;
}

constexpr std::size_t kObjectBytes = 0x48 + 16;  // the largest record and a guard

struct Run {
    std::uint32_t eax;
    std::uint8_t object[kObjectBytes];
    std::vector<test::StubCall> calls;
    bool hostShared;
    std::uint8_t hostCount;
    std::uint8_t otherCount;
    std::uint32_t hostBytes[16];
};

std::uint32_t g_stubCase = 0;

std::uint32_t StubValue(std::uint32_t salt) {
    std::uint32_t h = g_stubCase ^ (salt * 0x9E3779B9u);
    h ^= h >> 15;
    h *= 0x2c1b3c6du;
    return h ^ (h >> 12);
}

// Replaces values that are addresses inside `base` (size) or on the stack
// by markers, so that both frames' calls compare.
std::uint32_t Normalize(std::uint32_t value, const void* base, std::size_t size) {
    const auto b = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(base));
    if (value - b < size) {
        return 0xB0000000u + (value - b);
    }
    std::uint8_t local = 0;
    const auto stack = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&local));
    if (value - (stack - 0x10000u) < 0x20000u) {
        return 0x5EEEEEEEu;  // a local of the caller's frame
    }
    return value;
}

using Call = std::uint32_t (*)(bool original, void* object, const void* other, std::uint32_t a, std::uint32_t b);

int Compare(test::Context& ctx, const Call* calls, int count, int cases) {
    // The loader does nothing (tried set); htons/htonl through fakes.
    std::uint8_t savedTried = g_winsockLoadTried.get();
    void* savedEntries[17];
    std::memcpy(savedEntries, &g_winsockEntryPoints.get(), sizeof(savedEntries));
    g_winsockLoadTried.get() = 1;
    g_winsockEntryPoints.get()[3] = reinterpret_cast<void*>(&FakeHtonl);
    g_winsockEntryPoints.get()[4] = reinterpret_cast<void*>(&FakeHtons);

    test::CalleeStubs stubs;
    stubs.Install<0, kResolve>();
    stubs.Install<1, kSocketAddressVf00>([](game::CGameData*, std::uint32_t, const std::uint32_t*) {
        return StubValue(1);
    });
    stubs.Install<1, kReadDword>([](game::CGameData*, std::uint32_t, const std::uint32_t*) { return StubValue(2); });
    stubs.Install<3, kReadField>([](game::CGameData*, std::uint32_t, const std::uint32_t* args) {
        auto* out = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[0]));
        for (std::uint32_t k = 0; k < args[1] / 4; ++k) {
            out[k] = StubValue(10 + k);
        }
        return 0u;
    });
    stubs.Install<2, kAppendField>([](game::CGameData*, std::uint32_t, const std::uint32_t*) { return StubValue(3); });
    stubs.Install<1, kAppendDword>([](game::CGameData*, std::uint32_t, const std::uint32_t*) { return StubValue(4); });

    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        const int which = static_cast<int>(ctx.rng().Below(static_cast<std::uint32_t>(count)));
        g_stubCase = ctx.rng().Next32();
        std::uint8_t start[kObjectBytes];
        ctx.rng().Fill(start, sizeof(start));
        std::uint8_t otherBytes[0x48];
        ctx.rng().Fill(otherBytes, sizeof(otherBytes));
        const bool hasHost = ctx.rng().Chance(3, 4);
        const std::uint32_t hostLength = hasHost ? ctx.rng().Below(30) : 0;
        static constexpr std::uint8_t kCounts[] = {0, 0, 1, 5, 0xfd, 0xfe, 0xff};
        const std::uint8_t hostCount = kCounts[ctx.rng().Below(sizeof(kCounts))];
        char hostText[32];
        for (std::uint32_t k = 0; k < hostLength; ++k) {
            hostText[k] = static_cast<char>('a' + ctx.rng().Below(26));
        }
        const std::uint32_t a = ctx.rng().Chance(1, 4) ? ctx.rng().Below(0x10000) : ctx.rng().Next32();
        const std::uint32_t b = ctx.rng().Next32();
        Run runs[2];
        for (int k = 0; k < 2; ++k) {
            Run& run = runs[k];
            std::uint8_t other[0x48];
            std::memcpy(other, otherBytes, sizeof(other));
            char* buffer = nullptr;
            auto* host = reinterpret_cast<String*>(other + 0x14);
            if (hasHost) {
                buffer = static_cast<char*>(msvc6::GameOperatorNew(hostLength + 2));
                buffer[0] = static_cast<char>(hostCount);
                std::memcpy(buffer + 1, hostText, hostLength);
                buffer[1 + hostLength] = 0;
                host->ptr = buffer + 1;
                host->len = hostLength;
                host->res = hostLength;
            } else {
                host->ptr = nullptr;
                host->len = 0;
                host->res = 0;
            }
            std::memcpy(run.object, start, sizeof(start));
            run.eax = calls[which](k == 0, run.object, other, a, b);
            run.eax = Normalize(run.eax, run.object, sizeof(run.object));
            run.calls = stubs.Take();
            for (test::StubCall& call : run.calls) {
                call.self = Normalize(call.self, run.object, sizeof(run.object));
                for (std::uint32_t& arg : call.args) {
                    arg = Normalize(arg, run.object, sizeof(run.object));
                }
            }
            run.otherCount = hasHost ? static_cast<std::uint8_t>(buffer[0]) : 0;
            // The copied host name: shared with the other's buffer, or its own.
            auto* mine = reinterpret_cast<String*>(run.object + 0x14);
            run.hostShared = which == 2 && mine->ptr != nullptr && mine->ptr == host->ptr;
            run.hostCount = 0;
            std::memset(run.hostBytes, 0, sizeof(run.hostBytes));
            if (which == 2 || which == 8) {
                if (mine->ptr != nullptr) {
                    run.hostCount = static_cast<std::uint8_t>(mine->ptr[-1]);
                    std::memcpy(run.hostBytes, mine->ptr, mine->len + 1);
                }
                mine->ptr = nullptr;  // compared through hostBytes
            }
        }
        bool same = S3RE_EXPECT_EQ(runs[0].eax, runs[1].eax);
        same &= S3RE_EXPECT_MEM_EQ(runs[0].object, runs[1].object, kObjectBytes);
        same &= S3RE_EXPECT(runs[0].calls == runs[1].calls);
        same &= S3RE_EXPECT_EQ(runs[0].hostShared, runs[1].hostShared);
        same &= S3RE_EXPECT_EQ(runs[0].hostCount, runs[1].hostCount);
        same &= S3RE_EXPECT_EQ(runs[0].otherCount, runs[1].otherCount);
        same &= S3RE_EXPECT_MEM_EQ(runs[0].hostBytes, runs[1].hostBytes, sizeof(runs[0].hostBytes));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, function %d", i, which);
            ++failures;
        }
    }

    std::memcpy(&g_winsockEntryPoints.get(), savedEntries, sizeof(savedEntries));
    g_winsockLoadTried.get() = savedTried;
    return failures;
}

template <typename Fn>
Fn Pick(bool original, Fn originalFn, Fn ours) {
    return original ? originalFn : ours;
}

std::uint32_t U(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::uint32_t CallConstruct(bool o, void* obj, const void*, std::uint32_t a, std::uint32_t b) {
    return U(Pick<AddressFn>(o, test::AnyFunction(Original_Lobby_CSocketAddress_Construct), test::AnyFunction(&Lobby_CSocketAddress_Construct))(static_cast<s3re::game::lobby::SocketAddress*>(obj), nullptr,
                                                                                                           a, b));
}
std::uint32_t CallFromSockAddr(bool o, void* obj, const void* other, std::uint32_t, std::uint32_t) {
    return U(Pick<PointerFn>(o, test::AnyFunction(Original_Lobby_CSocketAddress_ConstructFromSockAddr),
                             test::AnyFunction(&Lobby_CSocketAddress_ConstructFromSockAddr))(obj, nullptr, other));
}
std::uint32_t CallCopy(bool o, void* obj, const void* other, std::uint32_t, std::uint32_t) {
    return U(Pick<decltype(&Lobby_CSocketAddress_Copy)>(o, Original_Lobby_CSocketAddress_Copy, &Lobby_CSocketAddress_Copy)(reinterpret_cast<lobby::SocketAddress*>(obj), nullptr, reinterpret_cast<const s3re::game::lobby::SocketAddress*>(other)));
}
std::uint32_t CallSetPort(bool o, void* obj, const void*, std::uint32_t a, std::uint32_t) {
    Pick<decltype(&Lobby_CSocketAddress_SetPort)>(o, Original_Lobby_CSocketAddress_SetPort, &Lobby_CSocketAddress_SetPort)(reinterpret_cast<lobby::SocketAddress*>(obj), nullptr, a);
    return 0;
}
std::uint32_t CallGetSockAddr(bool o, void* obj, const void*, std::uint32_t, std::uint32_t) {
    return U(Pick<decltype(&Lobby_CSocketAddress_GetSockAddr)>(o, Original_Lobby_CSocketAddress_GetSockAddr, &Lobby_CSocketAddress_GetSockAddr)(reinterpret_cast<lobby::SocketAddress*>(obj),
                                                                                                           nullptr));
}
std::uint32_t CallVf00(bool o, void* obj, const void*, std::uint32_t a, std::uint32_t) {
    return Pick<decltype(&Lobby_CSocketAddress_vf00)>(o, Original_Lobby_CSocketAddress_vf00, &Lobby_CSocketAddress_vf00)(reinterpret_cast<lobby::SocketAddress*>(obj), nullptr, reinterpret_cast<const s3re::game::lobby::SocketAddress*>(a));
}
std::uint32_t CallGroupInfo(bool o, void* obj, const void*, std::uint32_t, std::uint32_t) {
    return U(Pick<ThisFn>(o, Original_Lobby_CGroupInfo_Construct, &Lobby_CGroupInfo_Construct)(obj, nullptr));
}
std::uint32_t CallGroupEntry(bool o, void* obj, const void*, std::uint32_t, std::uint32_t) {
    return U(Pick<ThisFn>(o, Original_Lobby_CGroupEntry_Construct, &Lobby_CGroupEntry_Construct)(obj, nullptr));
}
std::uint32_t CallGroupEntryCopy(bool o, void* obj, const void* other, std::uint32_t, std::uint32_t) {
    return U(Pick<PointerFn>(o, Original_Lobby_CGroupEntry_Copy, &Lobby_CGroupEntry_Copy)(obj, nullptr, other));
}
std::uint32_t CallRead(bool o, void* obj, const void*, std::uint32_t, std::uint32_t) {
    return Pick<ReadFn>(o, Original_Lobby_ReadMessageDword, &Lobby_ReadMessageDword)(static_cast<framework::CLMGeneric*>(obj), nullptr);
}
std::uint32_t CallRead4(bool o, void* obj, const void*, std::uint32_t, std::uint32_t) {
    return Pick<ReadFn>(o, Original_Lobby_ReadMessageDword4, &Lobby_ReadMessageDword4)(static_cast<framework::CLMGeneric*>(obj), nullptr);
}
std::uint32_t CallRead8(bool o, void* obj, const void*, std::uint32_t, std::uint32_t) {
    return Pick<ReadFn>(o, Original_Lobby_ReadMessageDword8, &Lobby_ReadMessageDword8)(static_cast<framework::CLMGeneric*>(obj), nullptr);
}
std::uint32_t CallRead12(bool o, void* obj, const void*, std::uint32_t, std::uint32_t) {
    return Pick<ReadFn>(o, Original_Lobby_ReadMessageDword12, &Lobby_ReadMessageDword12)(static_cast<framework::CLMGeneric*>(obj), nullptr);
}
std::uint32_t CallAppendBlock(bool o, void* obj, const void* other, std::uint32_t a, std::uint32_t) {
    return Pick<BlockFn>(o, test::AnyFunction(Original_Lobby_AppendSizedBlock), test::AnyFunction(&Lobby_AppendSizedBlock))(reinterpret_cast<s3re::game::framework::CLMGeneric*>(obj), nullptr, other, a);
}
std::uint32_t CallReadStatus(bool o, void* obj, const void*, std::uint32_t, std::uint32_t) {
    // The result into the object's second half (+0x24).
    return U(Pick<ResultFn>(o, test::AnyFunction(Original_Lobby_ReadGamePlayerStatus), test::AnyFunction(&Lobby_ReadGamePlayerStatus))(
        static_cast<s3re::game::framework::CLMGeneric*>(obj), nullptr, static_cast<std::uint8_t*>(obj) + 0x24));
}
std::uint32_t CallImageEqual(bool o, void* obj, const void* other, std::uint32_t a, std::uint32_t) {
    // Sometimes equal ids: the other's first dwords copied from the object.
    auto* p = static_cast<std::uint32_t*>(const_cast<void*>(other));
    if ((a & 3) != 0) {
        p[0] = static_cast<const std::uint32_t*>(obj)[0];
    }
    if ((a & 5) != 0) {
        p[1] = static_cast<const std::uint32_t*>(obj)[1];
    }
    return Pick<EqualFn>(o, Original_Lobby_CImageDescription_Equal, &Lobby_CImageDescription_Equal)(obj, nullptr,
                                                                                                     other);
}

// The status comparisons: the other's six dwords partly copied from the
// object (bits of `a` choose which), so that equal and tied records occur.
void MakeSimilar(const void* obj, const void* other, std::uint32_t a) {
    auto* p = static_cast<std::uint32_t*>(const_cast<void*>(other));
    for (int k = 0; k < 6; ++k) {
        if ((a >> k & 1) != 0 || (a & 0xC0) == 0xC0) {
            p[k] = static_cast<const std::uint32_t*>(obj)[k];
        }
    }
}
std::uint32_t CallStatusEqual(bool o, void* obj, const void* other, std::uint32_t a, std::uint32_t) {
    MakeSimilar(obj, other, a);
    return Pick<EqualFn>(o, Original_Lobby_CGamePlayerStatus_Equal, &Lobby_CGamePlayerStatus_Equal)(obj, nullptr,
                                                                                                     other);
}
std::uint32_t CallStatusLess(bool o, void* obj, const void* other, std::uint32_t a, std::uint32_t) {
    MakeSimilar(obj, other, a);
    return Pick<EqualFn>(o, Original_Lobby_CGamePlayerStatus_Less, &Lobby_CGamePlayerStatus_Less)(obj, nullptr,
                                                                                                   other);
}

std::uint32_t CallCopySockAddr(bool o, void* obj, const void*, std::uint32_t, std::uint32_t) {
    return U(Pick<decltype(&Lobby_CSocketAddress_CopySockAddr)>(o, Original_Lobby_CSocketAddress_CopySockAddr, &Lobby_CSocketAddress_CopySockAddr)(reinterpret_cast<lobby::SocketAddress*>(obj), nullptr, static_cast<std::uint8_t*>(obj) + 0x30));
}

const Call kCalls[] = {&CallConstruct,   &CallFromSockAddr, &CallCopy,       &CallSetPort,    &CallGetSockAddr,
                       &CallVf00,        &CallGroupInfo,    &CallGroupEntry, &CallGroupEntryCopy, &CallRead,
                       &CallRead4,       &CallRead8,        &CallRead12,     &CallAppendBlock, &CallReadStatus,
                       &CallImageEqual,  &CallStatusEqual,  &CallStatusLess, &CallCopySockAddr};

// Wrong: the group entry's copy also copies +0x40.
std::uint32_t CallWrongGroupEntryCopy(bool o, void* obj, const void* other, std::uint32_t a, std::uint32_t b) {
    const std::uint32_t r = CallGroupEntryCopy(o, obj, other, a, b);
    if (!o) {
        static_cast<GroupEntry*>(obj)->a40 = static_cast<const GroupEntry*>(other)->a40;
    }
    return r;
}

}  // namespace

S3RE_TEST(LobbySocketAddress_MatchOriginal) {
    Compare(ctx, kCalls, static_cast<int>(std::size(kCalls)), 8000);
}

S3RE_TEST(LobbySocketAddress_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Call calls[std::size(kCalls)];
    std::copy(std::begin(kCalls), std::end(kCalls), calls);
    calls[8] = &CallWrongGroupEntryCopy;
    S3RE_EXPECT(Compare(probe, calls, static_cast<int>(std::size(calls)), 3000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
