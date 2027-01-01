// A lobby message that is a list of numbers (Dirk\protocol.cpp).

#include "containers/vector.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kHeaderBytes = 4;  // sizeof (MsgHeader)
constexpr std::int32_t kLineSizeIsDwords = 693;

}  // namespace

// Reads a lobby message whose payload is a list of dwords (ids, probably) into a sorted vector.
containers::SortedVector<std::uint32_t> framework::CLMGeneric::ReadDwordList() {
    containers::SortedVector<std::uint32_t> list;
    if ((GetSize() & 3) != 0) {
        protocol::CheckFailed(texts::kSizeIsDwords, kLineSizeIsDwords);
    }
    for (std::uint32_t pos = kHeaderBytes; static_cast<std::int32_t>(pos) < static_cast<std::int32_t>(GetSize());
         pos += 4) {
        std::uint32_t value;
        std::memcpy(&value, GetData()->CheckedAt(pos), sizeof(value));
        list.Insert(value);
    }
    return list;
}

S3RE_METHOD(0x00603580, framework::CLMGeneric::ReadDwordList);

}  // namespace s3re::game
