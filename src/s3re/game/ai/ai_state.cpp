// The computer players' global state: its set-up when a computer player is made and its saving into the savegame (chunks
// 0x15 to 0x17; re/computer_players.md).

#include "game/ai/ai_agents.h"
#include "game/ai/ai_area_records.h"
#include "game/ai/ai_army.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_site_queries.h"
#include "game/ai/ai_state.h"
#include "game/fileformats/map_file.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/layout.h"
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace s3re::game::fileformats {
// Types of the declarations below.
struct CMapFile;
}  // namespace s3re::game::fileformats

namespace s3re::game {

using namespace ai;

namespace {

using fileformats::CMapFile;

void WriteChunk(CMapFile* file, std::uint32_t type, std::uint32_t size, const void* data) {
    file->WriteChunkData(type, 0, size, static_cast<const std::uint8_t*>(data));
}

// The savegame chunks of the computer players' state.
constexpr std::uint32_t kChunkGroupOrders = 0x15;
constexpr std::uint32_t kChunkCensus = 0x16;
constexpr std::uint32_t kChunkArmyState = 0x17;
// The sizes in a savegame (the structs in ai_layout.h are these sizes).
constexpr std::uint32_t kGroupOrdersBytes = 0x20f8;
constexpr std::uint32_t kCensusBytes = 0x1ad8;
constexpr std::uint32_t kArmyStateBytes = 0x51c;

}  // namespace

std::uint32_t AI_SaveState(CMapFile* file);

S3RE_METHOD(0x00551b80, ai::ComputerPlayer::InitAiGlobals);
S3RE_FUNCTION(0x00596330, AI_SaveState);

// 0x551b80: Points the computer players' globals at the game's world when a computer player is made (map size, no
// current player or land evaluation yet) and resets the shared land evaluation's bookkeeping.
void ai::ComputerPlayer::InitAiGlobals() {
    const auto* computer = this;
    g_aiWorld = computer->world;
    const auto size = static_cast<std::uint16_t>(computer->world->map_size);
    g_aiMapSizeX = size;
    g_aiPlayer = nullptr;
    g_aiMapSizeY = size;
    g_aiLandEvaluation = nullptr;
    AI_CEvaLand_ResetGlobals();
    g_aiMarkBuildingTypesPending = 1;
    const std::uint32_t players = AI_CountPlayersTakingPart();
    g_aiPlayersTakingPart = players;
    g_aiUnk7e340c = 0;
}

// 0x596330: Writes the computer players' military orders, census and army state into a savegame.
std::uint32_t AI_SaveState(CMapFile* file) {
    static_assert(sizeof(AiGroupOrders) == kGroupOrdersBytes && sizeof(AiAgentData) == kCensusBytes &&
                  sizeof(AiArmyState) == kArmyStateBytes);
    WriteChunk(file, kChunkGroupOrders, kGroupOrdersBytes, &g_aiGroupOrders.get());
    WriteChunk(file, kChunkCensus, kCensusBytes, &g_aiCensus.get());
    WriteChunk(file, kChunkArmyState, kArmyStateBytes, &g_aiArmyState.get());
    return 0;
}

namespace {

// Copies a chunk's data into a global and releases the chunk.
void LoadChunk(CMapFile* file, std::uint32_t type, const fileformats::ChunkHeader* chunk, void* to,
               std::uint32_t size) {
    std::memcpy(to, static_cast<const fileformats::SaveDataChunk*>(chunk)->data, size);
    file->ReleaseChunk(type, 0);
}

// 0x5963c7 / 0x5964ab: the 20 players' hunters and catapults.
void EmptyMilitaryVectors() {
    for (std::size_t p = 0; p < layout::kPlayers; ++p) {
        g_aiHunterVectors[p].clear();
        g_aiCatapultVectors[p].clear();
    }
}

}  // namespace

std::uint32_t AI_LoadState(CMapFile* file);
std::uint32_t AI_LoadGlobals(ComputerPlayer* self, CMapFile* file);
std::uint32_t AI_SaveGlobals(ComputerPlayer* self, CMapFile* file);

S3RE_FUNCTION(0x00596380, AI_LoadState);
S3RE_FUNCTION(0x00551210, AI_LoadGlobals);
S3RE_FUNCTION(0x00551220, AI_SaveGlobals);

// 0x596380: Restores the computer players' military orders, census and army state from a savegame, or resets them for a
// new game.
std::uint32_t AI_LoadState(CMapFile* file) {
    const fileformats::ChunkHeader* const chunk = file->GetChunk(kChunkGroupOrders, 0);
    if (chunk == nullptr) {
        g_aiSkipMilitaryReset = 0;
        AI_Army_Reset(&g_aiGroupOrders.get());
        AI_ArmyState_Reset(&g_aiArmyState.get());
        AI_ResetAgentData(&g_aiCensus.get());
        g_aiCommandSender->InitBattleSpellSlots();
        EmptyMilitaryVectors();
    } else {
        LoadChunk(file, kChunkGroupOrders, chunk, &g_aiGroupOrders.get(), kGroupOrdersBytes);
        LoadChunk(file, kChunkCensus, file->GetChunk(kChunkCensus, 0), &g_aiCensus.get(), kCensusBytes);
        LoadChunk(file, kChunkArmyState, file->GetChunk(kChunkArmyState, 0), &g_aiArmyState.get(), kArmyStateBytes);
        EmptyMilitaryVectors();
        for (std::size_t p = 0; p < layout::kPlayers; ++p) {
            g_aiCatapultHuntSteps[p] = 0;
            g_aiGroupOrders.get().thief_cursors[p] = 0;
        }
    }
    g_aiRebuildSettlersPending = 1;
    g_aiSkipMilitaryReset = 1;
    return 1;
}

// 0x551210: Loads the computer players' global state at a game's start (wrapper).
std::uint32_t AI_LoadGlobals(ComputerPlayer* /*self*/, CMapFile* file) { return AI_LoadState(file); }

// 0x551220: Saves the computer players' global state into a savegame (wrapper).
std::uint32_t AI_SaveGlobals(ComputerPlayer* /*self*/, CMapFile* file) { return AI_SaveState(file); }

}  // namespace s3re::game
