// Small helpers of the computer players (Rainer\Cevaland.cpp, "land evaluation", and Rainer\CompMapWorkerAgent.cpp).

#include "game/ai/ai_small_helpers.h"
#include "game/framework/virtuals.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/raw.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

using namespace ai;

namespace {

// AI_TileOwner with the caller's EAX (kept in the upper half off the map).
std::uint32_t TileOwnerOrNone(std::uint16_t x, std::uint16_t y, std::uint32_t callerEax) {
    if (x >= g_aiMapSizeX || y >= g_aiMapSizeY) {
        return callerEax | 0xffffu;
    }
    // The upper half of EAX keeps the original's (tile index * 3).
    const std::uint32_t index3 = (static_cast<std::uint32_t>(x) * 0x300 + y) * 3;
    return (index3 & 0xffff0000u) | g_aiWorld.get()->tiles[x][y].owner;
}

}  // namespace

std::uint32_t AI_TileCentre_554880(ai::AiLandEvaluation* self, std::uint32_t x, std::uint32_t y, std::uint16_t* outX,
                                   std::uint16_t* outY);
std::uint32_t AI_TileOwner(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t AI_CellCentreOwner(ai::AiLandEvaluation* self, std::uint32_t bx, std::uint32_t by);
s3re::game::layout::Building* AI_BuildingIfUsed_58e1c0(std::uint32_t id);

S3RE_METHOD(0x00551780, ai::ComputerPlayer::DoomNoteId);

// 0x551780: Marks a computer player's blackboard note for deletion by its id (a thin wrapper of
// ComputerPlayer::DoomNote).
void ai::ComputerPlayer::DoomNoteId(std::uint32_t id) { DoomNote(id); }

S3RE_METHOD(0x00551760, ai::ComputerPlayer::DoomNoteOf);

// 0x551760: Marks a computer player's blackboard note for deletion (by the note's id).
void ai::ComputerPlayer::DoomNoteOf(s3re::game::ai::BlackBoardNote* note) { DoomNoteId(note->id); }

S3RE_FUNCTION(0x00554880, AI_TileCentre_554880);

// 0x554880: The tile in the middle of an 8x8 block of the computer players' coarse map grid.
std::uint32_t AI_TileCentre_554880(ai::AiLandEvaluation* /*self*/, std::uint32_t x, std::uint32_t y,
                                   std::uint16_t* outX, std::uint16_t* outY) {
    *outX = static_cast<std::uint16_t>(x * 8 + 4);
    *outY = static_cast<std::uint16_t>(y * 8 + 4);
    return y;
}

S3RE_FUNCTION(0x00599570, AI_TileOwner);

// 0x599570: The owner of a tile's ground for the computer players, or 0xffff off the map.
std::uint32_t AI_TileOwner(const std::uint16_t* x, const std::uint16_t* y) { return TileOwnerOrNone(*x, *y, 0); }

S3RE_FUNCTION(0x00554850, AI_CellCentreOwner);

// 0x554850: The owner of the ground at the centre of a cell (8x8 tiles) of the computer players' land grid.
std::uint32_t AI_CellCentreOwner(ai::AiLandEvaluation* /*self*/, std::uint32_t bx, std::uint32_t by) {
    const std::uint32_t x = bx * 8 + 4;
    const std::uint32_t y = by * 8 + 4;
    return TileOwnerOrNone(static_cast<std::uint16_t>(x), static_cast<std::uint16_t>(y), x & 0xffff0000u);
}

S3RE_METHOD(0x00554770, ai::AiLandEvaluation::GridCellOfTile);

// 0x554770: The land evaluation grid cell (8x8 tiles) that contains a tile.
s3re::game::ai::AiGridCell* ai::AiLandEvaluation::GridCellOfTile(std::uint32_t x, std::uint32_t y) {
    return GridCellWrapped((x & 0xffff) >> 3, (y & 0xffff) >> 3);
}

S3RE_FUNCTION(0x0058e1c0, AI_BuildingIfUsed_58e1c0);

// 0x58e1c0: The record of a building for the computer players, or null for an id past the building count or an unused
// slot.
s3re::game::layout::Building* AI_BuildingIfUsed_58e1c0(std::uint32_t id) {
    CGameData* world = g_aiWorld.get();
    id &= 0xffff;
    if (id > world->building_high_water) {
        return nullptr;
    }
    layout::Building* record = &world->buildings[id];
    return record->owner != 0xff ? record : nullptr;
}

}  // namespace s3re::game
