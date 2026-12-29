// Area records: creating an area, moving the contents of an area to a new
// one, and splitting an area when one of its tiles is taken out (for example
// when the tile is blocked).
//
// Areas (0x2e0-byte records at world+0xe145e8, numbers 1..0xffe; see also
// map_areas.cpp and area_piles.cpp): +0x0 player (0xff = free), uint32
// +0x4 tile count, uint16 +0x8 head of a pile list, uint16 +0xa + goods*2
// heads of the pile lists per goods type (36), +0x52 / +0x9a / +0xe2 three
// more uint16 lists of 36 (goods requests and two building lists), uint16
// +0x12a 48 settler list heads, byte arrays of 36 at +0x18a, +0x1ae, +0x1d2,
// +0x1f6 and +0x21a, bytes +0x23e..+0x244, 51 bytes at +0x245 and 51 uint16
// at +0x278. The byte arrays are probably the economy settings of the area
// (goods distribution and priorities; their defaults depend on the race).
// Piles (14 bytes at world+0x123885c) link with +0xa previous / +0xc next and
// lie on tile (+0x6, +0x8); settlers (0x40 bytes at world+0x12a5e60) link
// with +0x10 next / +0x12 previous and stand on (+0x4, +0x6). The tile area
// word is the uint16 at (x * 0x300 + y + 0x44d9) * 24 (32-bit arithmetic).
//
// CGameData::InitArea (0x004e6510): (area, player): QueuePendingEvent(4,
//   area, 0) and QueueEvent(6, area, 0, 0), then fills the record: player
//   byte, count 0, list heads and the per-goods arrays 0, then fixed
//   defaults, and per race (int32 at player record +0x4: world+0x11943e0 +
//   player*0x148; read again for each of the four race checks, 0..3) more
//   defaults. The stores are listed in the tables below in the original's
//   order. Only caller: AllocArea, which overwrites EAX. ret 8.
// CGameData::AllocArea (0x004e64c0): (player) -> the first area 1..0xffe
//   whose player byte is 0xff (0 if none; 0xfff is never used), raises the
//   high-water mark (uint32 world+0xe115dc, unsigned compare) and calls
//   InitArea(area, player). ret 4.
// CGameData::MoveAreaContents (0x004e54f0): (old, new): queues events (4,
//   old), (4, new) (QueuePendingEvent) and (6, old), (6, new) (QueueEvent),
//   then moves every pile of old's list +0x8 and of its 36 goods lists whose
//   tile lies in area `new` (32-bit compare with the zero-extended word) to
//   the front of the same list of `new`; for each goods type it then clears
//   the words +0x52/+0x9a/+0xe2 of both areas and copies the five byte
//   arrays from old to new. Then the same move for the 48 settler lists,
//   and copies +0x23e..+0x240, the 51 bytes at +0x245 (clearing the words at
//   +0x278 of both) and +0x241. Called after part of an area was flooded
//   with a new area number. EAX only flows into SplitAreaAtTile's (unused).
//   ret 8.
// CGameData::MergeAreaContents (0x004e5a20): (into, from): queues events
//   (4, into), (4, from) and (6, into), (6, from), then puts every pile of
//   from's list +0x8 and of its 36 goods lists at the front of the same list
//   of `into` (one by one, so in reverse order; from's heads are left as
//   they were), clears into's words +0x52/+0x9a/+0xe2 per goods type, does
//   the same for the 48 settler lists, adds from's bytes +0x242..+0x244 to
//   into's, and if into has fewer tiles than from (uint32 +0x4, unsigned)
//   copies from's settings (the five byte arrays, +0x23e..+0x240, the 51
//   bytes at +0x245, +0x241) to into. Finally clears into's 51 words at
//   +0x278. EAX (0) is ignored by the only caller, JoinAreasAtTile. ret 8.
// CGameData::JoinAreasAtTile (0x004e6150): (x, y): the tile joins the areas
//   of its six neighbours (offset table entries 1..6, no map check) that are
//   not blocked (bit 0 of +0xa) and have the tile's owner (byte +0x8): the
//   first such neighbour's area `a` gets the tile (AssignTileToArea, even if
//   that area word is 0 or marked); every later one in another area `b`:
//   MergeAreaContents(a, b), FloodMoveArea from that neighbour to `a`, `b`
//   freed (player byte 0xff) and events (4, b), (6, b) queued. With no such
//   neighbour the tile gets a new area (AllocArea(owner)). Probably the
//   counterpart of SplitAreaAtTile when a tile becomes free again. Callers
//   ignore EAX. ret 8.
// CGameData::SplitAreaAtTile (0x004e5d50): (x, y): the tile's area `a` is
//   read, the tile leaves it (CGameData::RemoveTileFromArea). Counting the
//   six neighbours (offset table entries 1..6 at world+0x110a598, no map
//   check) in `a`: none -> the area is freed (player byte 0xff) and events
//   (4, a) and (6, a) are queued; 2..4 -> the neighbours on the map
//   (NeighbourX/Y, CGameData::IsOnMap) get flag 0x10 of tile byte +0xa set
//   if they are in `a` (else cleared). From the last such neighbour a walk
//   follows the border of `a` (always turning, six directions; wrapping
//   0..5), clearing flag 0x10 on every tile it enters, until either no
//   neighbour of (x, y) has flag 0x10 any more (still connected: done) or it
//   comes back to its first step (or found nothing in six turns before its
//   first step). Then each neighbour still in `a` with flag 0x10 is in a
//   separate part: a new area (AllocArea with the tile's owner byte +0x8)
//   gets that part (CGameData::FloodMoveArea), `a`'s player byte and
//   MoveAreaContents(a, new). With 1, 5 or 6 neighbours nothing more
//   happens. Flag 0x10 stays set on unvisited tiles, as in the original.
//   EAX unused (callers tail-return it, their callers ignore it). ret 8.
// CGameData::BlockTile (0x0051b6f0): (x, y): if bit 0 of tile byte +0xa
//   (blocked) is clear: sets it; CGameData::SplitTileByte10Region if byte
//   +0x10 is not 0; SplitAreaAtTile if the area word is 1..0x7fff; then
//   CGameData::SplitWord16RegionsAround. EAX = its EAX (0), or, if the tile
//   was already blocked, x * 0x300 + the flag byte (the original's AL load).
//   ret 8.
// CGameData::UnblockTile (0x0051b770): (x, y): the counterpart of
//   BlockTile: if bit 0 of tile byte +0xa is set: clears it;
//   CGameData::MergeTileByte10Regions if byte +0x10 is 0; JoinAreasAtTile
//   if the area word is 0 and the owner byte +0x8 is not 0xff; then
//   CGameData::AssignWord16RegionsAround. No caller reads EAX. ret 8.
// CGameData::SetOwnerOfFreeTile (0x0051b5d0): (x, y, owner): only for a
//   tile without owner (byte +0x8 == 0xff): owner byte = owner (low byte);
//   then if the tile has no area, is not blocked and owner (32-bit) is not
//   0xff: JoinAreasAtTile and CGameData::AddTilePileToArea. EAX = its EAX,
//   else x * 0x300 + y (the tile had an owner) or (x * 0x300 + y) * 3 +
//   0xce8b (the original's address arithmetic). ret 0xc.
// CGameData::ClearAreaGoodsSettings1D2 (0x004ff3c0): (area): the 36 bytes
//   at area record +0x1d2 = 0. EAX = 0. ret 4.
//
// Building extra tiles (building records: 0x3a bytes at world+0x1499e64,
// count at world+0x1499e60; +0x0 player, uint16 +0x2/+0x4 position, +0x6
// type, +0x1f state (high nibble), +0x20 0xfe once the extra tiles are
// taken, uint16 +0x22 direction, uint16 +0x30/+0x32 a shipyard's ship
// position, +0x36 a byte):
// CGameData::TakeBuildingExtraTiles (0x004dd6f0): (building): nothing if
//   +0x20 is 0xfe. The war machine workshops (catapult 31, ballista 47,
//   cannon 48) and the large gong (50) (0x1f, 0x2f, 0x30, 0x32; the seven
//   tiles are where the seven-tile machine they make stands): state 0x20
//   only marks the building done if +0x36 <= 24 (0x18);
//   otherwise the centre is the position plus the type's offset (int32 dx,
//   dy at S3.EXE 0x659624 + 8 * k: (-2, 4), (-2, 6), (-2, 4), (-1, 7)),
//   DebugLog("centerx,centery = %u,%u") for the gong, and if the seven
//   tiles (cx-1, cy-1), (cx, cy-1), (cx-1, cy), (cx, cy), (cx+1, cy),
//   (cx, cy+1), (cx+1, cy+1) are all CGameData::IsFreeOfCatapultsNearby
//   they are blocked (BlockTile, same order) and the building is done; EAX
//   0 if one is not free, else the last BlockTile's EAX. Shipyard (0x20)
//   with a ship position (+0x30 != 0xffff): the ship tile is two steps
//   (NeighbourX/Y) from it in direction d = (+0x22 + 3) % 6; if it has no
//   occupant, state 0x30 / 0x40 creates a ship (CGameData::CreateSettler of
//   a trade ship (43, 0x2b) / a ferry (44, 0x2c) for the building's player;
//   any other state uses the number +0x32 instead, a stale register in the
//   original), then DebugLog("Schiffsproduktion %u owner %u", type,
//   player), ship job +0xe = ShipBeingBuilt (0x145), +0x15 = 0, +0x1c = 0,
//   direction +0x8 = (d + 2) % 6, building
//   done; EAX (d + 2) / 6, 0 if no ship, the ship tile's y if occupied.
//   Other types: EAX = building. ret 4.
// CGameData::ReleaseBuildingExtraTiles (0x004dda10): (building): the
//   counterpart: the four types unblock the seven tiles (UnblockTile, same
//   order; EAX its last EAX; the original's check of the state nibble
//   against 0x14 never matches). A shipyard with state byte != 0 frees the
//   occupant of its ship tile (settler byte +0x0 = 0xff, tile word 0; EAX =
//   the tile's address); it does not check for an unset ship position.
//   Otherwise EAX = world + building * 0x3a. ret 4.
// CGameData::UnblockCastleTiles (0x004dfa60): (): for buildings
//   1..count (count re-read each time) of type 18 (0x12, the castle):
//   owner's race (int32 at player record +0x4) Roman: UnblockTile(x-2, y+3)
//   if that tile is blocked; Egyptian: the same for (x, y+7), then (x, y+6).
//   EAX = the count. ret 0.
// All thiscall (ECX = world).
//
// Field names (layout.h): area +0x8 Area::pile_list, +0xa piles_by_goods,
// +0x52 requests_by_goods, +0x9a/+0xe2 buildings_a/b, +0x12a
// settlers_by_type, +0x18a..+0x21a settings1..5, +0x23e settings_extra,
// +0x241 setting_241, +0x242 counters_242, +0x245 condition_enabled, +0x278
// counters_278; tile byte +0x10 Tile::walk_region ("byte 10"), word +0x16
// Tile::wide_region ("word 16"); building +0x20 Building::workshop.extra_tiles,
// +0x22 dock_direction, +0x30/+0x32 work_x/work_y, +0x36 ammunition.

