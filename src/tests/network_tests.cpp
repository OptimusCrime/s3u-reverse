// The bytes of our own network messages: what one computer writes another reads, and wrong input does no harm.

#include "host/network_bytes.h"
#include "tests/unit_test.h"

#include <cstdint>
#include <string>
#include <vector>

namespace s3re::host {
namespace {

TEST(NetworkBytes_LowByteFirst) {
    Writer writer;
    writer.U32(0x01020304);
    writer.U16(0x0506);
    CHECK((writer.bytes() == std::vector<std::uint8_t>{4, 3, 2, 1, 6, 5}));
}

TEST(NetworkBytes_ReadBackAsWritten) {
    Writer writer;
    writer.U8(200);
    writer.U16(60000);
    writer.U32(4000000000u);
    writer.Text("Siedler");
    writer.Block("\0\1\2", 3);
    writer.Text("");
    Reader reader(writer.bytes().data(), writer.bytes().size());
    CHECK_EQUAL(200, reader.U8());
    CHECK_EQUAL(60000, reader.U16());
    CHECK_EQUAL(4000000000u, reader.U32());
    CHECK_EQUAL(std::string("Siedler"), reader.Text());
    CHECK((reader.Block() == std::vector<std::uint8_t>{0, 1, 2}));
    CHECK_EQUAL(std::string(), reader.Text());
    CHECK(reader.ok());
}

TEST(NetworkBytes_TooShortGivesZerosAndSaysSo) {
    const std::vector<std::uint8_t> bytes{1, 2, 3};
    Reader reader(bytes.data(), bytes.size());
    CHECK_EQUAL(0x0201, reader.U16());
    CHECK_EQUAL(3u, reader.U32() & 0xff);  // (what is there, then zeros)
    CHECK(!reader.ok());
    CHECK_EQUAL(0u, reader.U32());
}

TEST(NetworkBytes_BlockLongerThanTheMessage) {
    Writer writer;
    writer.U32(0xffffffff);
    writer.U8(1);
    Reader reader(writer.bytes().data(), writer.bytes().size());
    CHECK(reader.Block().empty());
    CHECK(!reader.ok());
}

}  // namespace
}  // namespace s3re::host
