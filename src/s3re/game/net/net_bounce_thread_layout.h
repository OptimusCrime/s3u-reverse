#pragma once

// CNetBounceThread, the single-player stand-in for the network thread
// (net_bounce_thread.cpp, net_small.cpp): it echoes the commands back.

#include "game/net/net_thread_layout.h"
#include <cstddef>
#include <cstdint>

namespace s3re::game::net { struct CEventFile; }

namespace s3re::game::net {

#pragma pack(push, 1)
// CNetThreadBase (+0x44 session, +0x48 logic -> net queue, +0x4c net ->
// logic queue, +0x50 game counter), then its own fields.
struct BounceThread : NetThreadBase {
    BounceThread();                             // 0x46f4e0
    ~BounceThread() noexcept(false) override;   // 0x46f640; the handle part's slot 0: 0x46f610
    void OnExit() override;                     // slot 6: 0x46f6b0
    std::uint32_t Step() override;              // slot 9: 0x46f6f0

    CEventFile* event_file;      // +0x54 the CEventFile of -record / -play (0: none)
    std::uint8_t netmon;           // +0x58 -netmon: log the events
    std::uint8_t recording;        // +0x59 -record
    std::uint8_t playing;          // +0x5a -play
    std::uint8_t unk05b;
    std::uint8_t* event;           // +0x5c the event being written, or the next one to replay
    std::uint32_t last_step;       // +0x60 the replay file's last step (its header value)
    std::uint8_t event_serial;     // +0x64 the recorded events' running number
    std::uint8_t unk065[3];
    std::uint32_t command_at;      // +0x68 the recorded command's index in the buffer
    std::uint32_t execute_step;    // +0x6c the step the logic thread reported last
    std::uint32_t count;           // +0x70 dwords in the buffer
    union {                        // +0x74 the message buffer (for the net -> logic queue)
        std::uint32_t messages[1];
        std::uint8_t messageBytes[4];
    };
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(BounceThread, event_file) == 0x54);
static_assert(sizeof(void*) != 4 || offsetof(BounceThread, event) == 0x5c);
static_assert(sizeof(void*) != 4 || offsetof(BounceThread, event_serial) == 0x64);
static_assert(sizeof(void*) != 4 || offsetof(BounceThread, execute_step) == 0x6c);
static_assert(sizeof(void*) != 4 || offsetof(BounceThread, messages) == 0x74);

}  // namespace s3re::game::net
