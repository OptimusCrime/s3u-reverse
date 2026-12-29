// The computer players' global state: its set-up when a computer player is
// made and its saving into the savegame (computer players, session 54;
// re/computer_players.md).
//
//   0x00551b80 CComputerPlayer::InitAiGlobals() thiscall, from the
//              constructor 0x550900: g_aiWorld = this->world (+0x75c),
//              g_aiMapSizeX and g_aiMapSizeY = the low word of its map size
//              (+0x2d2d0), g_aiPlayer = g_aiLandEvaluation = 0,
//              AI::CEvaLand::ResetGlobals 0x553e00,
//              g_aiMarkBuildingTypesPending = 1, g_aiPlayersTakingPart =
//              AI::CountPlayersTakingPart 0x572370, g_aiUnk7e340c = 0. EAX =
//              the count (the caller keeps EAX's upper bytes).
//   0x00596330 AI::SaveState(CMapFile*) thiscall (Rainer\CompMapWorkerAgent.cpp),
//              through the wrapper 0x551220 from the savegame writer
//              0x509980: Dirk::CMapFile::WriteChunkData 0x4a66d0 (type, 0,
//              size, data) for chunk 0x15 g_aiGroupOrders (0x20f8 bytes),
//              0x16 g_aiCensus (0x1ad8) and 0x17 g_aiArmyState (0x51c). EAX:
//              WriteChunkData's leftover, not used (the caller's loop
//              overwrites it).
//   0x00596380 AI::LoadState(CMapFile*) thiscall, through the wrapper
//              0x551210 from CLogicThread::OnStart 0x53c9e0: chunk 0x15
//              (Dirk::CMapFile::GetChunk 0x4a60f0) missing (a new game):
//              g_aiSkipMilitaryReset = 0, AI::Army::Reset 0x591e00,
//              AI::ArmyState_Reset 0x593f50, AI::ResetAgentData 0x55b770
//              (the census), AI::InitBattleSpellSlots 0x590870; otherwise
//              the three chunks' data (+8) are copied into g_aiGroupOrders,
//              g_aiCensus and g_aiArmyState, each chunk released
//              (ReleaseChunk 0x4a6310; chunks 0x16 / 0x17 not null-checked)
//              and per player the catapult hunt steps and thief cursors
//              cleared. Both: the 20 hunter and catapult vectors emptied
//              (inlined vector::erase(begin, end): a copy loop over [end,
//              end), then end = begin), g_aiRebuildSettlersPending =
//              g_aiSkipMilitaryReset = 1. AL = 1; EAX's upper bytes: 0x100
//              (loaded) or those of catapult vector 19's old end (new game).
//   0x00551210 AI::LoadGlobals(CMapFile*) stdcall: LoadState; EAX its.
//   0x00551220 AI::SaveGlobals(CMapFile*) stdcall: SaveState; EAX its.

#include "game/fileformats/map_file.h"
#include "game/fileformats/savegame_chunks.h"
#include "msvc6/leftover_register.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/layout.h"
#include "hooks.h"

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

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __cdecl AI_CEvaLand_ResetGlobals();  // ai/ai_helpers.cpp
std::uint32_t __cdecl AI_CountPlayersTakingPart();  // ai/ai_agents.cpp
ai::AiGroupOrders* __fastcall AI_Army_Reset(ai::AiGroupOrders* self, void*);  // ai/ai_army.cpp
s3re::game::ai::AiArmyState* __fastcall AI_ArmyState_Reset(ai::AiArmyState* self, void*);  // ai/ai_site_queries.cpp
std::uint32_t __fastcall AI_ResetAgentData(s3re::game::ai::AiAgentData* self, void*);  // ai/ai_helpers.cpp

namespace {

constexpr std::uintptr_t kResetEvaLandGlobals = 0x00553e00;    // AI::CEvaLand::ResetGlobals (cdecl)
constexpr std::uintptr_t kCountPlayersTakingPart = 0x00572370;  // AI::CountPlayersTakingPart (cdecl)
constexpr std::uintptr_t kWriteChunkData = 0x004a66d0;          // Dirk::CMapFile::WriteChunkData (thiscall)
constexpr std::uintptr_t kGetChunk = 0x004a60f0;                // Dirk::CMapFile::GetChunk (thiscall)
constexpr std::uintptr_t kReleaseChunk = 0x004a6310;            // Dirk::CMapFile::ReleaseChunk (thiscall)
constexpr std::uintptr_t kArmyReset = 0x00591e00;               // AI::Army::Reset (thiscall)
constexpr std::uintptr_t kArmyStateReset = 0x00593f50;          // AI::ArmyState_Reset (thiscall)
constexpr std::uintptr_t kResetAgentData = 0x0055b770;          // AI::ResetAgentData (thiscall)
constexpr std::uintptr_t kLoadState = 0x00596380;
constexpr std::uintptr_t kSaveState = 0x00596330;

using fileformats::CMapFile;

void WriteChunk(CMapFile* file, std::uint32_t type, std::uint32_t size, const void* data) {
    file->WriteChunkData(type, 0, size, static_cast<const std::uint8_t*>(data));
}

// The savegame chunks of the computer players' state.
constexpr std::uint32_t kChunkGroupOrders = 0x15;
constexpr std::uint32_t kChunkCensus = 0x16;
constexpr std::uint32_t kChunkArmyState = 0x17;
// The sizes the original writes (the structs in ai_layout.h are these sizes).
constexpr std::uint32_t kGroupOrdersBytes = 0x20f8;
constexpr std::uint32_t kCensusBytes = 0x1ad8;
constexpr std::uint32_t kArmyStateBytes = 0x51c;

}  // namespace

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);

