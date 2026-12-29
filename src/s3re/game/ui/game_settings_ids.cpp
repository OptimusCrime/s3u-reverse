// The sorted list of the local players' network ids (g_gameSettings,
// game_settings_layout.h; Dirk\GameParams.cpp).
//
// GameSettings::SortedPlayerIdsOfType1 (0x00434cd0): (WCValSortedVector<int>*
//   result) ret 4 -> result, thiscall, under the settings' lock. A local
//   WCValSortedVector<int> (WCValVector<int>(10, 5) 0x4376b0, its own
//   vtable) collects, for each player setup i (0..length-1; the vector's
//   index check 0x437950 picks the element) whose type (getter 0x49f350)
//   is 1, the setup's network id (getter 0x49f4d0, +0x10) of element i
//   through the inlined operator[] (growth of an empty vector through
//   resize_clamp_length(1) 0x438070, dead here since i < length), inserted
//   at the position the sorted find (slot 3, occurrence 3) gives
//   (watcom::PtrVector::insertAt 0x428d10). The result is built as
//   WCBareVectorBase<int>(0) 0x437730 with length and grow 0 and the
//   sorted vector's vtable, gets the local's elements (base_copy 0x4732f0),
//   then length = the local's when it has a block (else 0) and grow = the
//   local's; the local is destroyed inline (WCBareVectorBase<int>'s vtable,
//   its block freed when there is one, WCExcept's vtable). Callers: the
//   drawer's peer messages, CNetThread::OnStart and the network code.

#include "game/call.h"
#include "game/framework/critical_section.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"

#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace s3re::game {

// Our replacements called here.
// framework/folded_getters.cpp
// framework/framework_small.cpp
// ui/game_settings_vectors.cpp

namespace {

constexpr std::uint32_t kTypeLocal = 1;  // Dirk::CPlayer::type of the local player(s)

}  // namespace

// Purpose: Lists the network ids of the local player setups, sorted (for
// the network threads and the drawer's connection messages).
watcom::WCValSortedVector<int> GameSettings::SortedPlayerIdsOfType1() {
    const GameLock locked(&this->lock);
    watcom::WCValSortedVector<int> ids;
    for (const DirkPlayer& setup : player_setups) {
        if (setup.Type() == kTypeLocal) {
            ids.Insert(static_cast<int>(setup.PlayerId()));
        }
    }
    return ids;
}

S3RE_METHOD(0x00434cd0, GameSettings::SortedPlayerIdsOfType1);

}  // namespace s3re::game
