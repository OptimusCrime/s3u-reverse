#pragma once

// The records of the game's network protocol (Dirk\nethelp.cpp).

#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::net {

#pragma pack(push, 1)

// A request to send (or our announce that has not come back yet). A real
// C++ virtual class (docs/virtual_classes_plan.md): its vtable 0x658570
// has one slot, the deleting destructor 0x49d790 (re/classes.json).
struct CRequestType {
    S3RE_GAME_HEAP_OPERATORS
    CRequestType(std::uint8_t* packet, std::uint32_t value);  // 0x49d760
    CRequestType(std::uint32_t a, std::uint32_t b);           // 0x49d7b0, a key without a packet
    virtual ~CRequestType() noexcept(false);                  // 0x49d7d0; slot 0: 0x49d790

    // vptr                 // +0x00
    std::uint8_t* packet;   // +0x04 owned (operator delete in the destructor); bytes 4 and 5 are the key
    std::uint32_t byte4;    // +0x08 the packet's byte 4
    std::uint32_t byte5;    // +0x0c the packet's byte 5
    std::uint32_t value;    // +0x10

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::net::CRequestType* Construct(std::uint8_t* packet, std::uint32_t value);
    s3re::game::net::CRequestType* ConstructKey(std::uint32_t a, std::uint32_t b);
    void Destroy();
    std::uint32_t Equal(s3re::game::net::CRequestType* other);
    s3re::game::net::CRequestType* ScalarDeletingDestructor(std::uint32_t flags);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CRequestType) == 0x14);

// The first member of CAcknowledgeType and CExecuteType: the block each
// one owns. Their destructors are the same code (operator delete on it),
// which the linker folded into one function, 0x49d980 (nethelp.cpp, right
// before CExecuteType::operator==); their scalar deleting destructors are
// folded too (0x46db20: the acknowledge vector's elements in ~CNetThread,
// the execute types in CorrectExecuteList).
struct OwnedBlock {
    std::uint8_t* block;  // +0x00 owned
};

// An acknowledge for the host, waiting to be sent (WCPtrOrderedVector<
// CAcknowledgeType>; built by the folded pair constructor 0x5bd200).
struct CAcknowledgeType : OwnedBlock {
    // block: the acknowledge packet
    std::uint32_t step;  // +0x04 its ExecuteStep
};
static_assert(sizeof(void*) != 4 || sizeof(CAcknowledgeType) == 8);

// A command to execute at a step (the elements of the WCPtrSortedVector<
// CExecuteType> values of NetThread::execute_types; made by OnNetAnnounce
// 0x46cbd0 with the constructor 0x5dc820, which is folded with
// LobbyClient::CStatusMessage's: it stores three dwords).
struct CExecuteType : OwnedBlock {
    // block: the command block for the logic (the announce packet without
    // its network header: byte 2 its size)
    std::int32_t sender;    // +0x04 the packet's byte 4
    std::int32_t sequence;  // +0x08 the packet's byte 5

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Equal(s3re::game::net::CExecuteType* other);
    std::uint32_t Less(s3re::game::net::CExecuteType* other);
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(CExecuteType) == 0xc);

// An announce we sent, kept until every player acknowledged it (the
// elements of CNetThread +0x198, a WCPtrSortedVector<CAnnounceType>; was
// "NetPendingPacket", our name, before its constructor 0x49d820 and the
// class's operator< / == 0x49d900 / 0x49d940 were seen side by side in
// nethelp.cpp). With a flag and a counter for each of the 20 players.
struct CAnnounceType {
    std::uint8_t* data;              // +0x00 the announce packet (owned; sender +4, sequence +5, ExecuteStep +6)
    std::uint8_t acknowledged[20];   // +0x04 1: acknowledged or not in the game
    std::uint8_t resends[20];        // +0x18
    std::uint32_t sent_time;         // +0x2c

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Acknowledge(std::uint32_t player);
    s3re::game::net::CAnnounceType* Construct(std::uint8_t* data, std::uint32_t time, const std::uint8_t* present);
    void CountResend(std::uint32_t player);
    std::uint32_t Equal(s3re::game::net::CAnnounceType* other);
    void FreeData();
    std::uint32_t IsAcknowledged(std::uint32_t player);
    std::uint32_t Less(s3re::game::net::CAnnounceType* other);
    std::uint32_t Resends(std::uint32_t player);
    std::uint32_t GetSentTime() const;
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CAnnounceType, resends) == 0x18);
static_assert(sizeof(void*) != 4 || sizeof(CAnnounceType) == 0x30);

#pragma pack(pop)

}  // namespace s3re::game::net

#include "game/net/announce_type_methods.h"
#include "game/net/request_type_methods.h"
#include "game/net/execute_type_methods.h"
