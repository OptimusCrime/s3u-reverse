#pragma once

// The records of the game's network protocol (Dirk\nethelp.cpp).

#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::net {

// A request to send (or our announce that has not come back yet).
struct CRequestType {
    CRequestType(std::uint8_t* packet, std::uint32_t value);  // 0x49d760
    CRequestType(std::uint32_t a, std::uint32_t b);           // 0x49d7b0, a key without a packet
    virtual ~CRequestType() noexcept(false);                  // 0x49d7d0

    std::uint8_t* packet;  // owned (operator delete in the destructor); bytes 4 and 5 are the key
    std::uint32_t byte4;   // the packet's byte 4
    std::uint32_t byte5;   // the packet's byte 5
    std::uint32_t value;

    bool operator==(const CRequestType& other) const;
};

// The block an acknowledge or an execute entry owns.
struct OwnedBlock {
    std::uint8_t* block;  // owned
};

// An acknowledge for the host, waiting to be sent.
struct CAcknowledgeType : OwnedBlock {
    // its ExecuteStep (the block is the acknowledge packet)
    std::uint32_t step;  // its ExecuteStep

    bool operator==(const CAcknowledgeType& other) const;  // the same announce
};

// A command to execute at a step (NetThread::execute_types; made by OnNetAnnounce). Its block is the command for the
// logic: the announce packet without its network header, byte 2 its size.
struct CExecuteType : OwnedBlock {
    // the packet's byte 4
    std::int32_t sender;    // the packet's byte 4
    std::int32_t sequence;  // the packet's byte 5

    bool operator==(const CExecuteType& other) const;
    bool operator<(const CExecuteType& other) const;
};

// An announce we sent, kept until every player acknowledged it (NetThread::pending). With a flag and a counter for each
// of the 20 players.
struct CAnnounceType {
    std::uint8_t* data;             // the announce packet (owned; sender +4, sequence +5, ExecuteStep +6)
    std::uint8_t acknowledged[20];  // 1: acknowledged or not in the game
    std::uint8_t resends[20];
    std::uint32_t sent_time;

    std::uint32_t Acknowledge(std::uint32_t player);
    CAnnounceType(std::uint8_t* data, std::uint32_t time, const std::uint8_t* present);
    void CountResend(std::uint32_t player);
    bool operator==(const CAnnounceType& other) const;
    void FreeData();
    std::uint32_t IsAcknowledged(std::uint32_t player);
    bool operator<(const CAnnounceType& other) const;
    std::uint32_t Resends(std::uint32_t player);

    std::uint32_t GetSentTime() const;
};

}  // namespace s3re::game::net
