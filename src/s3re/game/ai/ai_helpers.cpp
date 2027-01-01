// Small helpers of the computer players (Rainer\Cevaland.cpp, compGlobs.cpp, CompMapWorkerAgent.cpp).
//
// The AI code reaches the game through globals set before each player's turn (AI_SetCurrentPlayer): g_aiWorld, g_aiPlayer,
// g_aiPlayerNumber, g_aiPlayerSetup (the player's settings) and g_aiPlayerData (the record of its current economy area).

#include "game/ai/ai_helpers.h"
#include "game/ai/ai_layout.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/tables.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

using namespace ai;

namespace {

// A free slot of the AI's fixed-size id lists (AI_WordListInsert/Remove).
constexpr std::uint16_t kFreeSlot = 0xffff;
// Tile::area as a 24-byte index from the world: (tiles + Tile::area) / 24.
// The original keeps (tile index + this) * 3 in a register, so the upper
// half of its EAX shows it.
constexpr std::uint32_t kTileAreaIndex = 0x44d9;
// AI_AreaAlongRow looks at most this many tiles further in +x.
constexpr int kAreaSearchSteps = 16;
// x * 100 / 576 (the 3x3 cells of 64 tiles) as the compiler's multiply:
// (x * 0x38e38e39) >> 39.
constexpr std::uint32_t kDivide576Multiplier = 0x38e38e39u;
constexpr std::uint32_t kDivide576Shift = 7;  // after taking the high dword
// AI_ResetAgentData's return value (EAX of its last loop).
constexpr std::uint32_t kResetAgentDataResult = 10;

}  // namespace

std::uint32_t AI_BuildingArea(const std::uint16_t* building);
std::uint32_t AI_FreeTileArea(std::int32_t x, std::int32_t y);

void AI_SetCurrentPlayer(ai::ComputerPlayer* player);
std::uint32_t AI_WordListInsert(std::uint32_t value, std::uint16_t* list, std::uint32_t count);
std::uint32_t AI_WordListRemove(std::uint32_t value, std::uint16_t* list, std::uint32_t count);
bool AI_IsOnMap(std::int32_t v);
std::uint32_t AI_ClampToMap(std::int32_t* x, std::int32_t* y);
std::uint32_t AI_AreaGoodsAmount(const std::uint8_t* goods, const std::uint16_t* area);
s3re::game::layout::Building* AI_GetBuilding(std::uint32_t id, std::uint32_t* error);
std::uint32_t AI_RecordBestCandidate(std::uint32_t index, std::uint32_t score, std::uint32_t a, std::uint32_t b);
void BLACK_BOARD_AGENT_Init(s3re::game::ai::BlackBoardAgent* self, std::uint32_t value);

S3RE_FUNCTION(0x00551a30, AI_SetCurrentPlayer);

// 0x551a30: Makes a computer player the current one before it takes its turn: the AI code finds "its" player number,
// settings and working data through globals.
void AI_SetCurrentPlayer(ai::ComputerPlayer* player) {
    const auto* computer = player;
    g_aiPlayer = player;
    g_aiPlayerNumber = computer->player_number;
    g_aiPlayerSetup = &g_aiPlayerSetups[computer->setup_index];
    g_aiPlayerData = computer->data;
}

S3RE_FUNCTION(0x00551970, AI_WordListInsert);

// 0x551970: Adds an id (a note, building or settler id) to one of a computer player's fixed-size lists, in the first
// free (kFreeSlot) slot.
std::uint32_t AI_WordListInsert(std::uint32_t value, std::uint16_t* list, std::uint32_t count) {
    const auto n = static_cast<std::uint16_t>(count);
    for (std::uint16_t i = 0; i < n; ++i) {
        if (list[i] == kFreeSlot) {
            list[i] = static_cast<std::uint16_t>(value);
            return 1;
        }
    }
    return 0;
}

S3RE_FUNCTION(0x005519b0, AI_WordListRemove);

// 0x5519b0: Removes a number from such a list, keeping the remaining entries packed at the front.
std::uint32_t AI_WordListRemove(std::uint32_t value, std::uint16_t* list, std::uint32_t count) {
    const auto n = static_cast<std::uint16_t>(count);
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::uint16_t entry = list[i];
        if (entry == static_cast<std::uint16_t>(value)) {
            for (std::int32_t j = i; j < static_cast<std::int32_t>(n) - 1; ++j) {
                list[j] = list[j + 1];
            }
            list[n - 1] = kFreeSlot;
            return 1;
        }
        if (entry == kFreeSlot) {
            return 0;
        }
    }
    return 0;
}

S3RE_FUNCTION(0x00572090, AI_IsOnMap);

