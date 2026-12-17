#pragma once

// Lobby::CSocketAddress (net/lobby_socket_address.cpp): an IPv4 address and
// port, or a host name until it is resolved.

#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::lobby {

#pragma pack(push, 1)
// Lobby::CSocketAddress (0x24 bytes). +0x04..+0x13 is a sockaddr_in.
struct SocketAddress {
    std::uint32_t vtable;   // +0x00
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
    std::uint32_t vf00(const s3re::game::lobby::SocketAddress* a);
    // </generated methods>
};
#pragma pack(pop)
static_assert(offsetof(SocketAddress, family) == 0x04);
static_assert(offsetof(SocketAddress, address) == 0x08);
static_assert(offsetof(SocketAddress, host) == 0x14);
static_assert(sizeof(SocketAddress) == 0x24);

}  // namespace s3re::game::lobby

#include "game/net/socket_address_methods.h"
