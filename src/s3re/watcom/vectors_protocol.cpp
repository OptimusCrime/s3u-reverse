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
#include "registration.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>

namespace s3re::watcom {

using game::framework::CLMGeneric;
using game::framework::CLMMessageBlock;
using game::lobby_protocol::PlayerIndex;


}  // namespace s3re::watcom