// 0x572090: Whether a coordinate lies on the map, for the computer players.
bool AI_IsOnMap(std::int32_t v) { return v >= 0 && v < static_cast<std::int32_t>(g_aiWorld.get()->map_size); }

S3RE_FUNCTION(0x00572050, AI_ClampToMap);

// 0x572050: Pulls a position a computer player computed back onto the map.
std::uint32_t AI_ClampToMap(std::int32_t* x, std::int32_t* y) {
    if (*x < 0) {
        *x = 0;
    }
    if (*y < 0) {
        *y = 0;
    }
    const auto size = static_cast<std::int32_t>(g_aiWorld.get()->map_size);
    if (*x > size) {
        *x = size;
    }
    const auto size2 = static_cast<std::int32_t>(g_aiWorld.get()->map_size);
    if (*y > size2) {
        *y = size2;
    }
    return static_cast<std::uint32_t>(size2);
}

S3RE_FUNCTION(0x0059dc10, AI_AreaGoodsAmount);

// 0x59dc10: How many units of a goods type lie on the piles of an economy area, as the computer players see it.
std::uint32_t AI_AreaGoodsAmount(const std::uint8_t* goods, const std::uint16_t* area) {
    CGameData* world = g_aiWorld.get();
    // Neither the area (word) nor the goods type (byte) is range-checked:
    // indexes past the arrays read what lies there, as the original does.
    std::uint16_t pile = world->areas[*area].piles_by_goods[*goods];
    std::uint32_t sum = 0;
    while (pile != 0) {
        const layout::Pile& record = world->piles[pile];
        sum += record.amount;
        pile = record.next;
    }
    return sum & 0xffff;
}

S3RE_FUNCTION(0x0058e170, AI_GetBuilding);

// 0x58e170: Looks up a building record by number for the computer players; null (with an error flag for a bad number)
// if there is no such building.
s3re::game::layout::Building* AI_GetBuilding(std::uint32_t id, std::uint32_t* error) {
    *error = 0;
    CGameData* world = g_aiWorld.get();
    const std::uint32_t index = id & 0xffff;
    if (index > world->building_high_water) {
        *error = 1;
        return nullptr;
    }
    layout::Building* building = &world->buildings[index];
    return building->owner != 0xff ? building : nullptr;
}

S3RE_FUNCTION(0x0058ec50, AI_RecordBestCandidate);

// 0x58ec50: Remembers, per building type, the highest priority asked for so far and the place, after resetting the
// type's countdown.
std::uint32_t AI_RecordBestCandidate(std::uint32_t index, std::uint32_t score, std::uint32_t a, std::uint32_t b) {
    const std::uint32_t i = index & 0xffff;
    AiArea* data = g_aiPlayerData;
    // (The index is not range-checked.)
    data->candidate_values[i] = g_aiCandidateDefaults[i];
    AiCandidate& candidate = data->best[i];
    if (candidate.score >= static_cast<std::uint16_t>(score)) {
        return i * 6;
    }
    candidate.score = static_cast<std::uint16_t>(score);
    candidate.a = static_cast<std::uint16_t>(a);
    candidate.b = static_cast<std::uint16_t>(b);
    return i * 3 + 0x15;
}

S3RE_METHOD(0x00554700, ai::AiLandEvaluation::GridCell);

// 0x554700: The cell at (x, y) of a computer player's map evaluation grid (Cevaland, "evaluate land").
s3re::game::ai::AiGridCell* ai::AiLandEvaluation::GridCell(std::uint32_t x, std::uint32_t y) {
    // The index wraps for any x, y (callers pass sign-extended coordinates left of or above the grid).
    const auto index = static_cast<std::int32_t>(y * width + x);
    return cells.data() + index;
}

S3RE_FUNCTION(0x0055ca60, BLACK_BOARD_AGENT_Init);

// 0x55ca60: Sets the tag of a computer player's record (probably its kind; called by the records' constructors).
void BLACK_BOARD_AGENT_Init(s3re::game::ai::BlackBoardAgent* self, std::uint32_t value) {
    self->kind = static_cast<std::uint16_t>(value);
}

S3RE_FUNCTION(0x00599610, AI_BuildingArea);

// 0x599610: The economy area a building stands in, for the computer players (0xffff for a position off the map).
std::uint32_t AI_BuildingArea(const std::uint16_t* building) {
    CGameData* world = g_aiWorld.get();
    const std::uint32_t id = *building;
    const layout::Building& record = world->buildings[id];
    const std::uint16_t x = record.door_x;
    const std::uint16_t y = record.door_y;
    if (x >= g_aiMapSizeX || y >= g_aiMapSizeY) {
        return ((id * 29) & 0xffff0000u) | 0xffffu;  // `or ax, 0FFFFh` on 29 * id
    }
    // The original indexes [world + (tile + kTileAreaIndex) * 24], the
    // tile's area word; the upper half of EAX keeps that index's.
    const std::uint32_t index = x * static_cast<std::uint32_t>(layout::kMapRowTiles) + y + kTileAreaIndex;
    return (index & 0xffff0000u) | TileAtOffset(world, TileOffset(x, y)).area;
}

