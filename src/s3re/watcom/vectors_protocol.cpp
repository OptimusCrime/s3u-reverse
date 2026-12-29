// Constructors and destructors of the lobby protocol's vectors: messages,
// message blocks, player indices. What they do: watcom/vector_lifetime.h.
//
// Destructors, each element through its scalar deleting destructor (vtable
// slot 0) with flags 0; element size, T, class:
//   0x00609940 0x14  Lobby::CLMGeneric              WCValOrderedVector<Lobby::CLMGeneric>
//   0x0060a130 0x14  Lobby::CLMGeneric              WCBareVectorBase<Lobby::CLMGeneric>
//   0x0060a590 0x14  Lobby::CLMGeneric              WCBareVectorBase<Lobby::CLMGeneric>
//   0x0060a630 0x14  Lobby::CLMGeneric              WCBareVectorBase<Lobby::CLMGeneric>
//   0x00609c40 0x0c  Lobby::priv::CPlayerIndex      WCValOrderedVector<Lobby::priv::CPlayerIndex>
//   0x00609d10 0x24  Lobby::CLMMessageBlock         WCValOrderedVector<Lobby::CLMMessageBlock>
// (capacity, grow) constructors; element size, T, class:
//   0x00609ff0 36  CLMMessageBlock       WCOrderedVectorBase_CLMMessageBlock
//   0x00609e50 20  CLMGeneric            WCOrderedVectorBase_CLMGeneric
//   0x0060a070 20  CLMGeneric            WCVectorBase_CLMGeneric

#include "game/framework/framework_layout.h"
#include "game/net/protocol_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>

namespace s3re::watcom {

using game::framework::CLMGeneric;
using game::framework::CLMMessageBlock;
using game::lobby_protocol::PlayerIndex;

// Purpose: Destructors of the lobby protocol's vectors of messages, message
// blocks and player indices: destroy each element, then free the block.
std::uint32_t ElementVectorDestructor_609940(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<CLMGeneric>>(self);
}
std::uint32_t ElementVectorDestructor_60a130(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<CLMGeneric>>(self);
}
std::uint32_t ElementVectorDestructor_60a590(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<CLMGeneric>>(self);
}
std::uint32_t ElementVectorDestructor_60a630(VectorBase* self, void*) {
    return DestroyVectorOf<WCValOrderedVector<CLMGeneric>>(self);
}

S3RE_HOOK(0x00609940, ElementVectorDestructor_609940, decltype(&ElementVectorDestructor_609940),
          Original_ElementVectorDestructor_609940, ElementVectorDestructor_609940);
S3RE_HOOK(0x0060a130, ElementVectorDestructor_60a130, decltype(&ElementVectorDestructor_60a130),
          Original_ElementVectorDestructor_60a130, ElementVectorDestructor_60a130);
S3RE_HOOK(0x0060a590, ElementVectorDestructor_60a590, decltype(&ElementVectorDestructor_60a590),
          Original_ElementVectorDestructor_60a590, ElementVectorDestructor_60a590);
S3RE_HOOK(0x0060a630, ElementVectorDestructor_60a630, decltype(&ElementVectorDestructor_60a630),
          Original_ElementVectorDestructor_60a630, ElementVectorDestructor_60a630);

}  // namespace s3re::watcom
