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
// IsEqual (0x005ed210, was vf00; slot 0) (a) ret 4: forwards to 0x5ed220(a) (thiscall).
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

#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t* __fastcall Lobby_CGamePlayerStatus_Construct(std::uint32_t* self, void*);  // game/framework/framework_helpers.cpp
}  // namespace s3re::game

namespace s3re::game {

lobby::CWinsockLoader* __fastcall Lobby_CWinsockLoader_Construct(lobby::CWinsockLoader* self, void* edx);
std::uint32_t __fastcall Lobby_Winsock_htonl(std::uint32_t value);
std::uint32_t __fastcall Lobby_Winsock_htons(std::uint32_t value);

namespace {

using msvc6::String;

using lobby::SocketAddress;

constexpr std::uint16_t kAfInet = 2;
constexpr std::uint32_t kSockAddrBytes = 16;
constexpr std::uintptr_t kResolve = 0x005ed710;        // CSocketAddress: resolve the host name
constexpr std::uintptr_t kSocketAddressVf00 = 0x005ed220;
constexpr std::uintptr_t kReadDword = 0x00602e20;      // protocol: the dword at a cursor
constexpr std::uintptr_t kReadField = 0x00602850;      // protocol: n bytes at a cursor
constexpr std::uintptr_t kAppendField = 0x006027f0;
constexpr std::uintptr_t kAppendDword = 0x006038e0;
constexpr std::uintptr_t kZeroSixDwords = 0x005ec1e0;  // CGamePlayerStatus's constructor
constexpr std::uint32_t kGamePlayerStatusBytes = 0x18;

// An empty host name with `allocator`.
void EmptyHost(String* host, std::uint8_t allocator) {
    host->allocator = allocator;
    host->ptr = nullptr;
    host->len = 0;
    host->res = 0;
}

std::uint8_t LowByte(std::uint32_t value) {
    return static_cast<std::uint8_t>(value);
}

}  // namespace

lobby::CAddress::CAddress() {
    S3RE_ORIGINAL_VTABLE(this, kCAddress);
}

lobby::SocketAddress::SocketAddress(std::uint32_t address_, std::uint32_t port_) {
    S3RE_ORIGINAL_VTABLE(this, kCSocketAddress);
    Lobby_CWinsockLoader_Construct(this, nullptr);
    EmptyHost(&host, LowByte(port_));
    family = kAfInet;
    port = static_cast<std::uint16_t>(Lobby_Winsock_htons(port_));
    address = Lobby_Winsock_htonl(address_);
}

lobby::SocketAddress::SocketAddress(const void* sockaddr) {
    S3RE_ORIGINAL_VTABLE(this, kCSocketAddress);
    Lobby_CWinsockLoader_Construct(this, nullptr);
    std::memcpy(&family, sockaddr, kSockAddrBytes);
    EmptyHost(&host, msvc6::AllocatorByteFrom(sockaddr));
}

lobby::SocketAddress::SocketAddress(const SocketAddress& other) : CAddress() {
    S3RE_ORIGINAL_VTABLE(this, kCSocketAddress);
    Lobby_CWinsockLoader_Construct(this, nullptr);
    std::memcpy(&family, &other.family, kSockAddrBytes);
    const std::uint8_t allocator = msvc6::AllocatorByteFrom(&other);
    msvc6::String_FromSubstr(&host, nullptr, &other.host, 0, g_stringNpos.get(), &allocator);
}

// Purpose: Makes a lobby socket address from an IPv4 address and a port
// (host order).
void* __fastcall Lobby_CSocketAddress_Construct(s3re::game::lobby::SocketAddress* self, void*, std::uint32_t address, std::uint32_t port) {
    return ::new (self) SocketAddress(address, port);
}

// Purpose: Makes a lobby socket address from a WinSock sockaddr (e.g. the
// sender of a received packet).
lobby::SocketAddress* __fastcall Lobby_CSocketAddress_ConstructFromSockAddr(s3re::game::lobby::SocketAddress* self, void*, const void* sockaddr) {
    return ::new (self) SocketAddress(sockaddr);
}

// Purpose: Copies a lobby socket address (the sockaddr and the host name).
s3re::game::lobby::SocketAddress* __fastcall Lobby_CSocketAddress_Copy(lobby::SocketAddress* self, void*, const s3re::game::lobby::SocketAddress* other) {
    return ::new (self) SocketAddress(*other);
}

// Purpose: Sets the port of a lobby socket address (host order in).
void __fastcall Lobby_CSocketAddress_SetPortNumber(lobby::SocketAddress* self, void*, std::uint32_t port) {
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

// Purpose: The socket address's virtual slot 0: tells whether two
// addresses are the same (Equal, 0x5ed220).
std::uint32_t __fastcall Lobby_CSocketAddress_IsEqual(lobby::SocketAddress* self, void*, const s3re::game::lobby::SocketAddress* a) {
    return self->Equal(a);
}

// Purpose: Constructor of a lobby group description (an empty address,
// a null GUID).
s3re::game::lobby::GroupRecord* __fastcall Lobby_CGroupInfo_Construct(s3re::game::lobby::GroupRecord* self, void*) {
    Lobby_CSocketAddress_Construct(self->address.get(), nullptr, 0, 0);
    std::memcpy(self->guid, &g_guidNull.get(), sizeof(self->guid));
    self->version = 0;
    return self;
}

// Purpose: Constructor of a lobby group entry (a group description with
// two more values, cleared).
s3re::game::lobby::GroupRecord* __fastcall Lobby_CGroupEntry_Construct(s3re::game::lobby::GroupRecord* self, void*) {
    Lobby_CSocketAddress_Construct(self->address.get(), nullptr, 0, 0);
    std::memcpy(self->guid, &g_guidNull.get(), sizeof(self->guid));
    self->version = 0;
    self->flags = 0;
    self->league = 0;
    return self;
}

// Purpose: Copy constructor of a lobby group entry (the two extra values
// are cleared, not copied).
s3re::game::lobby::GroupRecord* __fastcall Lobby_CGroupEntry_Copy(s3re::game::lobby::GroupRecord* self, void*, const s3re::game::lobby::GroupRecord* other) {
    Lobby_CSocketAddress_Copy(self->address.get(), nullptr, other->address.get());
    std::memcpy(self->guid, other->guid, sizeof(self->guid));
    self->version = other->version;
    self->build[0] = other->build[0];
    self->build[1] = other->build[1];
    self->flags = 0;
    self->league = 0;
    return self;
}

namespace {

constexpr std::int32_t kFirstField = 4;   // after the message header
constexpr std::int32_t kSecondField = 8;
constexpr std::int32_t kThirdField = 12;

}  // namespace

// Purpose (the four readers): a dword field of a received lobby message.
std::uint32_t __fastcall Lobby_ReadMessageDword(s3re::game::framework::CLMGeneric* self, void*) {
    return self->ReadDword(nullptr);
}
std::uint32_t __fastcall Lobby_ReadMessageDword4(s3re::game::framework::CLMGeneric* self, void*) {
    std::int32_t cursor = kFirstField;
    return self->ReadDword(&cursor);
}
std::uint32_t __fastcall Lobby_ReadMessageDword8(s3re::game::framework::CLMGeneric* self, void*) {
    std::int32_t cursor = kSecondField;
    return self->ReadDword(&cursor);
}
std::uint32_t __fastcall Lobby_ReadMessageDword12(s3re::game::framework::CLMGeneric* self, void*) {
    std::int32_t cursor = kThirdField;
    return self->ReadDword(&cursor);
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
    S3RE_CALL(kZeroSixDwords, Lobby_CGamePlayerStatus_Construct)(status, nullptr);
    self->Read(status, kGamePlayerStatusBytes,
               nullptr);  // ret 0xc
    std::memcpy(result, status, kGamePlayerStatusBytes);
    return result;
}

// Purpose: Compares two lobby image descriptions (their two ids).
std::uint32_t __fastcall Lobby_CImageDescription_Equal(const lobby::ImageDescription* self, void*, const lobby::ImageDescription* other) {
    return self->id == other->id && self->second == other->second ? 1 : 0;
}

// Purpose: Compares two lobby game-player status records (all six values).
std::uint32_t __fastcall Lobby_CGamePlayerStatus_Equal(const lobby::GamePlayerStatus* self, void*,
                                                       const lobby::GamePlayerStatus* other) {
    return self->player == other->player && self->lobbyId == other->lobbyId && self->team == other->team &&
                   self->race == other->race && self->unk10 == other->unk10 && self->flags == other->flags
               ? 1
               : 0;
}

// Purpose: Orders lobby game-player status records (by the first value,
// then the second; the sorted vector of statuses).
std::uint32_t __fastcall Lobby_CGamePlayerStatus_Less(const lobby::GamePlayerStatus* self, void*,
                                                      const lobby::GamePlayerStatus* other) {
    if (self->player != other->player) {
        const std::uint32_t upper = self->player & 0xFFFFFF00u;  // EAX held this->+0
        return upper | (static_cast<std::int32_t>(self->player) < static_cast<std::int32_t>(other->player) ? 1u : 0u);
    }
    return static_cast<std::int32_t>(self->lobbyId) < static_cast<std::int32_t>(other->lobbyId) ? 1u : 0u;
}

using ThisFn = void*(__fastcall*)(void*, void*);
using ReadFn = std::uint32_t(__fastcall*)(framework::CLMGeneric*, void*);
using BlockFn = std::uint32_t(__fastcall*)(s3re::game::framework::CLMGeneric*, void*, const void*, std::uint32_t);

using AddressFn = decltype(&Lobby_CSocketAddress_Construct);
S3RE_HOOK(0x005ec9f0, Lobby_CSocketAddress_Construct, AddressFn, Original_Lobby_CSocketAddress_Construct,
          Lobby_CSocketAddress_Construct);
S3RE_HOOK(0x005ecd00, Lobby_CSocketAddress_ConstructFromSockAddr, decltype(&Lobby_CSocketAddress_ConstructFromSockAddr),
          Original_Lobby_CSocketAddress_ConstructFromSockAddr, Lobby_CSocketAddress_ConstructFromSockAddr);
S3RE_HOOK(0x005ecd50, Lobby_CSocketAddress_Copy, decltype(&Lobby_CSocketAddress_Copy), Original_Lobby_CSocketAddress_Copy,
          Lobby_CSocketAddress_Copy);
S3RE_HOOK(0x005ecec0, Lobby_CSocketAddress_SetPortNumber,decltype(&Lobby_CSocketAddress_SetPortNumber), Original_Lobby_CSocketAddress_SetPortNumber,
          Lobby_CSocketAddress_SetPortNumber);
S3RE_HOOK(0x005ed200, Lobby_CSocketAddress_GetSockAddr, decltype(&Lobby_CSocketAddress_GetSockAddr), Original_Lobby_CSocketAddress_GetSockAddr,
          Lobby_CSocketAddress_GetSockAddr);
S3RE_HOOK(0x005ed1d0, Lobby_CSocketAddress_CopySockAddr, decltype(&Lobby_CSocketAddress_CopySockAddr), Original_Lobby_CSocketAddress_CopySockAddr,
          Lobby_CSocketAddress_CopySockAddr);
S3RE_HOOK(0x005ed210, Lobby_CSocketAddress_IsEqual, decltype(&Lobby_CSocketAddress_IsEqual), Original_Lobby_CSocketAddress_IsEqual,
          Lobby_CSocketAddress_IsEqual);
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

}  // namespace s3re::game
