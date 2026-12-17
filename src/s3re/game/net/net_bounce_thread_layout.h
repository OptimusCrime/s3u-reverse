#pragma once

// CNetBounceThread, the single-player stand-in for the network thread
// (net_bounce_thread.cpp, net_small.cpp): it echoes the commands back.

#include <cstddef>
#include <cstdint>

namespace s3re::game { struct MessageQueue; }
namespace s3re::game::net { struct CEventFile; }

namespace s3re::game::net {

#pragma pack(push, 1)
struct BounceThread {
    std::uint32_t vtable;          // +0x00
    std::uint32_t handle_vtable;   // +0x04
    std::uint8_t unk08[0x48 - 0x08];
    std::uint32_t to_net_queue;    // +0x48 logic -> net messages
    MessageQueue* from_net_queue;  // +0x4c net -> logic messages
    std::uint32_t game_counter;    // +0x50
    CEventFile* event_file;      // +0x54 the CEventFile of -record / -play (0: none)
    std::uint8_t netmon;           // +0x58 -netmon: log the events
    std::uint8_t recording;        // +0x59 -record
    std::uint8_t playing;          // +0x5a -play
    std::uint8_t unk05b;
    std::uint32_t event;           // +0x5c the event being written, or the next one to replay
    std::uint32_t last_step;       // +0x60 the replay file's last step (its header value)
    std::uint8_t event_serial;     // +0x64 the recorded events' running number
    std::uint8_t unk065[3];
    std::uint32_t command_at;      // +0x68 the recorded command's index in the buffer
    std::uint32_t execute_step;    // +0x6c the step the logic thread reported last
    std::uint32_t count;           // +0x70 dwords in the buffer
    std::uint32_t messages[1];     // +0x74 the message buffer (for the net -> logic queue)
};
#pragma pack(pop)
static_assert(offsetof(BounceThread, event_file) == 0x54);
static_assert(offsetof(BounceThread, event) == 0x5c);
static_assert(offsetof(BounceThread, event_serial) == 0x64);
static_assert(offsetof(BounceThread, execute_step) == 0x6c);
static_assert(offsetof(BounceThread, messages) == 0x74);

}  // namespace s3re::game::net
