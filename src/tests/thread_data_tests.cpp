// What the threads hand each other: the message queue's signal (its ring: message_queue_tests.cpp) and the slot of the draw data.

#include "game/graphics/draw_data_slot.h"
#include "game/logic/logic_thread_layout.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <utility>

namespace s3re::game {

namespace {

TEST(ThreadData, MessageQueue_SignalsItsEventWhenAsked) {
    MessageQueue queue(4);
    const std::uint32_t message = 7;
    queue.Push(&message, 1, true);
    queue.WaitForMessage(0, true);
    EXPECT_TRUE(queue.Wait(0, false));   // signalled
    EXPECT_FALSE(queue.Wait(0, false));  // once: the event resets itself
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
