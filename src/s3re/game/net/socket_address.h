#pragma once

// Lobby::CSocketAddress (net/lobby_socket_address.cpp): an IPv4 address and
// port, or a host name until it is resolved.

#include "msvc6/string.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::lobby {

struct SocketAddress;

// What gethostbyname returns (wsock32.dll's hostent, with the compiler's own
// alignment; the lobby loads its functions itself, lobby_winsock.cpp).
struct HostEnt {
    char* name;             // +0x00
    char** aliases;         // +0x04
    std::int16_t addressType;  // +0x08
    std::int16_t length;    // +0x0a of one address
    char** addresses;       // +0x0c
};
static_assert(offsetof(HostEnt, addresses) == 3 * sizeof(void*) && sizeof(HostEnt) == 4 * sizeof(void*));

#pragma pack(push, 1)
// Lobby::CWinsockLoader: an empty object whose constructor (0x5ec550) loads
// wsock32.dll the first time. The second base of CSocketAddress and
// CUDPSession: their constructors call it (0x5ec550 is hooked), at +0x04,
// where their first member lies too.
struct CWinsockLoader {};

// Lobby::CAddress (vtable 0x65d388): a network address of the lobby's
// protocol. Its only slot is pure; CSocketAddress is the only class below it,
// so the slot takes that class.
struct CAddress {
    CAddress();
    virtual std::uint32_t IsEqual(const SocketAddress* other) = 0;  // slot 0
};
static_assert(sizeof(CAddress) == sizeof(void*));

// Lobby::CSocketAddress (0x24 bytes; vtable 0x65d380): a real C++ virtual
// class (docs/virtual_classes_plan.md); its constructors are in
// lobby_socket_address.cpp and lobby_address_parse.cpp. +0x04..+0x13 is a
// sockaddr_in. The original's second base Lobby::CWinsockLoader (+0x04) is
// empty: its constructor is called in ours. The original's destructor (not
// virtual) only destroys `host`, which the code that owns an address does
// itself. Code that builds one explicitly through the hooked functions holds
// msvc6::ObjectBytes<SocketAddress>.
struct SocketAddress : CAddress, CWinsockLoader {
    S3RE_GAME_HEAP_OPERATORS
    SocketAddress(std::uint32_t address, std::uint32_t port);  // 0x5ec9f0 (host order)
    explicit SocketAddress(const void* sockaddr);              // 0x5ecd00
    explicit SocketAddress(const msvc6::String* text);         // 0x5eca70 "host:port"
    SocketAddress(const SocketAddress& other);                 // 0x5ecd50
    SocketAddress& operator=(const SocketAddress&) = delete;   // the original's is Assign (0x5ed590), a hooked function
    std::uint32_t IsEqual(const SocketAddress* other) override;  // slot 0: 0x5ed210

    // vptr                 // +0x00
    std::uint16_t family;   // +0x04 AF_INET
    std::uint16_t port;     // +0x06 network order
    std::uint32_t address;  // +0x08 network order
    std::uint8_t zero[8];   // +0x0c sockaddr_in's padding
    msvc6::String host;     // +0x14 the host name until resolved

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::lobby::SocketAddress* Assign(const s3re::game::lobby::SocketAddress* x);
    void* Construct(std::uint32_t address, std::uint32_t port);
    s3re::game::lobby::SocketAddress* ConstructFromSockAddr(const void* sockaddr);
    s3re::game::lobby::SocketAddress* ConstructFromText(const s3re::msvc6::String* text);
    s3re::game::lobby::SocketAddress* Copy(const s3re::game::lobby::SocketAddress* other);
    void* CopySockAddr(void* result);
    std::uint32_t Equal(const s3re::game::lobby::SocketAddress* other);
    void* GetSockAddr();
    s3re::msvc6::String* GetText(s3re::msvc6::String* result, std::uint32_t withPort);
    std::uint32_t Less(const s3re::game::lobby::SocketAddress* other);
    void Resolve();
    void SetPort(std::uint32_t port);
    // </generated methods>
};
#pragma pack(pop)
// The 16 bytes of the sockaddr_in are sent in lobby messages.
static_assert(offsetof(SocketAddress, family) == sizeof(CAddress));
static_assert(offsetof(SocketAddress, port) == offsetof(SocketAddress, family) + 2);
static_assert(offsetof(SocketAddress, address) == offsetof(SocketAddress, family) + 4);
static_assert(offsetof(SocketAddress, host) == offsetof(SocketAddress, family) + 16);
static_assert(sizeof(SocketAddress) == offsetof(SocketAddress, host) + sizeof(msvc6::String));
static_assert(sizeof(void*) != 4 || sizeof(SocketAddress) == 0x24);

}  // namespace s3re::game::lobby

#include "game/net/socket_address_methods.h"