#include "game/debug_log.h"
#include "game/enums/races.h"
#include "game/enums/settler_types.h"
#include "game/enums/buildings.h"
#include "game/enums/job_ids.h"
#include "game/enums/directions.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/world.h"
#include "hooks.h"

#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

using layout::Area;
using layout::Pile;
using layout::Settler;
using layout::Tile;
using layout::kTileBlocked;

// Tile flag 0x10 (layout::kTileFloodMark): SplitAreaAtTile marks the
// neighbours that the border walk still has to reach with it.
constexpr std::uint8_t kTileSplitMark = layout::kTileFloodMark;
// The original computes the address of a tile's area word as
// (x * 0x300 + y + 0x44d9) * 24, SetOwnerOfFreeTile as
// ((x * 0x300 + y) * 3 + 0xce8b) * 8 (its EAX keeps the part before * 8):
// both are TileOffset(x, y) + 0x14 (Tile::area), in 32 bits.
constexpr std::uint32_t kTileAreaWordBytes =
    static_cast<std::uint32_t>(offsetof(CGameData, tiles) + offsetof(Tile, area));
static_assert(sizeof(void*) != 4 || (kTileAreaWordBytes % 8 == 0 && kTileAreaWordBytes / 8 == 0xce8b));

constexpr std::uint8_t kFreeArea = 0xff;
constexpr std::uint8_t kNoOwner = 0xff;  // Tile::owner
constexpr std::uint32_t kLastArea = 0xfff;  // never handed out
constexpr std::uint32_t kGoodsTypes = layout::kGoodsTypes;
constexpr std::uint32_t kAreaSettlerListCount = layout::kSettlerTypes;
constexpr std::uint32_t kAreaCount51 = 51;
static_assert(sizeof(Area::condition_enabled) == kAreaCount51);
static_assert(sizeof(Area::counters_278) == kAreaCount51 * 2);

constexpr std::uint32_t kDirections = kDirectionCount;

constexpr std::uint32_t kPendingAreaEvent = 4;
constexpr std::uint32_t kAreaEvent = 6;

