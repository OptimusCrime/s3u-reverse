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

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol.h"
#include "game/texts.h"
#include "registration.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here.
namespace s3re::game {
std::uint32_t WCUIntVector_Destroy(watcom::VectorBase* self);           // game/framework/framework_small.cpp
}  // namespace s3re::game
namespace s3re::watcom {
::s3re::watcom::VectorBase* VectorConstructor_44ce10(::s3re::watcom::VectorBase* self,
                                                     std::uint32_t capacity,
                                                     std::uint32_t grow);  // watcom/vectors_values.cpp
std::uint32_t WordVectorInsertAt(::s3re::watcom::VectorBase* self, std::int32_t index,
                                 const void* value);  // watcom/vector_insert.cpp
std::uint32_t DwordVector_Assign(::s3re::watcom::VectorBase* self,
                                 const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t VectorDestructor_5de2d0(::s3re::watcom::VectorBase* self);  // watcom/vectors_values.cpp
std::uint32_t VectorDestructor_457a10(::s3re::watcom::VectorBase* self);  // watcom/vectors_values.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uint32_t kHeaderBytes = 4;   // sizeof (MsgHeader)
constexpr std::int32_t kLineSizeIsDwords = 693;

}  // namespace

// Purpose: Reads a lobby message whose payload is a list of dwords (ids,
// probably) into a sorted vector.
watcom::WCValSortedVector<std::uint32_t> framework::CLMGeneric::ReadDwordList() {
    watcom::WCValSortedVector<std::uint32_t> list;
    if ((GetSize() & 3) != 0) {
        protocol::CheckFailed(texts::kSizeIsDwords, kLineSizeIsDwords);
    }
    for (std::uint32_t pos = kHeaderBytes; static_cast<std::int32_t>(pos) < static_cast<std::int32_t>(GetSize());
         pos += 4) {
        std::uint32_t value;
        std::memcpy(&value, GetData()->CheckedAt(pos), sizeof(value));
        std::int32_t index = 0;
        if (list.length != 0) {
            list.Find(&value, watcom::FindMode::AfterLast, &index);
        }
        watcom::WordVectorInsertAt(list.Plain(), index, &value);
    }
    return list;
}

S3RE_METHOD(0x00603580, framework::CLMGeneric::ReadDwordList);

}  // namespace s3re::game
