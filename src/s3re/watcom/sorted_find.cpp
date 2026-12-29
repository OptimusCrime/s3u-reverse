// WCSortedVectorBase<T>::base_find_with_index (vtable slot 3) of the sorted
// vectors (template instantiations; only the element size differs).
// thiscall (const T* element, int mode, int* index) ret 0xc. The vector's
// own vtable gives the comparisons, called with ECX = the vector and two
// element pointers: slot 2 (+8) "equivalent", slot 4 (+0x10) "less than".
//   mode 2 ("at index"): *index < length (signed) and equivalent(data[*index],
//     element): 1, else 0 (*index unchanged).
//   other modes: a binary search: lo = 0, hi = length - 1; while lo < hi:
//     mid = lo + (hi - lo) / 2 (signed, toward zero); less(data[mid],
//     element) ? lo = mid + 1 : hi = mid. Then equivalent(element, data[lo])
//     (arguments in this order; data[0] is compared even when the vector is
//     empty, as the original does):
//     equal: mode 3 ("after the last equal one") advances lo while lo <
//       length and equivalent(data[lo], element); *index = lo; 1.
//     not equal: mode 3: lo + 1 if less(data[lo], element); *index = lo;
//       other modes leave *index alone; 0.
//   address    size   class
//   0x00437eb0  0x40  WCValSortedVector<Dirk::CTeam>
//   0x0044d330  0x54  WCSortedVectorBase<LobbyClient::CPlayer>
//   0x0044d730 0x11c  WCSortedVectorBase<LobbyClient::CGroup>
//   0x0044d850  0x10  WCSortedVectorBase<String>
//   0x004585f0  0x04  WCSortedVectorBase<unsigned int> (was Lobby_sub_4585f0)
//   0x00463840  0x60  WCSortedVectorBase<DirectX::CRunningSession>
//   0x00541790  0x18  WCValSortedVector<Lobby::CGamePlayerStatus>
//   0x005bdd60  0x08  WCValSortedVector<DirectX::CGameNetSession::CPlayerIndex>
//   0x005e0280  0x20  WCSortedVectorBase<LobbyClient::priv::CLobbyServer>
// WCOrderedVectorBase<T>::base_find (slot 3) of the ordered vectors, the
// same arguments (the mode is not used): from *index (signed) while below
// the length (re-read), the first element with equivalent(data[i],
// element): *index = i, 1; none: 0.
//   0x005b83e0  0x6c  WCValOrderedVector<DirectX::CDisplayMode>
//   0x005b8290  0x30  WCValOrderedVector<DirectX::CDirectDrawDevice>
//   0x00499b30 0x120  WCValOrderedVector<GameChunkDescription>
//   0x00468550  0x40  WCValOrderedVector<DirectX::CConnectionShortcut>
//   0x0040a220  0x10  WCOrderedVectorBase<String> (libs-r7)
//   0x00437c30  0xcc  WCValOrderedVector<Dirk::CPlayer> (libs-r7)
//   0x0044dc30 0x17c  WCOrderedVectorBase<LobbyClient::CPrivateChat> (libs-r7)
//   0x00462e60   0x2  WCValOrderedVector<unsigned short> (libs-r7)
//   0x005de970  0x18  WCValOrderedVector<Lobby::CImageDescription> (libs-r7)
//   0x00499da0  0x04  WCOrderedVectorBase<4-byte elements> (folded: long, int,
//                     void*, ...; netdialogs-r15)

#include "game/fileformats/savegame_chunks.h"
#include "game/framework/directdraw_device_layout.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/framework/running_session.h"
#include "game/graphics/direct_draw.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "watcom/value_vector.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

using SortedFindFn = std::uint32_t (*)(VectorBase* self, void* edx, const void* element, std::int32_t mode,
                                       std::int32_t* index);

namespace {

}  // namespace

}  // namespace s3re::watcom