// The byte arrays of an area record: Area::settings1..5 (36 bytes each, at
// +0x18a, +0x1ae, +0x1d2, +0x1f6, +0x21a) and Area::condition_enabled (51
// bytes at +0x245).
enum AreaByteArray : std::uint8_t { kSettings1, kSettings2, kSettings3, kSettings4, kSettings5, kConditions };

std::uint8_t* AreaBytes(Area& area, AreaByteArray array) {
    switch (array) {
        case kSettings1: return area.settings1;
        case kSettings2: return area.settings2;
        case kSettings3: return area.settings3;
        case kSettings4: return area.settings4;
        case kSettings5: return area.settings5;
        default: return area.condition_enabled;
    }
}

// Byte arrays per goods type, in the order InitArea clears them.
constexpr AreaByteArray kGoodsArraysInitOrder[] = {kSettings1, kSettings4, kSettings2, kSettings5, kSettings3};
// ... and in the order MoveAreaContents copies them.
constexpr AreaByteArray kGoodsArraysCopyOrder[] = {kSettings1, kSettings2, kSettings3, kSettings4, kSettings5};

// InitArea's fixed defaults (Area::settings_extra, +0x23e..+0x240).
constexpr std::uint8_t kSettingsExtraDefaults[3] = {20, 25, 25};

// One byte store of InitArea: AreaBytes(array)[index] = value (values in
// decimal; their meaning is not known yet).
struct ByteStore {
    AreaByteArray array;
    std::uint8_t index;
    std::uint8_t value;
};

// InitArea's defaults for every race (after the clearing loops).
constexpr ByteStore kAreaDefaults[] = {
    {kConditions, 1, 16}, {kConditions, 2, 16}, {kConditions, 3, 12}, {kConditions, 4, 6},
    {kConditions, 7, 16}, {kConditions, 8, 16}, {kConditions, 9, 8}, {kConditions, 13, 16},
    {kConditions, 14, 8}, {kConditions, 16, 16}, {kConditions, 18, 16}, {kConditions, 22, 16},
    {kConditions, 23, 16}, {kConditions, 24, 8}, {kConditions, 26, 16}, {kConditions, 27, 16},
    {kConditions, 28, 8}, {kConditions, 30, 16}, {kConditions, 31, 0}, {kConditions, 32, 0},
    {kConditions, 35, 16}, {kConditions, 36, 0}, {kConditions, 37, 0}, {kConditions, 39, 16},
    {kConditions, 40, 0}, {kConditions, 41, 0}, {kConditions, 46, 0}, {kConditions, 47, 0},
    {kConditions, 48, 0}, {kConditions, 49, 0}, {kConditions, 50, 0}, {kSettings2, 18, 16},
    {kSettings2, 19, 12}, {kSettings2, 20, 8}, {kSettings5, 13, 1}, {kSettings5, 12, 1},
    {kSettings5, 14, 1}, {kSettings5, 15, 1}, {kSettings5, 16, 1}, {kSettings5, 32, 1},
    {kSettings5, 17, 1}, {kSettings5, 18, 1}, {kSettings5, 19, 1}, {kSettings5, 20, 1},
    {kSettings5, 10, 1},
};

constexpr ByteStore kRace0Defaults[] = {
    {kConditions, 5, 0}, {kConditions, 6, 0}, {kConditions, 10, 8}, {kConditions, 11, 0},
    {kConditions, 12, 0}, {kConditions, 43, 8}, {kConditions, 44, 0}, {kConditions, 45, 0},
    {kConditions, 15, 4}, {kConditions, 17, 8}, {kConditions, 19, 0}, {kConditions, 20, 0},
    {kConditions, 21, 0}, {kConditions, 25, 0}, {kConditions, 29, 0}, {kConditions, 33, 0},
    {kConditions, 34, 0}, {kConditions, 38, 0}, {kConditions, 42, 0}, {kSettings4, 1, 1},
    {kSettings4, 2, 2}, {kSettings4, 3, 3}, {kSettings4, 4, 7}, {kSettings4, 5, 6}, {kSettings4, 6, 24},
    {kSettings4, 7, 5}, {kSettings4, 8, 8}, {kSettings4, 9, 11}, {kSettings4, 10, 25}, {kSettings4, 11, 4},
    {kSettings4, 12, 17}, {kSettings4, 13, 18}, {kSettings4, 14, 19}, {kSettings4, 15, 20},
    {kSettings4, 16, 21}, {kSettings4, 17, 22}, {kSettings4, 18, 14}, {kSettings4, 19, 15},
    {kSettings4, 20, 16}, {kSettings4, 22, 10}, {kSettings4, 23, 12}, {kSettings4, 24, 9},
    {kSettings4, 26, 13}, {kSettings4, 32, 23}, {kSettings4, 21, 26},
};

constexpr ByteStore kRace1Defaults[] = {
    {kConditions, 5, 0}, {kConditions, 6, 0}, {kConditions, 10, 0}, {kConditions, 11, 8},
    {kConditions, 12, 0}, {kConditions, 43, 0}, {kConditions, 44, 8}, {kConditions, 45, 0},
    {kConditions, 15, 0}, {kConditions, 17, 0}, {kConditions, 19, 4}, {kConditions, 20, 0},
    {kConditions, 21, 0}, {kConditions, 25, 8}, {kConditions, 29, 8}, {kConditions, 33, 0},
    {kConditions, 34, 0}, {kConditions, 38, 0}, {kConditions, 42, 16}, {kSettings4, 1, 1},
    {kSettings4, 2, 2}, {kSettings4, 3, 3}, {kSettings4, 4, 7}, {kSettings4, 5, 6}, {kSettings4, 6, 24},
    {kSettings4, 7, 5}, {kSettings4, 8, 8}, {kSettings4, 9, 11}, {kSettings4, 10, 25}, {kSettings4, 11, 4},
    {kSettings4, 12, 17}, {kSettings4, 13, 18}, {kSettings4, 14, 19}, {kSettings4, 15, 20},
    {kSettings4, 16, 21}, {kSettings4, 17, 22}, {kSettings4, 18, 14}, {kSettings4, 19, 15},
    {kSettings4, 20, 16}, {kSettings4, 22, 10}, {kSettings4, 23, 12}, {kSettings4, 24, 9},
    {kSettings4, 26, 13}, {kSettings4, 32, 23}, {kSettings4, 29, 26}, {kSettings4, 28, 27},
    {kSettings5, 28, 1},
};

