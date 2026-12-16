#pragma once

// The records of the game's network protocol (Dirk\nethelp.cpp).

#include <cstddef>
#include <cstdint>

namespace s3re::game::net {

#pragma pack(push, 1)

// A request to send (or our announce that has not come back yet).
struct CRequestType {
    std::uint32_t vtable;   // +0x00
    std::uint32_t packet;   // +0x04 owned (operator delete in the destructor)
    std::uint32_t byte4;    // +0x08 the packet's byte 4
    std::uint32_t byte5;    // +0x0c the packet's byte 5
    std::uint32_t value;    // +0x10
};
static_assert(sizeof(CRequestType) == 0x14);

// A command to execute at a step.
struct CExecuteType {
    std::uint32_t vtable;   // +0x00
    std::int32_t first;     // +0x04
    std::int32_t second;    // +0x08
};

// A packet we sent, with a flag and a counter for each of the 20 players.
struct NetPendingPacket {
    std::uint32_t data;                     // +0x00 the packet (owned)
    std::uint8_t acknowledged[20];    // +0x04 1: acknowledged or not in the game
    std::uint8_t resends[20];         // +0x18
    std::uint32_t sent_time;                // +0x2c
};
static_assert(offsetof(NetPendingPacket, resends) == 0x18);
static_assert(sizeof(NetPendingPacket) == 0x30);

#pragma pack(pop)

}  // namespace s3re::game::net
