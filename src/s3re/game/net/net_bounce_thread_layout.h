#pragma once

// The single-player stand-in for the network thread: it echoes the commands back.

#include "game/net/net_thread_layout.h"
#include <cstddef>
#include <cstdint>
#include <memory>

namespace s3re::game::net {

struct BounceThread : NetThreadBase {
    BounceThread();                            // 0x46f4e0
    ~BounceThread() noexcept(false) override;  // 0x46f640
    void OnExit() override;                    // 0x46f6b0
    void Step() override;                      // 0x46f6f0

    std::unique_ptr<CEventFile> event_file;  // of -record / -play (else null)
    std::uint8_t netmon;                     // -netmon: log the events
    std::uint8_t recording;                  // -record
    std::uint8_t playing;                    // -play
    std::uint8_t unk05b;
    std::unique_ptr<std::uint8_t[]> event;  // the next one to replay
    std::uint32_t last_step;                // the replay file's last step (its header value)
    std::uint8_t event_serial;              // the recorded events' running number
    std::uint8_t unk065[3];
    std::uint32_t command_at;        // the recorded command's index in the buffer
    std::uint32_t execute_step;      // the step the logic thread reported last
    std::uint32_t count;             // dwords in the buffer
    std::uint32_t messages[0x1000];  // the message buffer (for the net -> logic queue)
};

}  // namespace s3re::game::net