constexpr ByteStore kRace2Defaults[] = {
    {kConditions, 5, 8}, {kConditions, 6, 4}, {kConditions, 10, 0}, {kConditions, 11, 0},
    {kConditions, 12, 8}, {kConditions, 43, 0}, {kConditions, 44, 0}, {kConditions, 45, 8},
    {kConditions, 15, 0}, {kConditions, 17, 0}, {kConditions, 19, 0}, {kConditions, 20, 16},
    {kConditions, 21, 16}, {kConditions, 25, 0}, {kConditions, 29, 0}, {kConditions, 33, 0},
    {kConditions, 34, 0}, {kConditions, 38, 0}, {kConditions, 42, 0}, {kSettings4, 1, 1},
    {kSettings4, 2, 2}, {kSettings4, 3, 3}, {kSettings4, 4, 7}, {kSettings4, 5, 6}, {kSettings4, 6, 24},
    {kSettings4, 7, 5}, {kSettings4, 8, 8}, {kSettings4, 9, 11}, {kSettings4, 10, 25}, {kSettings4, 11, 4},
    {kSettings4, 12, 17}, {kSettings4, 13, 18}, {kSettings4, 14, 19}, {kSettings4, 15, 20},
    {kSettings4, 16, 21}, {kSettings4, 17, 22}, {kSettings4, 18, 14}, {kSettings4, 19, 15},
    {kSettings4, 20, 16}, {kSettings4, 22, 10}, {kSettings4, 23, 12}, {kSettings4, 24, 9},
    {kSettings4, 26, 13}, {kSettings4, 32, 23}, {kSettings4, 33, 26}, {kSettings4, 30, 28},
    {kSettings4, 27, 27}, {kSettings4, 25, 29},
};

constexpr ByteStore kRace3Defaults[] = {
    {kConditions, 5, 0}, {kConditions, 6, 0}, {kConditions, 10, 0}, {kConditions, 11, 0},
    {kConditions, 12, 0}, {kConditions, 43, 0}, {kConditions, 44, 0}, {kConditions, 45, 0},
    {kConditions, 15, 0}, {kConditions, 17, 0}, {kConditions, 19, 0}, {kConditions, 20, 0},
    {kConditions, 21, 0}, {kConditions, 25, 0}, {kConditions, 29, 0}, {kConditions, 33, 0},
    {kConditions, 34, 0}, {kConditions, 38, 0}, {kConditions, 42, 8}, {kConditions, 46, 8},
    {kConditions, 47, 8}, {kConditions, 48, 8}, {kConditions, 49, 8}, {kConditions, 50, 8},
    {kSettings4, 1, 1}, {kSettings4, 2, 2}, {kSettings4, 3, 3}, {kSettings4, 4, 7}, {kSettings4, 5, 6},
    {kSettings4, 6, 24}, {kSettings4, 7, 5}, {kSettings4, 8, 8}, {kSettings4, 9, 11}, {kSettings4, 10, 25},
    {kSettings4, 11, 4}, {kSettings4, 12, 17}, {kSettings4, 13, 18}, {kSettings4, 14, 19},
    {kSettings4, 15, 20}, {kSettings4, 16, 21}, {kSettings4, 17, 22}, {kSettings4, 18, 14},
    {kSettings4, 19, 15}, {kSettings4, 20, 16}, {kSettings4, 22, 10}, {kSettings4, 23, 12},
    {kSettings4, 24, 9}, {kSettings4, 26, 13}, {kSettings4, 32, 23}, {kSettings4, 34, 26},
    {kSettings4, 35, 27}, {kSettings4, 28, 28}, {kSettings4, 25, 29},
};

// Tile (x, y), with the original's 32-bit address arithmetic (x and y may
// be off the map: neighbours are looked up without a map check).
Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

std::uint32_t TileAreaWord(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAt(world, x, y).area;
}

std::uint8_t& TileFlags(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAt(world, x, y).flags;
}

template <std::size_t N>
void StoreAll(Area& area, const ByteStore (&stores)[N]) {
    for (const ByteStore& store : stores) {
        AreaBytes(area, store.array)[store.index] = store.value;
    }
}

// The fields that link records of a doubly linked list (piles or settlers)
// and give their tile.
template <typename Record>
struct ListLinks {
    std::uint16_t Record::*x;
    std::uint16_t Record::*y;
    std::uint16_t Record::*previous;
    std::uint16_t Record::*next;
};
constexpr ListLinks<Pile> kPileLinks{&Pile::x, &Pile::y, &Pile::prev, &Pile::next};
constexpr ListLinks<Settler> kSettlerLinks{&Settler::x, &Settler::y, &Settler::prev, &Settler::next};

// Moves the members of a doubly linked list (head `from`) whose tile is in
// area `area` to the front of the list with head `to`.
template <typename Record>
void MoveListMembers(CGameData* world, std::uint16_t& from, std::uint16_t& to, std::uint32_t area, Record* table,
                     const ListLinks<Record>& links) {
    std::uint32_t member = from;
    while (member != 0) {
        Record& r = table[member];
        const std::uint16_t next = r.*links.next;
        if (TileAreaWord(world, r.*links.x, r.*links.y) == area) {
            const std::uint16_t previous = r.*links.previous;
            if (previous != 0) {
                table[previous].*links.next = next;
            } else {
                from = next;
            }
            const std::uint16_t after = r.*links.next;
            if (after != 0) {
                table[after].*links.previous = r.*links.previous;
            }
            const std::uint16_t head = to;
            r.*links.next = head;
            if (head != 0) {
                table[head].*links.previous = static_cast<std::uint16_t>(member);
            }
            r.*links.previous = 0;
            to = static_cast<std::uint16_t>(member);
        }
        member = next;
    }
}

void MovePiles(CGameData* world, std::uint16_t& from, std::uint16_t& to, std::uint32_t area) {
    MoveListMembers(world, from, to, area, world->piles, kPileLinks);
}

void MoveSettlers(CGameData* world, std::uint16_t& from, std::uint16_t& to, std::uint32_t area) {
    MoveListMembers(world, from, to, area, world->settlers, kSettlerLinks);
}

// Puts every member of the list with head `source` at the front of the list
// with head `target` (one by one, so in reverse order; `source` keeps its head).
template <typename Record>
void PrependAll(std::uint16_t& source, std::uint16_t& target, Record* table, const ListLinks<Record>& links) {
    std::uint32_t member = source;
    while (member != 0) {
        Record& r = table[member];
        const std::uint16_t next = r.*links.next;
        const std::uint16_t head = target;
        r.*links.next = head;
        if (head != 0) {
            table[head].*links.previous = static_cast<std::uint16_t>(member);
        }
        r.*links.previous = 0;
        target = static_cast<std::uint16_t>(member);
        member = next;
    }
}

}  // namespace

using TileFn = void(__fastcall*)(CGameData* world, void* edx, std::uint32_t x, std::uint32_t y);
using SetOwnerFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x, std::uint32_t y,
                                              std::uint32_t owner);
using BlockTileFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x, std::uint32_t y);

