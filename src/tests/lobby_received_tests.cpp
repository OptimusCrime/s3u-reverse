// What the lobby server's messages say (lobby_received.h): the messages are written here field by field, as the server
// sends them.

#include "game/framework/framework_layout.h"
#include "game/net/lobby_errors_layout.h"
#include "game/net/lobby_received.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

namespace s3re::game {
namespace {

using namespace lobby::received;
using framework::CLMGeneric;

// The flags of an added group: a record, data of its owner.
constexpr std::uint32_t kRecord = 0x400;
constexpr std::uint32_t kData = 0x40000;

// 192.168.1.2:3000 as a sockaddr (IPv4, in network order), 16 bytes.
constexpr std::uint8_t kAddress[16] = {2, 0, 0x0b, 0xb8, 192, 168, 1, 2};

class Written : public CLMGeneric {
public:
    explicit Written(std::uint32_t id) : CLMGeneric(id) {}
    Written& Number(std::uint32_t value) {
        WriteDword(value);
        return *this;
    }
    Written& Text(const std::string& text) {
        WriteString(&text);
        return *this;
    }
    Written& Address() {
        Write(kAddress, sizeof(kAddress));
        return *this;
    }
    // A group's record; the long form has flags and a league.
    Written& Record(bool isLong) {
        Address();
        for (std::uint32_t k = 1; k <= 4; ++k) {
            Number(k * 0x01010101);  // the GUID
        }
        Number(160).Number(7).Number(8);
        if (isLong) {
            Number(1).Number(2);
        }
        return *this;
    }
};

TEST(LobbyReceived, ResultsHaveACodeAndAValue) {
    Written message(9);
    message.Number(102).Number(77);
    EXPECT_EQ(102u, Result(&message).Code());
    EXPECT_EQ(77u, Result(&message).Value());
}

TEST(LobbyReceived, AMessageOfTheWrongSizeIsAnError) {
    Written message(9);
    message.Number(102);
    EXPECT_THROW(Result(&message).Code(), lobby::CDataError);
    Written empty(11);
    EXPECT_THROW(ChatLine(&empty).GroupId(), lobby::CDataError);
}

TEST(LobbyReceived, TheSecondChatLineHasFlags) {
    Written first(11);
    first.Number(5).Number(6).Text("hello");
    EXPECT_EQ(5u, ChatLine(&first).GroupId());
    EXPECT_EQ(6u, ChatLine(&first).PlayerId());
    EXPECT_EQ("hello", ChatLine(&first).Text());

    Written second(30);
    second.Number(5).Number(6).Number(1).Text("psst");
    EXPECT_EQ(6u, ChatLine2(&second).PlayerId());
    EXPECT_EQ(1u, ChatLine2(&second).Flags());
    EXPECT_EQ("psst", ChatLine2(&second).Text());
}

TEST(LobbyReceived, PlayersHaveAnAddressANameAndAClan) {
    Written message(38);
    message.Number(5).Number(6).Address().Text("Roman").Text("unused").Number(9).Text("BB").Number(1);
    const AddedPlayer3 player(&message);
    EXPECT_EQ(5u, player.GroupId());
    EXPECT_EQ(6u, player.PlayerId());
    EXPECT_EQ("Roman", player.Name());
    EXPECT_EQ(9u, player.Clan());
    EXPECT_EQ("BB", player.ClanText());
    EXPECT_EQ(1u, player.Flags());
    EXPECT_EQ(0xb80bu, player.Address().port);  // 3000 in network order
}

TEST(LobbyReceived, AnAddedGroupHasWhatItsFlagsSay) {
    const std::uint32_t bytes = 0x04030201;
    for (const std::uint32_t flags : {0u, kRecord, kData, kRecord | kData}) {
        for (const bool isLong : {false, true}) {
            Written message(isLong ? 32 : 15);
            message.Number(1).Number(2).Number(flags).Number(0).Text("name").Text("description").Text("password");
            if ((flags & kRecord) != 0) {
                message.Record(isLong);
            }
            if ((flags & kData) != 0) {
                message.WriteBlock(&bytes, sizeof(bytes));
            }
            const AddedGroup2 second(&message);
            const AddedGroup first(&message);
            const AddedGroup& group = isLong ? second : first;
            EXPECT_EQ(1u, group.ParentId());
            EXPECT_EQ(2u, group.GroupId());
            EXPECT_EQ(flags, group.Flags());
            EXPECT_EQ("name", group.Name());
            EXPECT_EQ("description", group.Description());
            const lobby::GroupRecord record = group.Record();
            EXPECT_EQ((flags & kRecord) != 0 ? 160u : 0u, record.version);
            EXPECT_EQ((flags & kRecord) != 0 && isLong ? 2u : 0u, record.league);
            ASSERT_EQ((flags & kData) != 0 ? 4u : 0u, group.DataSize());
            if (group.DataSize() != 0) {
                EXPECT_EQ(1, group.Data()[0]);
                EXPECT_EQ(4, group.Data()[3]);
            } else {
                EXPECT_EQ(nullptr, group.Data());
            }
        }
    }
}

TEST(LobbyReceived, AnUpdatedGroupsDataMustFit) {
    Written message(25);
    message.Number(2).Number(0x3f).Number(0).Number(8).Text("a").Text("b").Text("").Record(false).Number(0);
    const UpdatedGroup group(&message);
    EXPECT_EQ(2u, group.GroupId());
    EXPECT_EQ(0x3fu, group.Changes());
    EXPECT_EQ(8u, group.MaxPlayers());
    EXPECT_EQ(8u, group.Record().build[1]);
    EXPECT_EQ(nullptr, group.Data());

    Written cut(25);
    cut.Number(2).Number(0).Number(0).Number(0).Text("").Text("").Text("").Record(false).Number(5).Number(0);
    EXPECT_THROW(UpdatedGroup(&cut).Data(), lobby::CDataError);
}

TEST(LobbyReceived, PatchesHaveServersAndFilesWithVersions) {
    Written message(18);
    message.Number(1)
        .Number(2)
        .Text("ftp.two")
        .Text("ftp.one")
        .Number(2)
        .Text("a.exe")
        .Number(160)
        .Text("b.exe")
        .Number(161);
    const PatchInfos patch(&message);
    EXPECT_EQ(1u, patch.Offered());
    const auto servers = patch.Servers();
    ASSERT_EQ(2u, servers.size());
    EXPECT_EQ("ftp.one", servers[0]);  // (sorted)
    const auto files = patch.Files();
    ASSERT_EQ(2u, files.size());
    EXPECT_EQ("b.exe", files[1]);
    const auto versions = patch.Versions();
    ASSERT_EQ(2u, versions.size());
    EXPECT_EQ(161u, versions[1]);
}

TEST(LobbyReceived, TextIdsMustMatchTheirCount) {
    Written message(20);
    message.Number(3).Number(2).Number(30).Number(20);
    const auto ids = GroupTextIds(&message).Ids();
    ASSERT_EQ(2u, ids.size());
    EXPECT_EQ(20u, ids[0]);  // (sorted)
    message.Number(1);
    EXPECT_THROW(GroupTextIds(&message).Ids(), lobby::CDataError);
}

TEST(LobbyReceived, TextsArgumentsAndImages) {
    Written text(21);
    text.Number(4).Text("Hello %1").Number(2).Text("a").Text("b");
    EXPECT_EQ("Hello %1", TextMessage(&text).Text());
    ASSERT_EQ(2u, TextMessage(&text).Arguments().size());
    EXPECT_EQ("b", TextMessage(&text).Arguments()[1]);

    Written images(28);
    images.Number(4).Number(1).Number(10).Number(11).Text("banner.png");
    const auto list = GroupImages(&images).Images();
    ASSERT_EQ(1u, list.size());
    EXPECT_EQ(10u, list[0].id);
    EXPECT_EQ("banner.png", list[0].name);
}

}  // namespace
}  // namespace s3re::game
