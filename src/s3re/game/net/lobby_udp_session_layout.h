#pragma once

// Lobby::CUDPSession: the UDP socket of the lobby client.

#include <cstddef>
#include <cstdint>

#include "game/net/socket_address.h"
#include "watcom/vector_base.h"

namespace s3re::game::lobby {

#pragma pack(push, 1)

struct CUDPSession {
    std::uint32_t vtable;          // +0x00
    SocketAddress local;           // +0x04
    std::uint32_t socket;          // +0x28
    watcom::VectorBase senders;    // +0x2c
};
static_assert(sizeof(CUDPSession) == 0x48);

#pragma pack(pop)

}  // namespace s3re::game::lobby