// Purpose: Sets up a new area for a player: empty lists, and the default economy settings (probably goods
// distribution and priorities), which depend on the player's race.
void __fastcall CGameData_InitArea(CGameData* world, void*, std::uint32_t area, std::uint32_t player) {
    CGameData_QueuePendingEvent(world, nullptr, kPendingAreaEvent, area, 0);
    CGameData_QueueEvent(world, nullptr, kAreaEvent, area, 0, 0);
    Area& r = world->areas[area];
    r.player = static_cast<std::uint8_t>(player);
    r.tile_count = 0;
    r.pile_list = 0;
    r.settings_extra[0] = kSettingsExtraDefaults[0];
    r.settings_extra[1] = kSettingsExtraDefaults[1];
    r.settings_extra[2] = kSettingsExtraDefaults[2];
    r.setting_241 = 1;
    r.counters_242[0] = 0;
    r.counters_242[1] = 0;
    r.counters_242[2] = 0;
    for (std::uint32_t i = 0; i < kGoodsTypes; ++i) {
        r.piles_by_goods[i] = 0;
        r.requests_by_goods[i] = 0;
        r.buildings_a[i] = 0;
        r.buildings_b[i] = 0;
        for (const AreaByteArray array : kGoodsArraysInitOrder) {
            AreaBytes(r, array)[i] = 0;
        }
    }
    for (std::uint32_t i = 0; i < kAreaSettlerListCount; ++i) {
        r.settlers_by_type[i] = 0;
    }
    for (std::uint32_t i = 0; i < kAreaCount51; ++i) {
        r.condition_enabled[i] = 0;
        r.counters_278[i] = 0;
    }
    StoreAll(r, kAreaDefaults);
    // The race (player record +0x4) is read again for each check.
    const layout::Player& owner = world->players[player];
    if (owner.race == Race::Roman) {
        StoreAll(r, kRace0Defaults);
    }
    if (owner.race == Race::Egyptian) {
        StoreAll(r, kRace1Defaults);
    }
    if (owner.race == Race::Asian) {
        StoreAll(r, kRace2Defaults);
    }
    if (owner.race == Race::Amazon) {
        StoreAll(r, kRace3Defaults);
    }
}

// Purpose: Finds an unused area number, sets it up for the player (InitArea) and returns it; 0 if all
// are in use.
std::uint32_t __fastcall CGameData_AllocArea(CGameData* world, void*, std::uint32_t player) {
    std::uint32_t area = 1;
    while (world->areas[area].player != kFreeArea) {
        if (area == kLastArea) {
            return 0;
        }
        ++area;
    }
    if (area == kLastArea) {
        return 0;
    }
    if (area > world->area_high_water) {
        world->area_high_water = area;
    }
    CGameData_InitArea(world, nullptr, area, player);
    return area;
}

// Purpose: After part of an area became a new area, moves the goods piles and settlers lying in that part
// to the new area's lists, and gives the new area the old one's economy settings.
void __fastcall CGameData_MoveAreaContents(CGameData* world, void*, std::uint32_t oldArea, std::uint32_t newArea) {
    CGameData_QueuePendingEvent(world, nullptr, kPendingAreaEvent, oldArea, 0);
    CGameData_QueuePendingEvent(world, nullptr, kPendingAreaEvent, newArea, 0);
    CGameData_QueueEvent(world, nullptr, kAreaEvent, oldArea, 0, 0);
    CGameData_QueueEvent(world, nullptr, kAreaEvent, newArea, 0, 0);
    Area& from = world->areas[oldArea];
    Area& to = world->areas[newArea];
    MovePiles(world, from.pile_list, to.pile_list, newArea);
    for (std::uint32_t i = 0; i < kGoodsTypes; ++i) {
        MovePiles(world, from.piles_by_goods[i], to.piles_by_goods[i], newArea);
        for (Area* list : {&from, &to}) {
            list->requests_by_goods[i] = 0;
            list->buildings_a[i] = 0;
            list->buildings_b[i] = 0;
        }
        for (const AreaByteArray array : kGoodsArraysCopyOrder) {
            AreaBytes(to, array)[i] = AreaBytes(from, array)[i];
        }
    }
    for (std::uint32_t i = 0; i < kAreaSettlerListCount; ++i) {
        MoveSettlers(world, from.settlers_by_type[i], to.settlers_by_type[i], newArea);
    }
    for (std::uint32_t k = 0; k < 3; ++k) {
        to.settings_extra[k] = from.settings_extra[k];
    }
    for (std::uint32_t i = 0; i < kAreaCount51; ++i) {
        to.condition_enabled[i] = from.condition_enabled[i];
        to.counters_278[i] = 0;
        from.counters_278[i] = 0;
    }
    to.setting_241 = from.setting_241;
}

// Purpose: When two areas grow together, moves all goods piles and settlers of one area into the other's
// lists; the bigger area's economy settings are kept.
void __fastcall CGameData_MergeAreaContents(CGameData* world, void*, std::uint32_t into, std::uint32_t from) {
    CGameData_QueuePendingEvent(world, nullptr, kPendingAreaEvent, into, 0);
    CGameData_QueuePendingEvent(world, nullptr, kPendingAreaEvent, from, 0);
    CGameData_QueueEvent(world, nullptr, kAreaEvent, into, 0, 0);
    CGameData_QueueEvent(world, nullptr, kAreaEvent, from, 0, 0);
    Area& a = world->areas[into];
    Area& b = world->areas[from];
    PrependAll(b.pile_list, a.pile_list, world->piles, kPileLinks);
    for (std::uint32_t i = 0; i < kGoodsTypes; ++i) {
        PrependAll(b.piles_by_goods[i], a.piles_by_goods[i], world->piles, kPileLinks);
        a.requests_by_goods[i] = 0;
        a.buildings_a[i] = 0;
        a.buildings_b[i] = 0;
    }
    for (std::uint32_t i = 0; i < kAreaSettlerListCount; ++i) {
        PrependAll(b.settlers_by_type[i], a.settlers_by_type[i], world->settlers, kSettlerLinks);
    }
    for (std::uint32_t k = 0; k < 3; ++k) {
        a.counters_242[k] = static_cast<std::uint8_t>(a.counters_242[k] + b.counters_242[k]);
    }
    if (a.tile_count < b.tile_count) {
        for (std::uint32_t i = 0; i < kGoodsTypes; ++i) {
            for (const AreaByteArray array : kGoodsArraysCopyOrder) {
                AreaBytes(a, array)[i] = AreaBytes(b, array)[i];
            }
        }
        for (std::uint32_t k = 0; k < 3; ++k) {
            a.settings_extra[k] = b.settings_extra[k];
        }
        for (std::uint32_t i = 0; i < kAreaCount51; ++i) {
            a.condition_enabled[i] = b.condition_enabled[i];
        }
        a.setting_241 = b.setting_241;
    }
    for (std::uint32_t i = 0; i < kAreaCount51; ++i) {
        a.counters_278[i] = 0;
    }
}