S3RE_FUNCTION(0x0058b480, AI_FreeTileArea);

// 0x58b480: The economy area at a map position for the computer players, skipping blocked tiles in the +x direction; -1
// off the map.
std::uint32_t AI_FreeTileArea(std::int32_t x, std::int32_t y) {
    if (!AI_IsOnMap(x) || !AI_IsOnMap(y)) {
        return 0xffffffffu;
    }
    CGameData* world = g_aiMapWorld;
    // At x = map size the tile is the one just past the row.
    auto tile = [&](std::int32_t tx) -> layout::Tile& {
        return TileAtOffset(world, TileOffset(static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(y)));
    };
    if ((tile(x).flags & layout::kTileBlocked) != 0) {
        const auto size = static_cast<std::int32_t>(world->map_size);
        do {
            ++x;
        } while (x < size && (tile(x).flags & layout::kTileBlocked) != 0);
    }
    return tile(x).area;
}

// ---------------------------------------------------------------- counts, areas, the land grid

std::uint32_t AI_CountBuildings(std::uint32_t player, std::uint32_t type, std::uint32_t area);
std::uint32_t AI_AreaAlongRow(std::uint32_t x, std::uint32_t y);
std::uint32_t AI_ResetAgentData(s3re::game::ai::AiAgentData* self);

S3RE_FUNCTION(0x0059dac0, AI_CountBuildings);

// 0x59dac0: Counts a computer player's finished buildings of one type in an economy area. Original quirk, kept: an area
// other than 0 counts them everywhere.
std::uint32_t AI_CountBuildings(std::uint32_t player, std::uint32_t type, std::uint32_t area) {
    std::uint32_t count = 0;
    std::uint32_t error = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        const auto* building = static_cast<const layout::Building*>(AI_GetBuilding(id, &error));
        if (building != nullptr && building->owner == static_cast<std::uint8_t>(player) && building->buildup == 0 &&
            Value(building->art) == static_cast<std::uint8_t>(type)) {
            const std::uint16_t number = static_cast<std::uint16_t>(id);
            const auto found = static_cast<std::uint16_t>(AI_BuildingArea(&number));
            if (static_cast<std::uint16_t>(area) == found || static_cast<std::uint16_t>(area) != 0) {
                ++count;
            }
        }
    } while (error == 0);
    return (error & 0xffff0000u) | (count & 0xffffu);
}

S3RE_FUNCTION(0x005996c0, AI_AreaAlongRow);

// 0x5996c0: The economy area at a map position for the computer players; on a tile without an area it looks up to 16
// tiles further in +x (0xffff off the map).
std::uint32_t AI_AreaAlongRow(std::uint32_t x, std::uint32_t y) {
    const std::uint16_t sizeX = g_aiMapSizeX;
    if (static_cast<std::uint16_t>(x) >= sizeX || static_cast<std::uint16_t>(y) >= g_aiMapSizeY) {
        return 0xffff;
    }
    CGameData* world = g_aiWorld.get();
    y &= 0xffff;
    // The original's register holds (tile index + kTileAreaIndex) * 3; times
    // 8 it is the offset of the tile's area word (see AI_BuildingArea).
    const auto index3 = [&](std::uint32_t tx) {
        return ((tx & 0xffff) * static_cast<std::uint32_t>(layout::kMapRowTiles) + y + kTileAreaIndex) * 3;
    };
    const auto area = [&](std::uint32_t tx) { return TileAtOffset(world, TileOffset(tx & 0xffff, y)).area; };
    std::uint32_t upper = index3(x);
    if (area(x) == 0) {
        for (int steps = 0; steps < kAreaSearchSteps; ++steps) {
            ++x;
            if (static_cast<std::int32_t>(x & 0xffff) >= static_cast<std::int32_t>(sizeX) - 1) {
                upper = 0;
                break;
            }
            upper = index3(x);
            if (area(x) != 0) {
                break;
            }
        }
    }
    return (upper & 0xffff0000u) | area(x);
}

S3RE_METHOD(0x00551910, ai::ComputerPlayer::DoomNote);

// 0x551910: Marks a blackboard note of a computer player for deletion: adds its id to the player's doomed notes (up to
// 50), which DeleteDoomedNotes deletes after the next active note's turn.
std::uint32_t ai::ComputerPlayer::DoomNote(std::uint32_t id) {
    auto* player = this;
    const std::uint32_t added = AI_WordListInsert(id, player->doomed_notes, kDoomedNoteSlots);
    if (added != 0) {
        ++player->doomed_note_count;
    }
    return added;
}

