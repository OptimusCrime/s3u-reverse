// Constructors and destructors of the game settings' vectors: player setups
// (Dirk::CPlayer, our DirkPlayer) and teams (Dirk::CTeam). What they do:
// watcom/vector_lifetime.h.
//
// Destructors of vectors whose elements are destroyed by a direct call of
// their destructor (~DirkPlayer 0x49ec80, ~CTeam 0x4a04d0):
//   0x004141a0 WCValOrderedVector<Dirk::CPlayer>, 0x004a11a0 and 0x004146d0 the same body.
//   0x004a11a0 WCValOrderedVector<Dirk::CPlayer> (the same body)
//   0x004146d0 WCBareVectorBase<Dirk::CPlayer> (the same body)
//   0x00414240 WCValSortedVector<Dirk::CTeam>.
// (capacity) constructors, the bare part only; element size, T:
//   0x00437c90 64  CTeam
//   0x004377a0 204  CPlayer

#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "registration.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>

namespace s3re::watcom {

}  // namespace s3re::watcom