// Purpose: When a tile becomes part of the land again (probably when it is no longer blocked), puts it into
// the area of its neighbours of the same owner, merging their areas if they were different, or into a new
// area if it has no such neighbour.
void __fastcall CGameData_JoinAreasAtTile(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAt(world, x, y);
    const std::uint32_t owner = tile.owner;
    std::uint32_t count = 0;
    std::uint32_t base = 0;
    for (std::uint32_t k = 0; k < kDirections; ++k) {
        const layout::MapOffset& entry = world->offsets[k + 1];  // entries 1..6: the six neighbours
        const std::uint32_t nx = x + static_cast<std::uint32_t>(entry.dx);
        const std::uint32_t ny = y + static_cast<std::uint32_t>(entry.dy);
        const Tile& neighbour = TileAt(world, nx, ny);
        if ((neighbour.flags & kTileBlocked) != 0 || neighbour.owner != owner) {
            continue;
        }
        ++count;
        if (count == 1) {
            base = TileAreaWord(world, nx, ny);
            CGameData_AssignTileToArea(world, nullptr, x, y, base);
            continue;
        }
        const std::uint32_t other = TileAreaWord(world, nx, ny);
        if (other == base) {
            continue;
        }
        CGameData_MergeAreaContents(world, nullptr, base, other);
        CGameData_FloodMoveArea(world, nullptr, x + static_cast<std::uint32_t>(entry.dx),
                                y + static_cast<std::uint32_t>(entry.dy), base);
        world->areas[other].player = kFreeArea;
        CGameData_QueuePendingEvent(world, nullptr, kPendingAreaEvent, other, 0);
        CGameData_QueueEvent(world, nullptr, kAreaEvent, other, 0, 0);
    }
    if (count == 0) {
        const std::uint32_t area = CGameData_AllocArea(world, nullptr, tile.owner);
        CGameData_AssignTileToArea(world, nullptr, x, y, area);
    }
}

// Purpose: When a tile leaves its area (e.g. it gets blocked), checks whether the rest of the area is still
// connected around it; parts that got cut off become new areas with their own piles and settlers, and an
// area with no tiles left next to it is freed.
void __fastcall CGameData_SplitAreaAtTile(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    const std::uint32_t area = TileAreaWord(world, x, y);
    CGameData_RemoveTileFromArea(world, nullptr, x, y);
    std::uint32_t count = 0;
    for (std::uint32_t k = 0; k < kDirections; ++k) {
        const layout::MapOffset& entry = world->offsets[k + 1];  // entries 1..6: the six neighbours
        if (TileAreaWord(world, static_cast<std::uint32_t>(entry.dx) + x, static_cast<std::uint32_t>(entry.dy) + y) ==
            area) {
            ++count;
        }
    }
    if (count == 0) {
        world->areas[area].player = kFreeArea;
        CGameData_QueuePendingEvent(world, nullptr, kPendingAreaEvent, area, 0);
        CGameData_QueueEvent(world, nullptr, kAreaEvent, area, 0, 0);
        return;
    }
    if (count < 2 || count > 4) {
        return;
    }
    // Mark the neighbours in the area; the walk starts from the last one.
    std::uint32_t lastDirection = 0;
    for (std::uint32_t d = 0; d < kDirections; ++d) {
        const std::uint32_t nx = NeighbourX(x, d);
        const std::uint32_t ny = NeighbourY(y, d);
        if (CGameData_IsOnMap(world, nullptr, nx, ny) == 0) {
            continue;
        }
        if (TileAreaWord(world, nx, ny) == area) {
            TileFlags(world, nx, ny) |= kTileSplitMark;
            lastDirection = d;
        } else {
            TileFlags(world, nx, ny) &= static_cast<std::uint8_t>(~kTileSplitMark);
        }
    }
    const std::uint32_t startX = NeighbourX(x, lastDirection);
    const std::uint32_t startY = NeighbourY(y, lastDirection);
    std::uint32_t direction = lastDirection + 3;
    if (direction >= kDirections) {
        direction -= kDirections;
    }
    TileFlags(world, startX, startY) &= static_cast<std::uint8_t>(~kTileSplitMark);
    std::uint32_t cx = startX;
    std::uint32_t cy = startY;
    bool stepped = false;          // the walk has made its first step
    std::uint32_t firstDirection = 0;  // the direction of that step
    bool done = false;
    for (;;) {
        // Turn until a neighbour in the area is found (at most six tries).
        for (std::uint32_t tries = 0; tries < kDirections;) {
            const std::uint32_t tx = NeighbourX(cx, direction);
            const std::uint32_t ty = NeighbourY(cy, direction);
            if (CGameData_IsOnMap(world, nullptr, tx, ty) != 0 && TileAreaWord(world, tx, ty) == area) {
                if (stepped && cx == startX && cy == startY && firstDirection == direction) {
                    done = true;  // back at the first step
                }
                cx = tx;
                cy = ty;
                if (!stepped) {
                    stepped = true;
                    firstDirection = direction;
                }
                direction = direction == 0 ? kDirections - 1 : direction - 1;
                TileFlags(world, tx, ty) &= static_cast<std::uint8_t>(~kTileSplitMark);
                break;
            }
            ++tries;
            if (tries == kDirections && !stepped) {
                done = true;  // nothing to walk to
            }
            direction = direction == kDirections - 1 ? 0 : direction + 1;
        }
        // Still a marked neighbour left?
        std::uint32_t d = 0;
        while ((TileFlags(world, NeighbourX(x, d), NeighbourY(y, d)) & kTileSplitMark) == 0) {
            if (++d == kDirections) {
                return;  // all reached: the area is still connected
            }
        }
        if (done) {
            break;
        }
    }
    for (std::uint32_t d = 0; d < kDirections; ++d) {
        const std::uint32_t nx = NeighbourX(x, d);
        const std::uint32_t ny = NeighbourY(y, d);
        if (TileAreaWord(world, nx, ny) != area || (TileFlags(world, nx, ny) & kTileSplitMark) == 0) {
            continue;
        }
        const std::uint32_t newArea = CGameData_AllocArea(world, nullptr, TileAt(world, nx, ny).owner);
        CGameData_FloodMoveArea(world, nullptr, nx, ny, newArea);
        world->areas[newArea].player = world->areas[area].player;
        CGameData_MoveAreaContents(world, nullptr, area, newArea);
    }
}

