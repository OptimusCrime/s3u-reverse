// Settler helpers.
//
// Settler records: 64 bytes each at world+0x12a5e60 (index 0 unused?);
// byte +1 (Settler::art) is the settler type (SettlerType). The table at
// 0x00658f64 (int32 per type, in S3.EXE's .rdata) gives a class per type
// (SettlerClass): Civilian 0 for most, 1..3 for the soldiers, and other
// values (10, 20..22, 30, 40, 41, 50, 51, 99) for a few special types.
//
// CGameData::CanSettlerEnterTile (0x00503760): (x, y, player, settlerType)
// -> 1 if the tile is not blocked (Tile::flags bit 0 clear) and has no
// occupant (Tile::settler == 0), and, for civilian types only, the tile's
// owner byte equals `player`; else 0. thiscall, ret 0x10; EAX is 0/1.
// (Older notes used a tile base of 0x67440, which put these fields at
// +0xe, +0x4 and +0xc; the absolute addresses are the same.)
//
// CGameData::SettlerGroup (0x005038e0): (settler) -> 3 for the catapult
// (type 41, 0x29); 1 for classes 50..59 (ships); for civilians: 2 if the
// settler's job (word +0xe) is WalkToOwnArea or SeekOwnArea (171/172,
// 0xab/0xac), else 1; 2 for all other classes. thiscall, ret 4; EAX is the
// result.

#include "game/enums/settler_types.h"
#include "game/enums/job_ids.h"
#include "game/tables.h"
#include "game/typed_fields.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using layout::Settler;
using layout::Tile;

// The ship classes (TradeShip 50, Ferry 51; the original tests 50..59).
constexpr std::int32_t kFirstShipClass = 50;
constexpr std::int32_t kLastShipClass = 59;

// SettlerGroup's results; what the callers make of the groups is not known
// yet: 1 = ships and civilians, 2 = other classes and civilians heading for
// their own area, 3 = the catapult.
constexpr std::uint32_t kGroup1 = 1;
constexpr std::uint32_t kGroup2 = 2;
constexpr std::uint32_t kGroup3 = 3;

Tile& TileRecord(CGameData* world, std::uint32_t x, std::uint32_t y) {
    // The original's arithmetic: ((x * 0x300 + y) * 24), 32-bit (wraps).
    return TileAtOffset(world, TileOffset(x, y));
}

}  // namespace

// Purpose: Whether a settler may step onto a tile: it must not be blocked or occupied, and ordinary
// settlers must stay on their own player's land (soldiers and some others may leave it).
std::uint32_t __fastcall CGameData_CanSettlerEnterTile(CGameData* world, void* /*edx*/,
                                                       std::uint32_t x, std::uint32_t y,
                                                       std::uint32_t player,
                                                       std::uint32_t settlerType) {
    const Tile& tile = TileRecord(world, x, y);
    if ((tile.flags & layout::kTileBlocked) != 0 || tile.settler != 0) {
        return 0;
    }
    if (static_cast<SettlerClass>(g_settlerTypeClass[settlerType]) != SettlerClass::Civilian) {
        return 1;
    }
    return tile.owner == player ? 1 : 0;
}

// Purpose: Sorts a settler into a broad group (for example civilians, soldiers, special units). Probably
// used to decide which rules apply to it, e.g. how it moves or what it may enter.
std::uint32_t __fastcall CGameData_SettlerGroup(CGameData* world, void* /*edx*/,
                                                std::uint32_t settler) {
    const Settler& record = world->settlers[settler];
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

using CanEnterFn = decltype(&CGameData_CanSettlerEnterTile);
S3RE_HOOK(0x00503760, CGameData_CanSettlerEnterTile, CanEnterFn,
          Original_CGameData_CanSettlerEnterTile, CGameData_CanSettlerEnterTile);
using SettlerGroupFn = decltype(&CGameData_SettlerGroup);
S3RE_HOOK(0x005038e0, CGameData_SettlerGroup, SettlerGroupFn, Original_CGameData_SettlerGroup,
          CGameData_SettlerGroup);

}  // namespace s3re::game
