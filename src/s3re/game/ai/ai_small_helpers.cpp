// Small helpers of the computer players (Rainer\Cevaland.cpp, "land
// evaluation", and Rainer\CompMapWorkerAgent.cpp; batch 26). Globals as in
// ai_helpers.cpp: 0x7e3408 the world, 0x7e3412 / 0x7e3414 the map size (y /
// x, uint16 copies).
//
// CComputerPlayer_DoomNoteId (0x00551780): (id) thiscall, ret 4:
//   CComputerPlayer_DoomNote(id). EAX = its result. Was
//   AI_List32AddValue_551780.
// CComputerPlayer_DoomNoteOf (0x00551760): (note) thiscall, ret 4: passes
//   the note's id (word +8) to 0x551780 (was AI_List32AddWord8_551760).
//   The original loads it with `mov dx`, so the upper half of the pushed
//   dword is the caller's EDX (ours gets it as the EDX parameter);
//   AI_WordListInsert stores only the low word.
//   EAX = 0x551780's result.
// AI_CEvaLand_ResetGrid (0x00554070): () +0x140, +0x144, +0x148,
//   +0x14c, +0x158 = 0 (grid width, height, two more sizes, grid pointer of
//   the land evaluation, see AI_CEvaLand_GridCellWrapped); EAX = 0.
// AI_TileCentre_554880 (0x00554880): (x, y, u16* outX, u16* outY) ret 0x10,
//   ECX unused: *outX = x * 8 + 4, *outY = y * 8 + 4 (the centre of an
//   8x8 block in tiles). EAX = y (the register keeps the last loaded
//   argument).
// AI_TileOwner (0x00599570): fastcall (ECX = const u16* x, EDX =
//   const u16* y): if x < map size x (0x7e3414) and y < map size y
//   (0x7e3412) (16-bit compares): AX = byte +8 of tile (x, y) (world +
//   0x67444 + (x * 0x300 + y) * 24 + 8: Tile::owner, the player owning the
//   ground, per re/structs.md; this comment once guessed terrain); else AX
//   = 0xffff. Callers use AX. The upper half of EAX is (x * 0x300 + y) * 3
//   >> 16 on the map and the caller's EAX off it (ours: 0 there).
// AI_CellCentreOwner (0x00554850): (bx, by) ret 8, ECX unused:
//   AI_TileOwner of (bx * 8 + 4, by * 8 + 4) (dwords stored over its own
//   arguments). EAX as above, where the caller's EAX is bx * 8 + 4.
// AI_CEvaLand_GridCellOfTile (0x00554770): (x, y) thiscall, ret 8:
//   AI_CEvaLand_GridCellWrapped(x / 8, y / 8) (low words only). EAX = the cell.
// AI_BuildingIfUsed_58e1c0 (0x0058e1c0): fastcall (ECX = id; low word): the
//   building record (world + 0x1499e64 + id * 0x3a) if id <= the building
//   count (+0x1499e60, unsigned) and its first byte is not 0xff (unused
//   slot), else null.
// AI_BlackBoardEmptyVirtual (0x0055ec00): (value) thiscall, ret 4: an empty
//   virtual shared by the notes' vtables (slots 2 and 3) and the agents'
//   (slots 11 and 12; identical code folded): calls NoOp_ret4 0x582530
//   (value) with ECX unchanged. EAX = value (loaded for the push, kept by
//   the no-op). Was StaticInitExpr_55ec00 (it is no static initializer).
// BLACK_BOARD_AGENT_DeleteThis (0x0056faf0): () thiscall: slot 1 of every
//   agent and note vtable: unless this is null, its slot 0 (the scalar
//   deleting destructor) with 1. EAX: the destructor's (null: left over;
//   nothing calls the slot).

#include "game/framework/virtuals.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/raw.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

// ai_helpers.cpp
std::uint32_t __fastcall CComputerPlayer_DoomNote(ai::ComputerPlayer* self, void* edx, std::uint32_t value);
s3re::game::ai::AiGridCell* __fastcall AI_CEvaLand_GridCellWrapped(ai::AiLandEvaluation* self, void* edx, std::uint32_t x, std::uint32_t y);

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
void __cdecl NoOp_ret4();  // ai/ai_constant_slots.cpp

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

using GridCellOfTileFn = ai::AiGridCell*(__fastcall*)(ai::AiLandEvaluation* self, void* edx, std::uint32_t x, std::uint32_t y);

