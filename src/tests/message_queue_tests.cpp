// The queue between the logic and the network thread: a ring of 32-bit words.

#include "game/logic/event_queue_overflow.h"
#include "game/logic/message_queue.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <initializer_list>
#include <memory>
#include <vector>

namespace s3re::game {
namespace {

void Push(MessageQueue* queue, std::initializer_list<std::uint32_t> words) {
    MessageQueue_Push(queue, std::data(words), static_cast<std::int32_t>(words.size()), 0);
}

TEST(MessageQueue, FirstInFirstOutAcrossTheEnd) {
    MessageQueue queue(8);
    std::uint32_t next = 1;
    std::uint32_t expected = 1;
    for (int round = 0; round < 10; ++round) {  // 30 words through a ring of 8
        Push(&queue, {next, next + 1, next + 2});
        next += 3;
        for (int i = 0; i < 3; ++i) {
            EXPECT_EQ(expected++, *MessageQueue_Pop(&queue));
        }
    }
    EXPECT_EQ(0, queue.count);
    EXPECT_EQ(3, queue.peak);
}

TEST(MessageQueue, MayBeFilledToTheLastWord) {
    MessageQueue queue(4);
    Push(&queue, {1, 2, 3, 4});
    EXPECT_EQ(4, queue.count);
    EXPECT_EQ(4, queue.WaitForMessage(0, 1));  // doesn't wait
    for (std::uint32_t expected = 1; expected <= 4; ++expected) {
        EXPECT_EQ(expected, *MessageQueue_Pop(&queue));
    }
}

}  // namespace
}  // namespace s3re::game
