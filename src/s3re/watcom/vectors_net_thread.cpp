// Constructors and destructors of the network thread's vectors: request,
// announce, acknowledge and execute types (by pointer), ids. What they do:
// watcom/vector_lifetime.h.
//
// Destructors of vectors with trivially destructible elements (their
// WCBareVectorBase<T>, and the class where another one is known):
//   0x004721c0 kWCBareVectorBase_voidp                  WCPtrSortedVector<CExecuteType>
//   0x00472240 kWCBareVectorBase_voidp                  WCPtrOrderedVector<CRequestType>
//   0x004722e0 kWCBareVectorBase_voidp                  WCPtrSortedVector<CAnnounceType>
//   0x00472360 kWCBareVectorBase_voidp                  WCPtrOrderedVector<CAcknowledgeType>
//   0x00472440 kWCBareVectorBase_ulong                  WCValSortedVector<unsigned long>
//   0x00472660 kWCBareVectorBase_voidp                  WCBareVectorBase<void*>
//   0x00472bb0 kWCBareVectorBase_voidp                  WCBareVectorBase<void*>
//   0x00472c10 kWCBareVectorBase_voidp                  WCBareVectorBase<void*>
//   0x00472e00 kWCBareVectorBase_voidp                  WCBareVectorBase<void*>
//   0x00473000 kWCBareVectorBase_ulong                  WCBareVectorBase<unsigned long>
//   0x00473060 kWCBareVectorBase_ulong                  WCBareVectorBase<unsigned long>
//   0x00473290 kWCBareVectorBase_voidp                  the pair <key, WCPtrSortedVector<CExecuteType>>
// (capacity, grow) constructors; element size, T, class:
//   0x00472700 4  ulong                 WCSortedVectorBase_ulong
//   0x004727a0 4  voidp                 WCOrderedVectorBase_voidp
//   0x004728a0 4  voidp                 WCPtrSortedVector_CExecuteType
//   0x00472920 4  ulong                 WCVectorBase_ulong

#include "game/vtables.h"
#include "hooks.h"
#include "watcom/skip_list.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>

namespace s3re::watcom {

using game::net::CAcknowledgeType;
using game::net::CAnnounceType;
using game::net::CExecuteType;
using game::net::CRequestType;

// Purpose: Destructors of the network thread's vectors of ids and request
// types: free the element block.
std::uint32_t VectorDestructor_4721c0(VectorBase* self, void*) {
    return DestroyVectorOf<WCPtrSortedVector<CExecuteType>>(self);
}

S3RE_HOOK(0x004721c0, VectorDestructor_4721c0, decltype(&VectorDestructor_4721c0), Original_VectorDestructor_4721c0,
          VectorDestructor_4721c0);

}  // namespace s3re::watcom