S3RE_METHOD(0x00554730, ai::AiLandEvaluation::GridCellWrapped);

// 0x554730: A cell of a computer player's map evaluation grid, with the coordinates wrapped around the grid size.
s3re::game::ai::AiGridCell* ai::AiLandEvaluation::GridCellWrapped(std::uint32_t x, std::uint32_t y) {
    const std::uint32_t row = y % height;
    const std::uint32_t column = x % width;
    return cells.data() + (row * width + column);
}

S3RE_METHOD(0x00554530, ai::AiLandEvaluation::GridSumAround);

// 0x554530: Sums the evaluation values of the 3x3 grid cells around a cell into it (probably how good the surroundings
// of a place are for a building), three of them scaled to percentages.
void ai::AiLandEvaluation::GridSumAround(std::uint32_t x, std::uint32_t y) {
    const auto* evaluation = this;
    auto* cell = static_cast<AiGridCell*>(GridCell(x & 0xffff, y & 0xffff));
    cell->trees_around = 0;
    cell->stones_around = 0;
    for (std::uint16_t& sum : cell->resources_around) {
        sum = 0;
    }
    cell->grain_land_around = 0;
    cell->wine_land_around = 0;
    cell->rice_land_around = 0;
    std::uint32_t sumB = 0, sumC = 0, sumD = 0;
    for (std::uint32_t i = 0; i < 3; ++i) {
        for (std::uint32_t j = 0; j < 3; ++j) {
            const auto cx = static_cast<std::int16_t>(i + x - 1);
            const auto cy = static_cast<std::int16_t>(j + y - 1);
            if (cx < 0 || static_cast<std::uint32_t>(static_cast<std::int32_t>(cx)) >= evaluation->width || cy < 0 ||
                static_cast<std::uint32_t>(static_cast<std::int32_t>(cy)) >= evaluation->height) {
                continue;
            }
            const auto* other = static_cast<const AiGridCell*>(
                GridCell(static_cast<std::uint32_t>(cx), static_cast<std::uint32_t>(cy)));
            cell->trees_around = static_cast<std::uint8_t>(cell->trees_around + other->trees);
            cell->stones_around = static_cast<std::uint16_t>(cell->stones_around + other->stones);
            for (std::size_t k = 0; k < 6; ++k) {
                cell->resources_around[k] = static_cast<std::uint16_t>(cell->resources_around[k] + other->resources[k]);
            }
            sumB += other->grain_land_percent;
            sumC += other->wine_land_percent;
            sumD += other->rice_land_percent;
        }
    }
    std::uint32_t low = 0;
    const auto percent = [&low](std::uint32_t sum) {
        const std::uint64_t product = static_cast<std::uint64_t>(sum * 100u) * kDivide576Multiplier;
        low = static_cast<std::uint32_t>(product);
        return static_cast<std::uint8_t>((product >> 32) >> kDivide576Shift);
    };
    cell->grain_land_around = percent(sumB);
    cell->wine_land_around = percent(sumC);
    cell->rice_land_around = percent(sumD);
}

S3RE_FUNCTION(0x0055b770, AI_ResetAgentData);

// 0x55b770: Clears the computer players' census (at the start of a game or when it is created), and empties the
// players' hunter vectors.
std::uint32_t AI_ResetAgentData(AiAgentData* data) {
    for (std::uint32_t& value : data->dwords18e4) {
        value = 0;
    }
    std::memset(data->buildings, 0, sizeof(data->buildings));
    data->buildings_counted = 0;
    std::memset(data->soldiers, 0, sizeof(data->soldiers));
    for (std::int32_t* array :
         {data->other_settlers, data->pioneers, data->geologists, data->thieves, data->all_settlers}) {
        std::memset(array, 0, sizeof(data->other_settlers));
    }
    for (std::vector<std::uint32_t>& catapults : g_aiCatapultVectors) {
        catapults.clear();
    }
    data->settlers_counted = 0;
    data->unk002 = 0;
    data->team_strength_valid = 0;
    for (std::size_t p = 0; p < layout::kPlayers; ++p) {
        data->team_strength[p] = 0;
        data->geologists[p] = 0;
        data->thieves[p] = 0;
        data->pioneers[p] = 0;
        data->all_settlers[p] = 0;
        for (std::size_t group = 0; group < kUnitGroups; ++group) {
            data->group_target_buildings[p][group] = 0;
            data->group_defending[p][group] = 0;
        }
    }
    return kResetAgentDataResult;
}

}  // namespace s3re::game