// Purpose: Makes a tile impassable (e.g. when something is built or placed on it) and updates the
// regions and areas that the tile connected.
void __fastcall CGameData_BlockTile(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAt(world, x, y);
    const std::uint8_t flags = tile.flags;
    if ((flags & kTileBlocked) != 0) {
        return;
    }
    tile.flags = static_cast<std::uint8_t>(flags | kTileBlocked);
    if (tile.walk_region != 0) {
        CGameData_SplitTileByte10Region(world, nullptr, x, y);
    }
    const std::uint16_t area = tile.area;
    if (area != 0 && area < layout::kTileAreaWater) {
        CGameData_SplitAreaAtTile(world, nullptr, x, y);
    }
    CGameData_SplitWord16RegionsAround(world, nullptr, x, y);
}

// Purpose: Makes a blocked tile passable again (the opposite of BlockTile) and joins it to the regions and
// areas around it.
void __fastcall CGameData_UnblockTile(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAt(world, x, y);
    const std::uint8_t flags = tile.flags;
    if ((flags & kTileBlocked) == 0) {
        return;
    }
    tile.flags = static_cast<std::uint8_t>(flags & ~kTileBlocked);
    if (tile.walk_region == 0) {
        CGameData_MergeTileByte10Regions(world, nullptr, x, y);
    }
    if (tile.area == 0 && tile.owner != kNoOwner) {
        CGameData_JoinAreasAtTile(world, nullptr, x, y);
    }
    CGameData_AssignWord16RegionsAround(world, nullptr, x, y);
}

// Purpose: Gives a tile that has no owner yet to a player (e.g. when territory grows), and puts it and the
// goods pile lying on it into that player's area.
void __fastcall CGameData_SetOwnerOfFreeTile(CGameData* world, void*, std::uint32_t x, std::uint32_t y,
                                                      std::uint32_t owner) {
    Tile& tile = TileAt(world, x, y);
    if (tile.owner != kNoOwner) {
        return;
    }
    tile.owner = static_cast<std::uint8_t>(owner);
    // The original compares all 32 bits of the argument here.
    if (tile.area != 0 || (tile.flags & kTileBlocked) != 0 || owner == kNoOwner) {
        return;
    }
    CGameData_JoinAreasAtTile(world, nullptr, x, y);
    CGameData_AddTilePileToArea(world, nullptr, x, y);
}

// Purpose: Resets one of an area's per-goods settings arrays (+0x1d2, 36 bytes) to 0.
void __fastcall CGameData_ClearAreaGoodsSettings1D2(CGameData* world, void*, std::uint32_t area) {
    for (std::uint32_t i = 0; i < kGoodsTypes; ++i) {
        world->areas[area].settings3[i] = 0;
    }
}

namespace {

using layout::Building;

using B = BuildingType;

// Building::workshop.extra_tiles (+0x20) once the extra tiles are taken.
constexpr std::uint8_t kExtraDone = 0xfe;
constexpr BuildingType kShipyard = B::Shipyard;
constexpr BuildingType kCastle = B::Castle;

// Building::workshop.state: the high nibble is the state.
constexpr std::uint8_t kStateMask = 0xf0;
constexpr std::uint8_t kStateAmmunition = 0x20;     // making ammunition: done only while the stock is <= 24
constexpr std::uint8_t kStateTradeShip = 0x30;       // the shipyard launches a trade ship
constexpr std::uint8_t kStateFerry = 0x40;           // ... or a ferry
constexpr std::uint8_t kMaxAmmunition = 24;          // 0x18
constexpr std::uint16_t kNoShipPosition = 0xffff;    // Building::work_x unset
constexpr std::uint8_t kGone = 0xff;                 // Settler::owner of a removed settler

// The offset (int32 dx, dy in S3.EXE's data) from a building's position to
// the centre of its seven extra tiles, for the four building types that
// have them (the war machine workshops and the large gong: the seven tiles
// where the machine they make stands); nullptr for other types.
const std::int32_t* ExtraTilesOffset(BuildingType type) {
    switch (type) {
        case B::CatapultWorkshop: return g_extraTilesCentre[0];
        case B::BallistaWorkshop: return g_extraTilesCentre[1];
        case B::CannonWorkshop: return g_extraTilesCentre[2];
        case B::LargeGong: return g_extraTilesCentre[3];
        default: return nullptr;
    }
}

// The seven extra tiles around the centre (cx, cy), in the original's order.
constexpr std::int32_t kExtraTiles[7][2] = {{-1, -1}, {0, -1}, {-1, 0}, {0, 0}, {1, 0}, {0, 1}, {1, 1}};

// The shipyard's ship tile: two steps from the ship position (Building::work_x/work_y, +0x30/+0x32) in
// direction (Building::dock_direction + 3) % 6.
void ShipTile(const Building& record, std::uint32_t& direction, std::uint32_t& x, std::uint32_t& y) {
    direction = (record.dock_direction + kDirectionCount / 2) % kDirectionCount;  // the opposite direction
    x = NeighbourX(NeighbourX(record.work_x, direction), direction);
    y = NeighbourY(NeighbourY(record.work_y, direction), direction);
}

}  // namespace

// Purpose: Takes the extra tiles a building needs beyond its site: blocks the seven tiles next to the war
// machine workshops and the large gong (where the machine they make stands), or, for a shipyard, launches
// the ship it has built onto its ship tile (a new ship settler). Marks the building as done.
void __fastcall CGameData_TakeBuildingExtraTiles(CGameData* world, void*, std::uint32_t building) {
    Building& record = world->buildings[building];
    if (record.workshop.extra_tiles == kExtraDone) {
        return;
    }
    const BuildingType type = record.art;
    if (const std::int32_t* offset = ExtraTilesOffset(type)) {
        if ((record.workshop.state & kStateMask) == kStateAmmunition) {
            if (record.ammunition <= kMaxAmmunition) {
                record.workshop.extra_tiles = kExtraDone;
            }
            return;
        }
        const std::uint32_t cx = record.x + static_cast<std::uint32_t>(offset[0]);
        const std::uint32_t cy = record.y + static_cast<std::uint32_t>(offset[1]);
        if (type == B::LargeGong) {
            GameDebugLog(texts::kCentreXY, cx, cy);
        }
        for (const auto& step : kExtraTiles) {
            if (CGameData_IsFreeOfCatapultsNearby(world, nullptr, cx + step[0], cy + step[1]) == 0) {
                return;
            }
        }
        for (const auto& step : kExtraTiles) {
            CGameData_BlockTile(world, nullptr, cx + step[0], cy + step[1]);
        }
        record.workshop.extra_tiles = kExtraDone;
        return;
    }
    if (type != kShipyard || record.work_x == kNoShipPosition) {
        return;
    }
    std::uint32_t direction = 0;
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    ShipTile(record, direction, x, y);
    if (TileAt(world, x, y).settler != 0) {
        return;
    }
    const std::uint8_t state = record.workshop.state & kStateMask;
    std::uint32_t ship = 0;
    if (state == kStateTradeShip) {
        ship = CGameData_CreateSettler(world, nullptr, x, y, Value(SettlerType::TradeShip), record.owner);
    } else if (state == kStateFerry) {
        ship = CGameData_CreateSettler(world, nullptr, x, y, Value(SettlerType::Ferry), record.owner);
    } else {
        ship = record.work_y;  // as the original (a stale register)
    }
    if (ship == 0) {
        return;
    }
    // The original addresses the settler as settlers + (ship << 6), in 32 bits like this indexing.
    Settler& settler = world->settlers[ship];
    GameDebugLog(texts::kShipProduction, static_cast<std::uint32_t>(settler.art),
                 static_cast<std::uint32_t>(settler.owner));
    settler.job = SettlerJob::ShipBeingBuilt;
    settler.slot = 0;
    settler.saved_animation = 0;
    settler.direction = (direction + 2) % kDirectionCount;
    record.workshop.extra_tiles = kExtraDone;
}

