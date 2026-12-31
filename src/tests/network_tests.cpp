// The bytes of our own network messages: what one computer writes another reads, and wrong input does no harm.

#include "host/network_bytes.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

namespace s3re::host {
namespace {

TEST(NetworkBytes, LowByteFirst) {
    Writer writer;
    writer.U32(0x01020304);
    writer.U16(0x0506);
    EXPECT_TRUE((writer.bytes() == std::vector<std::uint8_t>{4, 3, 2, 1, 6, 5}));
}

TEST(NetworkBytes, ReadBackAsWritten) {
    Writer writer;
    writer.U8(200);
    writer.U16(60000);
    writer.U32(4000000000u);
    writer.Text("Siedler");
    writer.Block("\0\1\2", 3);
    writer.Text("");
    Reader reader(writer.bytes().data(), writer.bytes().size());
    EXPECT_EQ(200, reader.U8());
    EXPECT_EQ(60000, reader.U16());
    EXPECT_EQ(4000000000u, reader.U32());
    EXPECT_EQ(std::string("Siedler"), reader.Text());
    EXPECT_TRUE((reader.Block() == std::vector<std::uint8_t>{0, 1, 2}));
    EXPECT_EQ(std::string(), reader.Text());
    EXPECT_TRUE(reader.ok());
}

TEST(NetworkBytes, TooShortGivesZerosAndSaysSo) {
    const std::vector<std::uint8_t> bytes{1, 2, 3};
    Reader reader(bytes.data(), bytes.size());
    EXPECT_EQ(0x0201, reader.U16());
    EXPECT_EQ(3u, reader.U32() & 0xff);  // (what is there, then zeros)
    EXPECT_FALSE(reader.ok());
    EXPECT_EQ(0u, reader.U32());
}

TEST(NetworkBytes, BlockLongerThanTheMessage) {
    Writer writer;
    writer.U32(0xffffffff);
    writer.U8(1);
    Reader reader(writer.bytes().data(), writer.bytes().size());
    EXPECT_TRUE(reader.Block().empty());
    EXPECT_FALSE(reader.ok());
}

}  // namespace
}  // namespace s3re::host