void __fastcall CComputerPlayer_DoomNoteId(ai::ComputerPlayer* self, void* edx, std::uint32_t value);
void __fastcall CComputerPlayer_DoomNoteOf(ai::ComputerPlayer* self, void* edx, s3re::game::ai::BlackBoardNote* record);
void __fastcall AI_CEvaLand_ResetGrid(ai::AiLandEvaluation* self, void* edx);
std::uint32_t __fastcall AI_TileCentre_554880(ai::AiLandEvaluation* self, void* edx, std::uint32_t x, std::uint32_t y, std::uint16_t* outX,
                                             std::uint16_t* outY);
std::uint32_t __fastcall AI_TileOwner(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t __fastcall AI_CellCentreOwner(ai::AiLandEvaluation* self, void* edx, std::uint32_t bx, std::uint32_t by);
s3re::game::ai::AiGridCell* __fastcall AI_CEvaLand_GridCellOfTile(ai::AiLandEvaluation* self, void* edx, std::uint32_t x, std::uint32_t y);
s3re::game::layout::Building* __fastcall AI_BuildingIfUsed_58e1c0(std::uint32_t id);

S3RE_HOOK(0x00551780, CComputerPlayer_DoomNoteId,decltype(&CComputerPlayer_DoomNoteId), Original_CComputerPlayer_DoomNoteId,
          CComputerPlayer_DoomNoteId);

// Purpose: Marks a computer player's blackboard note for deletion by its id
// (a thin wrapper of CComputerPlayer_DoomNote).
void __fastcall CComputerPlayer_DoomNoteId(ai::ComputerPlayer* self, void* /*edx*/, std::uint32_t id) {
    CComputerPlayer_DoomNote(self, nullptr, id);
}

S3RE_HOOK(0x00551760, CComputerPlayer_DoomNoteOf,decltype(&CComputerPlayer_DoomNoteOf), Original_CComputerPlayer_DoomNoteOf,
          CComputerPlayer_DoomNoteOf);

// Purpose: Marks a computer player's blackboard note for deletion (by the
// note's id).
void __fastcall CComputerPlayer_DoomNoteOf(ai::ComputerPlayer* self, void* /*edx*/, s3re::game::ai::BlackBoardNote* note) {
    CComputerPlayer_DoomNoteId(self, nullptr, note->id);
}

S3RE_HOOK(0x00554070, AI_CEvaLand_ResetGrid,decltype(&AI_CEvaLand_ResetGrid), Original_AI_CEvaLand_ResetGrid,
          AI_CEvaLand_ResetGrid);

// Purpose: Forgets the land evaluation grid of a computer player (sizes and
// pointer to 0, after the grid was freed).
void __fastcall AI_CEvaLand_ResetGrid(ai::AiLandEvaluation* self, void* /*edx*/) {
    auto* evaluation = self;
    evaluation->width = 0;
    evaluation->height = 0;
    evaluation->cell_count = 0;
    evaluation->tiles_per_cell = 0;
    evaluation->cells = nullptr;
}

using TileCentreFn = decltype(&AI_TileCentre_554880);
S3RE_HOOK(0x00554880, AI_TileCentre_554880, TileCentreFn, Original_AI_TileCentre_554880, AI_TileCentre_554880);

// Purpose: The tile in the middle of an 8x8 block of the computer players'
// coarse map grid.
std::uint32_t __fastcall AI_TileCentre_554880(ai::AiLandEvaluation* /*self*/, void* /*edx*/, std::uint32_t x, std::uint32_t y, std::uint16_t* outX,
                                             std::uint16_t* outY) {
    *outX = static_cast<std::uint16_t>(x * 8 + 4);
    *outY = static_cast<std::uint16_t>(y * 8 + 4);
    return y;
}

using TileOwnerFn = decltype(&AI_TileOwner);
S3RE_HOOK(0x00599570, AI_TileOwner, TileOwnerFn, Original_AI_TileOwner, AI_TileOwner);

// Purpose: The owner of a tile's ground for the computer players (tile byte
// +8), or 0xffff off the map. Was AI_TileByte8_599570.
std::uint32_t __fastcall AI_TileOwner(const std::uint16_t* x, const std::uint16_t* y) {
    return TileOwnerOrNone(*x, *y, 0);
}

using CellOwnerFn = decltype(&AI_CellCentreOwner);
S3RE_HOOK(0x00554850, AI_CellCentreOwner, CellOwnerFn, Original_AI_CellCentreOwner,
          AI_CellCentreOwner);

// Purpose: The owner of the ground at the centre of a cell (8x8 tiles) of
// the computer players' land grid. Was AI_BlockCentreByte8_554850.
std::uint32_t __fastcall AI_CellCentreOwner(ai::AiLandEvaluation* /*self*/, void* /*edx*/, std::uint32_t bx, std::uint32_t by) {
    const std::uint32_t x = bx * 8 + 4;
    const std::uint32_t y = by * 8 + 4;
    return TileOwnerOrNone(static_cast<std::uint16_t>(x), static_cast<std::uint16_t>(y), x & 0xffff0000u);
}

S3RE_HOOK(0x00554770, AI_CEvaLand_GridCellOfTile, decltype(&AI_CEvaLand_GridCellOfTile), Original_AI_CEvaLand_GridCellOfTile,
          AI_CEvaLand_GridCellOfTile);

// Purpose: The land evaluation grid cell (8x8 tiles) that contains a tile.
s3re::game::ai::AiGridCell* __fastcall AI_CEvaLand_GridCellOfTile(ai::AiLandEvaluation* self, void* /*edx*/, std::uint32_t x, std::uint32_t y) {
    return AI_CEvaLand_GridCellWrapped(self, nullptr, (x & 0xffff) >> 3, (y & 0xffff) >> 3);
}

using BuildingIfUsedFn = decltype(&AI_BuildingIfUsed_58e1c0);
S3RE_HOOK(0x0058e1c0, AI_BuildingIfUsed_58e1c0, BuildingIfUsedFn, Original_AI_BuildingIfUsed_58e1c0,
          AI_BuildingIfUsed_58e1c0);

// Purpose: The record of a building for the computer players, or null for
// an id past the building count or an unused slot.
s3re::game::layout::Building* __fastcall AI_BuildingIfUsed_58e1c0(std::uint32_t id) {
    CGameData* world = g_aiWorld.get();
    id &= 0xffff;
    if (id > world->building_high_water) {
        return nullptr;
    }
    layout::Building* record = &world->buildings[id];
    return record->owner != 0xff ? record : nullptr;
}

constexpr std::uintptr_t kNoOpRet4 = 0x00582530;  // NoOp_ret4 (ret 4)

std::uint32_t __fastcall AI_BlackBoardEmptyVirtual(ai::BlackBoardAgent* self, void* edx, std::uint32_t value);

using ThisValueFn = decltype(&AI_BlackBoardEmptyVirtual);
S3RE_HOOK(0x0055ec00, AI_BlackBoardEmptyVirtual, ThisValueFn, Original_AI_BlackBoardEmptyVirtual,
          AI_BlackBoardEmptyVirtual);

// Purpose: The empty base slot the notes' and agents' empty virtual calls:
// NoOp_ret4 (0x582530) under this type (S3RE_FOLDED, game/call.h).
void __fastcall BlackBoard_EmptyBaseSlot(const void* /*self*/, void* /*edx*/, std::uint32_t /*value*/) {}
S3RE_FOLDED(0x00582530, NoOp_ret4, BlackBoard_EmptyBaseSlot);

// Purpose: A virtual of the AI notes and agents that does nothing (none of
// the computer player's code calls those slots, as far as seen).
std::uint32_t __fastcall AI_BlackBoardEmptyVirtual(ai::BlackBoardAgent* self, void* /*edx*/, std::uint32_t value) {
    S3RE_CALL(kNoOpRet4, BlackBoard_EmptyBaseSlot)(self, nullptr, value);
    return value;
}

std::uint32_t __fastcall BLACK_BOARD_AGENT_DeleteThis(ai::BlackBoardAgent* self, void* edx);

using ThisFn = decltype(&BLACK_BOARD_AGENT_DeleteThis);
S3RE_HOOK(0x0056faf0, BLACK_BOARD_AGENT_DeleteThis, ThisFn, Original_BLACK_BOARD_AGENT_DeleteThis,
          BLACK_BOARD_AGENT_DeleteThis);

// Purpose: Deletes an AI agent or note through its own destructor (a
// "delete this" helper; none of the AI code calls it, as far as seen).
std::uint32_t __fastcall BLACK_BOARD_AGENT_DeleteThis(ai::BlackBoardAgent* self, void* /*edx*/) {
    if (self == nullptr) {
        return 0;
    }
    constexpr std::uint32_t kDeleteMemory = 1;
    return framework::DestructorOf(self).DeletingDestructor(kDeleteMemory);
}

}  // namespace s3re::game
