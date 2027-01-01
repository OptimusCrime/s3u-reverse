// The computer players' shared land evaluation (Rainer\Cevaland.cpp, "CEvaLand", our name from the file) and its
// records of the economy areas they own (re/computer_players.md "The site trees"). All computer players share one
// object, made with the first and gone with the last of them.

#include "game/ai/ai_area_records.h"
#include "game/ai/ai_layout.h"
#include "game/globals.h"
#include "game/layout.h"
#include "registration.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>

namespace s3re::game {

using namespace ai;

namespace {

constexpr std::uint32_t kTilesPerCell = 64;
constexpr std::int32_t kCellSide = 8;

std::weak_ptr<AiLandEvaluation> g_sharedLandEvaluation;

}  // namespace

std::shared_ptr<AiLandEvaluation> AI_CEvaLand_Acquire();
void AI_CEvaLand_ResetGlobals();
std::uint32_t AI_IsForceProduction(std::uint32_t player, std::uint32_t area);

S3RE_METHOD(0x00558e80, ai::AiLandEvaluation::RemoveArea);
S3RE_METHOD(0x00573be0, ai::AiLandEvaluation::FindArea);
S3RE_METHOD(0x00553e10, ai::AiLandEvaluation::AiLandEvaluation);
S3RE_METHOD(0x00553fe0, ai::AiLandEvaluation::~AiLandEvaluation);
S3RE_METHOD(0x00553ea0, ai::AiLandEvaluation::Init);
S3RE_FUNCTION(0x00572fa0, AI_IsForceProduction);

// 0x558e80: Removes the record of an economy area from a computer player's list when the player loses the area; marks
// the list as changed.
void ai::AiLandEvaluation::RemoveArea(std::uint32_t area, std::uint32_t player) {
    const std::uint32_t index = player & 0xffff;
    std::list<AiArea>& records = areas[index];
    const auto record = std::find_if(records.begin(), records.end(), [area](const AiArea& one) {
        return one.area == static_cast<std::uint16_t>(area);
    });
    if (record != records.end()) {
        records.erase(record);
        areas_changed[index] = 1;
    }
}

// 0x573be0: A computer player's record of one economy area (its build priorities, building counts and flags), or null.
AiArea* ai::AiLandEvaluation::FindArea(std::uint32_t player, std::uint32_t area) {
    for (AiArea& record : areas[player & 0xffff]) {  // (not range-checked)
        if (record.area == static_cast<std::uint16_t>(area)) {
            return &record;
        }
    }
    return nullptr;
}

// Gives a computer player the shared land evaluation object, making it with the first player.
std::shared_ptr<AiLandEvaluation> AI_CEvaLand_Acquire() {
    std::shared_ptr<AiLandEvaluation> land = g_sharedLandEvaluation.lock();
    if (land == nullptr) {
        land = std::make_shared<AiLandEvaluation>();
        g_sharedLandEvaluation = land;
    }
    return land;
}

// The next computer player gets a new land evaluation (at the first one of a game).
void AI_CEvaLand_ResetGlobals() { g_sharedLandEvaluation.reset(); }

ai::AiLandEvaluation::AiLandEvaluation() { Init(); }

ai::AiLandEvaluation::~AiLandEvaluation() { g_aiLandEvaluation = nullptr; }

// 0x553ea0: Builds and evaluates the land grid (8 x 8 tiles per cell) for the current map; makes this the land
// evaluation in use.
void ai::AiLandEvaluation::Init() {
    const auto* world = g_aiPlayer.get()->world;
    const std::int32_t side = static_cast<std::int32_t>(world->map_size) / kCellSide;
    tiles_per_cell = kTilesPerCell;
    cursor_x = 0;
    cursor_y = 0;
    width = static_cast<std::uint32_t>(side);
    height = static_cast<std::uint32_t>(side);
    cell_count = width * height;
    cells.assign(cell_count, AiGridCell{});
    std::memset(areas_changed, 0, sizeof(areas_changed));
    EvaluateAllCells();
    SumAllCells();
    g_aiLandEvaluation = this;
}

// 0x572fa0: Whether the computer player has ordered forced production in an economy area (probably to get goods it
// urgently needs). An area without a record would fault, as in the original.
std::uint32_t AI_IsForceProduction(std::uint32_t player, std::uint32_t area) {
    return g_aiLandEvaluation->FindArea(player, area)->force_production;
}

}  // namespace s3re::game
