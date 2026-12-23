#pragma once

// Lobby::CUDPSession: the UDP socket of the lobby client.

#include <cstddef>
#include <cstdint>

#include "game/framework/virtuals.h"
#include "game/net/socket_address.h"
#include "watcom/value_vectors.h"
#include "watcom/vector_base.h"

namespace s3re::game::lobby {

#pragma pack(push, 1)

struct CUDPSession {
    std::uint32_t vtable;          // +0x00
    msvc6::ObjectBytes<SocketAddress> local;  // +0x04 (built and destroyed in place)
    std::uint32_t socket;          // +0x28
    watcom::PointerVector<SocketAddress> senders;  // +0x2c WCPtrSortedVector<CSocketAddress>

    // Lobby::CUDPSession (vtable 0x65d3a4) and LobbyClient::priv::CLobbySession's
    // UDP part (0x65d0c4): slot 0 Wait, slot 1 the deleting destructor
    // (re/classes.json).
    framework::UdpSessionVirtuals& Virtual() { return *reinterpret_cast<framework::UdpSessionVirtuals*>(this); }

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::lobby::SocketAddress* AddSender(const s3re::game::lobby::SocketAddress* address);
    std::int32_t Close();
    void* Construct();
    void Destroy();
    std::uint32_t IsReadable();
    std::uint32_t Open(std::uint32_t port);
    std::uint32_t Receive(char* buffer, std::uint32_t length, s3re::game::lobby::SocketAddress** lplpFrom);
    void RemoveSender(s3re::game::lobby::SocketAddress* address);
    s3re::game::lobby::CUDPSession* ScalarDeletingDestructor(std::uint32_t flags);
    std::int32_t SendTo(s3re::game::lobby::SocketAddress* to, const void* data, std::uint32_t size);
    std::uint32_t Wait(std::uint32_t milliseconds, std::uint32_t throwOnTimeout);
    // </generated methods>
};
static_assert(sizeof(CUDPSession) == 0x48);

#pragma pack(pop)

}  // namespace s3re::game::lobby

#include "game/net/lobby_udp_session_methods.h"
