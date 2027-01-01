// What the network thread keeps of its packets (requests, announces, acknowledges) and the file of a recorded game.

#include "game/net/event_file_layout.h"
#include "game/net/net_help_layout.h"
#include "game/net/net_thread_layout.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <initializer_list>
#include <memory>
#include <string>
#include <utility>

namespace s3re::game::net {
namespace {

PacketBytes Bytes(std::initializer_list<std::uint8_t> values) {
    auto bytes = std::make_unique<std::uint8_t[]>(values.size());
    std::copy(values.begin(), values.end(), bytes.get());
    return bytes;
}

// An announce packet: byte 4 the sender, 5 its running number, from 6 on the step (lowest byte first).
PacketBytes Packet(std::uint8_t sender, std::uint8_t sequence, std::uint8_t step, std::uint8_t stepHigh = 0) {
    return Bytes({0x10, 0, 12, 0, sender, sequence, step, stepHigh, 0, 0, 0, 0});
}

CAnnounceType Announce(PacketBytes packet, std::initializer_list<int> playersInGame) {
    std::uint8_t present[20] = {};
    for (const int player : playersInGame) {
        present[player] = 1;
    }
    return CAnnounceType(std::move(packet), 1000, present);
}

// The queue to the logic thread and the local player belong to others, who delete them after the thread.
TEST(NetThreadRecords, WhatTheThreadWaitsForOutlivesIt) {
    struct Event : framework::CEvent {
        explicit Event(int* deleted) : deleted_(deleted) {}
        ~Event() noexcept(false) override { ++*deleted_; }
        int* deleted_;
    };
    int deleted = 0;
    auto* const event = new Event(&deleted);
    {
        NetThread thread;
        thread.waits.Append(event);
    }
    EXPECT_EQ(0, deleted);
    if (deleted == 0) {
        delete event;
    }
}

TEST(NetThreadRecords, RequestIsFoundByItsSenderAndNumber) {
    RequestVector requests;
    requests.Append(CRequestType(Packet(1, 7, 0), 500));
    requests.Append(CRequestType(Packet(2, 8, 0), 600));
    EXPECT_EQ(1, requests.IndexOf(CRequestType(2, 8)));
    EXPECT_EQ(-1, requests.IndexOf(CRequestType(1, 8)));
    EXPECT_EQ(-1, requests.IndexOf(CRequestType(2, 7)));

    const std::uint8_t* const bytes = requests[1].packet.get();
    const CRequestType taken = std::move(requests[1]);  // the packet goes with the request, it is not copied
    EXPECT_EQ(bytes, taken.packet.get());
    EXPECT_EQ(600u, taken.sent_time);
}

TEST(NetThreadRecords, AnnouncesAreKeptByStepThenSenderThenNumber) {
    AnnounceVector pending;
    pending.Insert(Announce(Packet(1, 9, 0, 1), {}));  // step 256
    pending.Insert(Announce(Packet(3, 1, 5), {}));
    pending.Insert(Announce(Packet(2, 2, 5), {}));
    pending.Insert(Announce(Packet(2, 1, 5), {}));
    pending.Insert(Announce(Packet(9, 9, 4), {}));
    const std::uint8_t expected[][2] = {{9, 9}, {2, 1}, {2, 2}, {3, 1}, {1, 9}};
    ASSERT_EQ(5u, pending.size());
    for (std::uint32_t i = 0; i < 5; ++i) {
        EXPECT_EQ(expected[i][0], pending[i].data[4]) << i;
        EXPECT_EQ(expected[i][1], pending[i].data[5]) << i;
    }
}

TEST(NetThreadRecords, AnnounceIsDoneWhenEveryPlayerInTheGameHasIt) {
    CAnnounceType announce = Announce(Packet(0, 0, 0), {0, 3, 19});
    EXPECT_TRUE(announce.IsAcknowledged(1));  // not in the game
    EXPECT_FALSE(announce.IsAcknowledged(3));
    EXPECT_FALSE(announce.Acknowledge(3));
    EXPECT_FALSE(announce.Acknowledge(3));
    EXPECT_FALSE(announce.Acknowledge(19));
    EXPECT_TRUE(announce.Acknowledge(0));

    announce.CountResend(3);
    announce.CountResend(3);
    EXPECT_EQ(2u, announce.Resends(3));
    EXPECT_EQ(0u, announce.Resends(0));
    EXPECT_EQ(1000u, announce.GetSentTime());
}

TEST(NetThreadRecords, EventFileGivesBackWhatWasRecorded) {
    const std::string path = (std::filesystem::temp_directory_path() / "s3re_event_file_test.rec").string();
    {
        CEventFile file;
        file.Open(&path, 1);
        file.WriteEvent(Bytes({1, 2, 4, 3}).get());
        file.WriteEvent(Packet(5, 6, 7).get());
        file.WriteEvent(Bytes({1, 2, 12, 3, 0, 0, 0, 0, 0, 0, 0, 0}).get());
        file.SetHeaderValue(77);
        file.Close();
    }
    std::filesystem::resize_file(path, 8 + 4 + 12 + 8);  // the last event isn't whole
    {
        CEventFile file;
        file.Open(&path, 0);
        EXPECT_EQ(77u, file.GetLastStep());
        const PacketBytes first = file.ReadEvent();
        ASSERT_NE(nullptr, first);
        EXPECT_EQ(3, first[3]);
        const PacketBytes second = file.ReadEvent();
        ASSERT_NE(nullptr, second);
        EXPECT_EQ(5, second[4]);
        EXPECT_EQ(7, second[6]);
        EXPECT_EQ(nullptr, file.ReadEvent());
        EXPECT_EQ(nullptr, file.ReadEvent());
        file.Close();
    }
    std::filesystem::remove(path);
}

}  // namespace
}  // namespace s3re::game::net
