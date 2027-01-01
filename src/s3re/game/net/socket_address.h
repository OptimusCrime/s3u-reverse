#pragma once

// An IPv4 address and port, or a host name until it is resolved (lobby_socket_address.cpp, lobby_address_parse.cpp).

#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game::lobby {

struct SocketAddress;

// What gethostbyname returns (the system's hostent).
struct HostEnt {
    char* name;
    char** aliases;
    std::int16_t addressType;
    std::int16_t length;  // of one address
    char** addresses;
};
static_assert(offsetof(HostEnt, addresses) == 3 * sizeof(void*) && sizeof(HostEnt) == 4 * sizeof(void*));

// The original's constructor of this empty base loads wsock32.dll the first time.
struct CWinsockLoader {};

// A network address of the lobby's protocol.
struct CAddress {
    CAddress();
    virtual std::uint32_t IsEqual(const SocketAddress* other) = 0;
};
static_assert(sizeof(CAddress) == sizeof(void*));

// From `family` to `zero` it is a sockaddr_in.
struct SocketAddress : CAddress, CWinsockLoader {
    SocketAddress() : SocketAddress(0, 0) {}
    SocketAddress(std::uint32_t address, std::uint32_t port);  // 0x5ec9f0 (host order)
    explicit SocketAddress(const void* sockaddr);              // 0x5ecd00
    explicit SocketAddress(const std::string* text);           // 0x5eca70 "host:port"
    SocketAddress(const SocketAddress& other);                 // 0x5ecd50
    SocketAddress& operator=(const SocketAddress& other) { return *Assign(&other); }
    std::uint32_t IsEqual(const SocketAddress* other) override;  // 0x5ed210

    std::uint16_t family;   // AF_INET
    std::uint16_t port;     // network order
    std::uint32_t address;  // network order
    std::uint8_t zero[8];   // sockaddr_in's padding
    std::string host;       // the host name until resolved

    SocketAddress* Assign(const SocketAddress* x);
    void* CopySockAddr(void* result);
    bool operator==(const SocketAddress& other) const;
    void* GetSockAddr();
    std::string GetText(std::uint32_t withPort);
    bool operator<(const SocketAddress& other) const;
    void Resolve();
};
// The 16 bytes of the sockaddr_in are sent in lobby messages.
static_assert(offsetof(SocketAddress, family) == sizeof(CAddress));
static_assert(offsetof(SocketAddress, port) == offsetof(SocketAddress, family) + 2);
static_assert(offsetof(SocketAddress, address) == offsetof(SocketAddress, family) + 4);
static_assert(offsetof(SocketAddress, host) == offsetof(SocketAddress, family) + 16);
static_assert(sizeof(SocketAddress) == offsetof(SocketAddress, host) + sizeof(std::string));

}  // namespace s3re::game::lobby
