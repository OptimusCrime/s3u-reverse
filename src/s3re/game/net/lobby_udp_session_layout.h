#pragma once

// Lobby::CUDPSession: the UDP socket of the lobby client.

#include <cstddef>
#include <cstdint>

#include "game/framework/thread_layout.h"
#include "game/net/socket_address.h"
#include "msvc6/virtual_class.h"
#include "watcom/value_vectors.h"
#include "watcom/vector_base.h"

namespace s3re::game::lobby {

#pragma pack(push, 1)

// A real C++ virtual class (docs/virtual_classes_plan.md; vtable 0x65d3a4). The
// original's second base Lobby::CWinsockLoader (+0x04) is empty: its
// constructor is called in ours. The lists and the address are built and
// destroyed in place, where the original does.
struct CUDPSession : framework::CWaitable, CWinsockLoader {
    S3RE_GAME_HEAP_OPERATORS
    CUDPSession();  // 0x5edfd0
    std::uint32_t Wait(std::uint32_t milliseconds, std::uint32_t throwOnTimeout) override;  // slot 0: 0x5eeb60
    virtual ~CUDPSession() noexcept(false);  // slot 1 (0x5ee0c0): 0x5ee0e0

    // vptr                        // +0x00
    msvc6::ObjectBytes<SocketAddress> local;  // +0x04 (built and destroyed in place)
    std::uintptr_t socket;         // +0x28 a SOCKET
    watcom::PointerVector<SocketAddress> senders;  // +0x2c WCPtrSortedVector<CSocketAddress>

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
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CUDPSession) == 0x48);

#pragma pack(pop)

}  // namespace s3re::game::lobby

#include "game/net/lobby_udp_session_methods.h"
