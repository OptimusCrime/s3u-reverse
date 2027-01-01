// What the logic, network and draw threads hand each other: the ring of message dwords and the slot of the draw data.

#include "game/graphics/draw_data_slot.h"
#include "game/logic/logic_thread_layout.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <utility>

namespace s3re::game {

std::uint32_t* MessageQueue_Pop(MessageQueue* self);                                                     // logic
void MessageQueue_Push(MessageQueue* self, const void* data, std::int32_t count, std::uint32_t signal);  // logic

namespace {

TEST(ThreadData, MessageQueue_GivesTheDwordsInOrderAndWrapsAround) {
    MessageQueue queue(4);
    const std::uint32_t first[3] = {1, 2, 3};
    const std::uint32_t second[3] = {4, 5, 6};
    MessageQueue_Push(&queue, first, 3, 0);
    EXPECT_EQ(1u, *MessageQueue_Pop(&queue));
    EXPECT_EQ(2u, *MessageQueue_Pop(&queue));
    MessageQueue_Push(&queue, second, 3, 0);  // (the last two over the ring's end)
    EXPECT_EQ(4, queue.count);
    EXPECT_EQ(4, queue.peak);
    for (std::uint32_t expected = 3; expected <= 6; ++expected) {
        EXPECT_EQ(expected, *MessageQueue_Pop(&queue));
    }
    EXPECT_EQ(0, queue.count);
    EXPECT_EQ(4, queue.peak);
}

TEST(ThreadData, MessageQueue_SignalsItsEventWhenAsked) {
    MessageQueue queue(4);
    const std::uint32_t message = 7;
    MessageQueue_Push(&queue, &message, 1, 1);
    EXPECT_EQ(1, queue.WaitForMessage(0, 1));
    EXPECT_NE(0u, queue.Wait(0, 0) & 0xff);  // signalled
    EXPECT_EQ(0u, queue.Wait(0, 0) & 0xff);  // once: the event resets itself
}

TEST(ThreadData, DrawDataSlot_GivesWhatWasThere) {
    DrawDataSlot slot;
    EXPECT_EQ(nullptr, slot.Peek());
    auto first = std::make_unique<DrawDataView>();
    const DrawDataView* const one = first.get();
    EXPECT_EQ(nullptr, slot.Exchange(std::move(first)));
    EXPECT_EQ(one, slot.Peek());
    const auto back = slot.Exchange(std::make_unique<DrawDataView>());  // (the slot frees what stays in it)
    EXPECT_EQ(one, back.get());
    EXPECT_NE(one, slot.Peek());
}

}  // namespace
}  // namespace s3re::game
