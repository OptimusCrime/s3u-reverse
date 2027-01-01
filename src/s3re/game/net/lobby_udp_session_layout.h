#pragma once

// The UDP socket of the lobby client.

#include <cstddef>
#include <cstdint>

#include "containers/vector.h"
#include "game/framework/thread_layout.h"
#include "game/net/socket_address.h"
#include "msvc6/virtual_class.h"

namespace s3re::game::lobby {

struct CUDPSession : framework::CWaitable, CWinsockLoader {
    CUDPSession();                                                                          // 0x5edfd0
    std::uint32_t Wait(std::uint32_t milliseconds, std::uint32_t throwOnTimeout) override;  // 0x5eeb60
    virtual ~CUDPSession() noexcept(false);                                                 // 0x5ee0c0: 0x5ee0e0

    SocketAddress local;                                     // (built and destroyed in place)
    std::uintptr_t socket;                                   // a SOCKET
    containers::SortedPointerVector<SocketAddress> senders;  // (owned)

    SocketAddress* AddSender(const SocketAddress* address);
    std::int32_t Close();
    std::uint32_t IsReadable();
    std::uint32_t Open(std::uint32_t port);
    std::uint32_t Receive(char* buffer, std::uint32_t length, SocketAddress** lplpFrom);
    void RemoveSender(SocketAddress* address);
    std::int32_t SendTo(SocketAddress* to, const void* data, std::uint32_t size);
};

}  // namespace s3re::game::lobby
