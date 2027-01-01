#pragma once

// The records of the game's network protocol (Dirk\nethelp.cpp).

#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <memory>

namespace s3re::game::net {

// The bytes of a network packet: byte 2 is their number, byte 4 the sender, byte 5 its running number.
using PacketBytes = std::unique_ptr<std::uint8_t[]>;

// A request to send (or our announce that has not come back yet).
struct CRequestType {
    CRequestType(PacketBytes packet, std::uint32_t sent_time);   // 0x49d760
    CRequestType(std::uint32_t sender, std::uint32_t sequence);  // 0x49d7b0, a key without a packet

    PacketBytes packet;
    std::uint32_t sender;
    std::uint32_t sequence;
    std::uint32_t sent_time = 0;

    bool operator==(const CRequestType& other) const;
};

// An acknowledge for the host, waiting to be sent.
struct CAcknowledgeType {
    PacketBytes packet;
    std::uint32_t step;  // its ExecuteStep

    bool operator==(const CAcknowledgeType& other) const;  // the same announce
};

// A command to execute at a step (NetThread::execute_types; made by OnNetAnnounce).
struct CExecuteType {
    // the command for the logic: the announce packet without its network header, byte 2 its size
    std::unique_ptr<std::uint8_t[]> command;
    std::int32_t sender;    // the packet's byte 4
    std::int32_t sequence;  // the packet's byte 5

    bool operator==(const CExecuteType& other) const;
    bool operator<(const CExecuteType& other) const;
};

// An announce we sent, kept until every player acknowledged it (NetThread::pending). With a flag and a counter for each
// of the 20 players.
struct CAnnounceType {
    PacketBytes data;               // the announce packet (sender +4, sequence +5, ExecuteStep +6)
    std::uint8_t acknowledged[20];  // 1: acknowledged or not in the game
    std::uint8_t resends[20];
    std::uint32_t sent_time;

    bool Acknowledge(std::uint32_t player);
    CAnnounceType(PacketBytes data, std::uint32_t time, const std::uint8_t* present);
    void CountResend(std::uint32_t player);
    bool operator==(const CAnnounceType& other) const;
    bool IsAcknowledged(std::uint32_t player) const;
    bool operator<(const CAnnounceType& other) const;
    std::uint32_t Resends(std::uint32_t player) const;

    std::uint32_t GetSentTime() const;
};

}  // namespace s3re::game::net
