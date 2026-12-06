#pragma once
// Lobby::priv::CPlayerProtocol (Dirk\protocol.cpp), the lobby protocol's
// per-player state: the fields its members use (protocol_player_state.cpp,
// protocol_player_update.cpp). Moved out of protocol_player_state.cpp in
// r20-part5.

#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::lobby_protocol {

#pragma pack(push, 1)
// Lobby::priv::CPlayerProtocol (0x2ac bytes): the fields these members use.
struct PlayerState {
    std::uint32_t vtable;                // +0x000
    watcom::VectorBase sendQueue;        // +0x004 WCValOrderedVector<CLMGeneric> (length at +0x18)
    std::uint32_t sendConnection;        // +0x020 (the skip list at +0x20 starts here)
    std::uint8_t unknown024[0x70];       // +0x024
    std::uint32_t sentBlockCount;        // +0x094 the skip list's +0x74 (blocks sent, not acknowledged)
    std::uint8_t unknown098[0x28];       // +0x098
    std::uint8_t skipList0c0[0x80];      // +0x0c0 a skip list
    watcom::VectorBase ids140;           // +0x140 a dword vector
    watcom::VectorBase ids15c;           // +0x15c a dword vector (length +0x170)
    watcom::VectorBase pending;          // +0x178 the ids waiting for an acknowledgement (length +0x18c)
    std::uint32_t nextReceived;          // +0x194 the last id received in sequence
    std::uint32_t unk198;                // +0x198
    std::uint32_t acknowledged;          // +0x19c
    std::uint8_t closeRequested;         // +0x1a0 set by ReceiveBlock's flag
    std::uint8_t unknown1a1[3];          // +0x1a1
    std::uint8_t blocks[0x74];           // +0x1a4 WCValSkipListDict<uint, CLMMessageBlock> (head at +0x70 of it)
    std::uint32_t blockCount;            // +0x218 the dictionary's +0x74 (probably its entry count)
    std::uint8_t unknown21c[0x28];       // +0x21c
    std::uint32_t pendingBlocks;         // +0x244 the highest id of a block held back
    std::uint32_t sinceStamp;            // +0x248
    std::uint32_t unk24c;                // +0x24c
    std::uint32_t stamp250;              // +0x250
    std::uint32_t timer;                 // +0x254
    std::uint32_t cleared258[7];         // +0x258
    std::uint32_t unk274;                // +0x274
    std::int32_t state;                  // +0x278 0 idle .. 8 (the list: protocol_player_state.cpp, re/structs.md)
    std::uint8_t unknown27c[4];          // +0x27c
    std::uint32_t blockArg280;           // +0x280 the first argument of the blocks it builds
    std::uint32_t connection;            // +0x284 the object blocks are sent through (slot 0)
    std::uint32_t unk288;                // +0x288
    std::uint32_t unk28c;                // +0x28c
    std::uint32_t unk290;                // +0x290
    std::uint32_t unk294;                // +0x294
    std::uint32_t unk298;                // +0x298 (SendQueuedMessages adds 0x601550 of each block sent)
    std::uint8_t unk29c;                 // +0x29c
    std::uint8_t unknown29d[3];          // +0x29d
    std::uint32_t randomId;              // +0x2a0 rand() % 255 + 1
    std::uint32_t unk2a4;                // +0x2a4
    std::uint32_t timeout;               // +0x2a8
};
static_assert(offsetof(PlayerState, sendQueue) == 0x4);
static_assert(offsetof(PlayerState, sentBlockCount) == 0x94);
static_assert(offsetof(PlayerState, skipList0c0) == 0xc0);
static_assert(offsetof(PlayerState, ids140) == 0x140);
static_assert(offsetof(PlayerState, pending) == 0x178);
static_assert(offsetof(PlayerState, nextReceived) == 0x194);
static_assert(offsetof(PlayerState, closeRequested) == 0x1a0);
static_assert(offsetof(PlayerState, blocks) == 0x1a4);
static_assert(offsetof(PlayerState, blockCount) == 0x218);
static_assert(offsetof(PlayerState, pendingBlocks) == 0x244);
static_assert(offsetof(PlayerState, timer) == 0x254);
static_assert(offsetof(PlayerState, timeout) == 0x2a8);
static_assert(offsetof(PlayerState, state) == 0x278);
static_assert(offsetof(PlayerState, unk288) == 0x288);
static_assert(offsetof(PlayerState, randomId) == 0x2a0);
static_assert(sizeof(PlayerState) == 0x2ac);

// The dictionary's head (+0x70 of it): its first node.
struct SkipListHead {
    std::uint32_t first;
};

// WCValSkipListDictIter<unsigned int, CLMMessageBlock> (a local).
struct BlockIterator {
    std::uint32_t vtable;  // 0x65d5d8
    std::uint32_t unk04;   // 0
    std::uint32_t dict;    // the dictionary
    std::uint32_t node;    // the current node (0: none)
    std::uint32_t atEnd;   // 1 after running past the end
};
#pragma pack(pop)

}  // namespace s3re::game::lobby_protocol
