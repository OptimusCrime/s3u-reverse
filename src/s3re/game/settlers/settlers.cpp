// Settler helpers.

#include "game/enums/settler_types.h"
#include "game/enums/job_ids.h"
#include "game/tables.h"
#include "game/typed_fields.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using layout::Settler;
using layout::Tile;

// The ship classes (TradeShip 50, Ferry 51).
constexpr std::int32_t kFirstShipClass = 50;
constexpr std::int32_t kLastShipClass = 59;

// SettlerGroup's results; what the callers make of the groups is not known yet: 1 = ships and civilians, 2 = other classes
// and civilians heading for their own area, 3 = the catapult.
constexpr std::uint32_t kGroup1 = 1;
constexpr std::uint32_t kGroup2 = 2;
constexpr std::uint32_t kGroup3 = 3;

Tile& TileRecord(CGameData* world, std::uint32_t x, std::uint32_t y) {
    // The original's arithmetic: ((x * 0x300 + y) * 24), 32-bit (wraps).
    return TileAtOffset(world, TileOffset(x, y));
}

}  // namespace

// 0x503760: Whether a settler may step onto a tile: it must not be blocked or occupied, and ordinary settlers must stay
// on their own player's land (soldiers and some others may leave it).
std::uint32_t CGameData::CanSettlerEnterTile(std::uint32_t x, std::uint32_t y, std::uint32_t player,
                                             std::uint32_t settlerType) {
    const Tile& tile = TileRecord(this, x, y);
    if ((tile.flags & layout::kTileBlocked) != 0 || tile.settler != 0) {
        return 0;
    }
    if (static_cast<SettlerClass>(g_settlerTypeClass[settlerType]) != SettlerClass::Civilian) {
        return 1;
    }
    return tile.owner == player ? 1 : 0;
}

// 0x5038e0: Sorts a settler into a broad group (for example civilians, soldiers, special units). Probably used to
// decide which rules apply to it, e.g. how it moves or what it may enter.
std::uint32_t CGameData::SettlerGroup(std::uint32_t settler) {
    const Settler& record = settlers[settler];
    if (record.art == SettlerType::Catapult) {
        return kGroup3;
    }
    const std::int32_t typeClass = Value(ClassOf(record));
    if (typeClass >= kFirstShipClass && typeClass <= kLastShipClass) {
        return kGroup1;
    }
    if (typeClass != Value(SettlerClass::Civilian)) {
        return kGroup2;
    }
    const SettlerJob job = record.job;
    return (job == SettlerJob::WalkToOwnArea || job == SettlerJob::SeekOwnArea) ? kGroup2 : kGroup1;
}

S3RE_METHOD(0x00503760, CGameData::CanSettlerEnterTile);
S3RE_METHOD(0x005038e0, CGameData::SettlerGroup);

}  // namespace s3re::game
