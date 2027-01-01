#include "containers/vector.h"
#include "game/call.h"
#include "game/framework/critical_section.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kTypeLocal = 1;  // Dirk::CPlayer::type of the local player(s)

}  // namespace

// Lists the network ids of the local player setups, sorted (for the network threads and the drawer's connection
// messages).
containers::SortedVector<int> GameSettings::SortedPlayerIdsOfType1() {
    const GameLock locked(&this->lock);
    containers::SortedVector<int> ids;
    for (const DirkPlayer& setup : player_setups) {
        if (setup.Type() == kTypeLocal) {
            ids.Insert(static_cast<int>(setup.PlayerId()));
        }
    }
    return ids;
}

S3RE_METHOD(0x00434cd0, GameSettings::SortedPlayerIdsOfType1);

}  // namespace s3re::game