// Purpose: The opposite of TakeBuildingExtraTiles, probably when such a building is removed: frees the
// seven extra tiles again, or for a shipyard removes the ship standing on its ship tile.
void __fastcall CGameData_ReleaseBuildingExtraTiles(CGameData* world, void*, std::uint32_t building) {
    const Building& record = world->buildings[building];
    const BuildingType type = record.art;
    if (const std::int32_t* offset = ExtraTilesOffset(type)) {
        // (The original also compares the state's high nibble with 0x14, which never matches.)
        const std::uint32_t cx = record.x + static_cast<std::uint32_t>(offset[0]);
        const std::uint32_t cy = record.y + static_cast<std::uint32_t>(offset[1]);
        for (const auto& step : kExtraTiles) {
            CGameData_UnblockTile(world, nullptr, cx + step[0], cy + step[1]);
        }
        return;
    }
    if (type != kShipyard || record.workshop.state == 0) {
        return;
    }
    std::uint32_t direction = 0;
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    ShipTile(record, direction, x, y);
    Tile& tile = TileAt(world, x, y);
    world->settlers[tile.settler].owner = kGone;
    tile.settler = 0;
}

// Purpose: For every castle (type 18, 0x12), unblocks one or two tiles at a fixed place next to it that
// depends on the owner's race (Romans: (x-2, y+3); Egyptians: (x, y+7) and (x, y+6)). Probably repairs
// tiles after a savegame is loaded.
void __fastcall CGameData_UnblockCastleTiles(CGameData* world, void*) {
    std::uint32_t count = world->building_high_water;
    for (std::uint32_t building = 1; building <= count; ++building) {
        const Building& record = world->buildings[building];
        if (record.art == kCastle) {
            const std::uint32_t player = record.owner;
            const Race race = world->players[player].race;
            const std::uint32_t x = record.x;
            const std::uint32_t y = record.y;
            if (race == Race::Roman) {
                if ((TileFlags(world, x - 2, y + 3) & kTileBlocked) != 0) {
                    CGameData_UnblockTile(world, nullptr, x - 2, y + 3);
                }
            } else if (race == Race::Egyptian) {
                if ((TileFlags(world, x, y + 7) & kTileBlocked) != 0) {
                    CGameData_UnblockTile(world, nullptr, x, y + 7);
                }
                const std::uint32_t x2 = record.x;  // the original reads the position again
                const std::uint32_t y2 = record.y;
                if ((TileFlags(world, x2, y2 + 6) & kTileBlocked) != 0) {
                    CGameData_UnblockTile(world, nullptr, x2, y2 + 6);
                }
            }
        }
        count = world->building_high_water;
    }
}

using AreaFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t area);
using BuildingFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t building);
using WorldFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx);

S3RE_HOOK(0x004ff3c0, CGameData_ClearAreaGoodsSettings1D2, decltype(&CGameData_ClearAreaGoodsSettings1D2), Original_CGameData_ClearAreaGoodsSettings1D2,
          CGameData_ClearAreaGoodsSettings1D2);
S3RE_HOOK(0x004dd6f0, CGameData_TakeBuildingExtraTiles, decltype(&CGameData_TakeBuildingExtraTiles), Original_CGameData_TakeBuildingExtraTiles,
          CGameData_TakeBuildingExtraTiles);
S3RE_HOOK(0x004dda10, CGameData_ReleaseBuildingExtraTiles, decltype(&CGameData_ReleaseBuildingExtraTiles), Original_CGameData_ReleaseBuildingExtraTiles,
          CGameData_ReleaseBuildingExtraTiles);
S3RE_HOOK(0x004dfa60, CGameData_UnblockCastleTiles, decltype(&CGameData_UnblockCastleTiles), Original_CGameData_UnblockCastleTiles,
          CGameData_UnblockCastleTiles);
using InitAreaFn = decltype(&CGameData_InitArea);
S3RE_HOOK(0x004e6510, CGameData_InitArea, InitAreaFn, Original_CGameData_InitArea, CGameData_InitArea);
using AllocAreaFn = decltype(&CGameData_AllocArea);
S3RE_HOOK(0x004e64c0, CGameData_AllocArea, AllocAreaFn, Original_CGameData_AllocArea, CGameData_AllocArea);
using MoveAreaContentsFn = decltype(&CGameData_MoveAreaContents);
S3RE_HOOK(0x004e54f0, CGameData_MoveAreaContents, MoveAreaContentsFn, Original_CGameData_MoveAreaContents,
          CGameData_MoveAreaContents);
using MergeAreaContentsFn = decltype(&CGameData_MergeAreaContents);
S3RE_HOOK(0x004e5a20, CGameData_MergeAreaContents, MergeAreaContentsFn, Original_CGameData_MergeAreaContents,
          CGameData_MergeAreaContents);
S3RE_HOOK(0x004e6150, CGameData_JoinAreasAtTile, decltype(&CGameData_JoinAreasAtTile), Original_CGameData_JoinAreasAtTile,
          CGameData_JoinAreasAtTile);
S3RE_HOOK(0x004e5d50, CGameData_SplitAreaAtTile, decltype(&CGameData_SplitAreaAtTile), Original_CGameData_SplitAreaAtTile,
          CGameData_SplitAreaAtTile);
S3RE_HOOK(0x0051b6f0, CGameData_BlockTile, decltype(&CGameData_BlockTile), Original_CGameData_BlockTile, CGameData_BlockTile);
S3RE_HOOK(0x0051b770, CGameData_UnblockTile, decltype(&CGameData_UnblockTile), Original_CGameData_UnblockTile, CGameData_UnblockTile);
S3RE_HOOK(0x0051b5d0, CGameData_SetOwnerOfFreeTile, decltype(&CGameData_SetOwnerOfFreeTile), Original_CGameData_SetOwnerOfFreeTile,
          CGameData_SetOwnerOfFreeTile);

}  // namespace s3re::game
