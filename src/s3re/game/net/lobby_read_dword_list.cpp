// Lobby::CLMGeneric::ReadDwordList (0x00603580, Dirk\protocol.cpp; was
// Lobby_sub_603580; r18-part7): (hidden result WCValSortedVector<unsigned
// int>*) ret 4, on a CLMGeneric message whose payload is a list of dwords.
//
// A local WCValSortedVector<unsigned int>: WCVectorBase<unsigned int>(10, 5)
// 0x44ce10, vtable 0x6571b8, +4 = 0x6a. The check "(GetSize () - sizeof
// (MsgHeader)) % sizeof (unsigned int) == 0" (line 693: GetSize 0x6021b0 & 3;
// a failure throws through ThrowDataError). GetSize once more (unused), then
// for pos = 4 while pos < GetSize(), pos += 4: v = *CheckedAt(GetData(),
// pos) (0x602580, 0x600f10); index = 0, and when the vector's length is not
// 0 its slot 3 (+0xc; (&v, 3, &index): the sorted insert position); insertAt
// (index, &v) 0x428d10. The result: WCVectorBase<unsigned int>(0, 0)
// 0x44ce10, vtable 0x6571b8, assigned from the local (0x463ab0). The local
// destroyed: vtable 0x657170, ~WCBareVectorBase<unsigned int> 0x458590.
// EAX = result.
// When something throws, the original's unwinding (FuncInfo 0x68cb80)
// destroys a result whose construction had begun (0x5de2d0) and the local
// (0x457a10); ours does the same in a __finally block. The failed check's
// two strings leak in ours (as in the other protocol checks,
// known_differences.md); the test does not generate that case.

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

// Purpose: Reads a lobby message whose payload is a list of dwords (ids,
// probably) into a sorted vector.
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