void __fastcall CComputerPlayer_InitAiGlobals(ai::ComputerPlayer* self, void* edx);
std::uint32_t __fastcall AI_SaveState(CMapFile* file, void* edx);

S3RE_HOOK(0x00551b80, CComputerPlayer_InitAiGlobals,decltype(&CComputerPlayer_InitAiGlobals), Original_CComputerPlayer_InitAiGlobals,
          CComputerPlayer_InitAiGlobals);
S3RE_HOOK(0x00596330, AI_SaveState, decltype(&AI_SaveState), Original_AI_SaveState, AI_SaveState);

// Purpose: Points the computer players' globals at the game's world when a
// computer player is made (map size, no current player or land evaluation
// yet) and resets the shared land evaluation's bookkeeping.
void __fastcall CComputerPlayer_InitAiGlobals(ai::ComputerPlayer* self, void* /*edx*/) {
    const auto* computer = self;
    g_aiWorld = computer->world;
    const auto size = static_cast<std::uint16_t>(computer->world->map_size);
    g_aiMapSizeX = size;
    g_aiPlayer = nullptr;
    g_aiMapSizeY = size;
    g_aiLandEvaluation = nullptr;
    S3RE_CALL(kResetEvaLandGlobals, AI_CEvaLand_ResetGlobals)();
    g_aiMarkBuildingTypesPending = 1;
    const std::uint32_t players = S3RE_CALL(kCountPlayersTakingPart, AI_CountPlayersTakingPart)();
    g_aiPlayersTakingPart = players;
    g_aiUnk7e340c = 0;
}

// Purpose: Writes the computer players' military orders, census and army
// state into a savegame.
std::uint32_t __fastcall AI_SaveState(CMapFile* file, void* /*edx*/) {
    static_assert(sizeof(AiGroupOrders) == kGroupOrdersBytes && sizeof(AiAgentData) == kCensusBytes &&
                  sizeof(AiArmyState) == kArmyStateBytes);
    WriteChunk(file, kChunkGroupOrders, kGroupOrdersBytes, &g_aiGroupOrders.get());
    WriteChunk(file, kChunkCensus, kCensusBytes, &g_aiCensus.get());
    WriteChunk(file, kChunkArmyState, kArmyStateBytes, &g_aiArmyState.get());
    return 0;  // EAX is left over in the original; the caller doesn't use it
}

namespace {

// Copies a chunk's data into a global and releases the chunk.
void LoadChunk(CMapFile* file, std::uint32_t type, const fileformats::ChunkHeader* chunk, void* to, std::uint32_t size) {
    std::memcpy(to, static_cast<const fileformats::SaveDataChunk*>(chunk)->data, size);
    file->ReleaseChunk(type, 0);
}

// 0x5963c7 / 0x5964ab: the inlined vector::erase(begin, end) of the 20
// hunter and catapult vectors (its copy loop runs over [end, end)).
void EmptyMilitaryVectors() {
    for (std::size_t p = 0; p < layout::kPlayers; ++p) {
        g_aiHunterVectors[p].end = g_aiHunterVectors[p].begin;
        g_aiCatapultVectors[p].end = g_aiCatapultVectors[p].begin;
    }
}

}  // namespace

std::uint32_t __fastcall AI_LoadState(CMapFile* file, void* edx);
std::uint32_t __fastcall AI_LoadGlobals(ComputerPlayer* self, void* edx, CMapFile* file);
std::uint32_t __fastcall AI_SaveGlobals(ComputerPlayer* self, void* edx, CMapFile* file);
using GlobalsFn = decltype(&AI_LoadGlobals);

S3RE_HOOK(0x00596380, AI_LoadState, decltype(&AI_LoadState), Original_AI_LoadState, AI_LoadState);
S3RE_HOOK(0x00551210, AI_LoadGlobals, decltype(&AI_LoadGlobals), Original_AI_LoadGlobals, AI_LoadGlobals);
S3RE_HOOK(0x00551220, AI_SaveGlobals, decltype(&AI_SaveGlobals), Original_AI_SaveGlobals, AI_SaveGlobals);

// Purpose: Restores the computer players' military orders, census and
// army state from a savegame, or resets them for a new game.
std::uint32_t __fastcall AI_LoadState(CMapFile* file, void* /*edx*/) {
    const fileformats::ChunkHeader* const chunk = file->GetChunk(kChunkGroupOrders, 0);
    std::uint32_t eax = 0x100;  // (the loop counter's leftover, see the header)
    if (chunk == nullptr) {
        g_aiSkipMilitaryReset = 0;
        S3RE_CALL(kArmyReset, AI_Army_Reset)(&g_aiGroupOrders.get(), nullptr);
        S3RE_CALL(kArmyStateReset, AI_ArmyState_Reset)(&g_aiArmyState.get(), nullptr);
        S3RE_CALL(kResetAgentData, AI_ResetAgentData)(&g_aiCensus.get(), nullptr);
        g_aiCommandSender->InitBattleSpellSlots();
        eax = msvc6::ByteOverLeftover(g_aiCatapultVectors[layout::kPlayers - 1].end, 0);  // (the leftover pointer's bytes)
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
    return eax | 1;
}

// Purpose: Loads the computer players' global state at a game's start
// (wrapper).
std::uint32_t __fastcall AI_LoadGlobals(ComputerPlayer* /*self*/, void* /*edx*/, CMapFile* file) {
    return S3RE_CALL(kLoadState, AI_LoadState)(file, nullptr);
}

// Purpose: Saves the computer players' global state into a savegame
// (wrapper).
std::uint32_t __fastcall AI_SaveGlobals(ComputerPlayer* /*self*/, void* /*edx*/, CMapFile* file) {
    return S3RE_CALL(kSaveState, AI_SaveState)(file, nullptr);
}

}  // namespace s3re::game
