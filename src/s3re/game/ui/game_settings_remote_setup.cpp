// A client of a network game takes over the host's game setup.

#include "game/framework/critical_section.h"
#include "game/debug_log.h"
#include "game/strings.h"
#include "game/fileformats/file_check.h"
#include "game/fileformats/map_file.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/program.h"
#include "game/fileformats/savegame_chunks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <memory>

namespace s3re::game {

namespace {

constexpr std::uint32_t kChunkGame = 0x1a;  // the savegame's game values (fileformats/savegame_chunks.h)
constexpr std::uint32_t kChunkMapInfo = 1;
constexpr std::uint32_t kChunkRandomMap = 5;
constexpr std::uint32_t kRandomMapKind = 2;  // chunk 1's kind of a random map (re/game_setup.md)
constexpr std::uint32_t kMaxStartPositions = 20;
constexpr std::uint32_t kRandomMapSizeBase = 32;

// The savegame's chunk 0x1a as RemoteSetup reads it (SaveSetup1AChunk).
using GameChunk = fileformats::SaveSetup1AChunk;

// Chunk 1 of a random map (0x20 bytes, as the map dialog builds it).
using fileformats::MapInfoChunk;

// A savegame: its file and its chunk 0x1a.
// Returns whether the setup failed.
bool OpenSavegame(GameSettings* self) {
    char* guidText = nullptr;
    TextOfUniqueNumber(&self->game_guid, &guidText);
    const std::string path =
        g_gameFolder + texts::kSaveMultiPath.c_str() + guidText + texts::kMultiplayerSaveExtension.c_str();
    self->map_file->Open(&path, fileformats::kOpenRead);
    FreeUniqueNumberText(&guidText);

    const auto* chunk = static_cast<const GameChunk*>(self->map_file->GetChunk(kChunkGame, 0));
    if (chunk == nullptr || !fileformats::IsWholeSavegame(*self->map_file)) {
        self->map_file->Close();
        return true;
    }
    // (The original reads it at the end, from a chunk that Close may have freed.)
    self->local_net_id = chunk->local_player_id;
    bool failed = false;
    DebugLog(texts::kCfgCounter2, self->saved_tick, chunk->tick);
    const bool guidDiffers = std::memcmp(chunk->game_guid, self->game_guid, sizeof(self->game_guid)) != 0;
    DebugLog(texts::kCfgThreeValues, guidDiffers ? 1 : 0, self->saved_tick != chunk->tick ? 1 : 0,
             self->saved_seed != chunk->seed ? 1 : 0);
    if (guidDiffers || self->saved_tick != chunk->tick || self->saved_seed != chunk->seed) {
        self->map_file->Close();
        failed = true;
    }
    self->map_file->ReleaseChunk(kChunkGame, 0);
    if (!failed) {
        self->is_savegame = 1;
    }
    return failed;
}

// A random map: a memory-only file with
// chunks 1 and 5.
void MakeRandomMap(GameSettings* self, std::uint32_t mapSize, std::uint32_t field0c, std::uint32_t symmetry,
                   std::uint32_t seed) {
    self->map_file->SetMemoryOnly();
    MapInfoChunk info{};
    info.key = kChunkMapInfo;
    info.size = sizeof(MapInfoChunk);
    info.kind = kRandomMapKind;
    const std::uint32_t offset = mapSize - kRandomMapSizeBase;
    info.slot_count = ((offset * offset) >> 14) + 1;
    if (info.slot_count >= kMaxStartPositions) {
        info.slot_count = kMaxStartPositions;
    }
    self->map_file->AddChunk(kChunkMapInfo, 0, &info);
    fileformats::RandomMapChunk chunk{};
    chunk.key = kChunkRandomMap;
    chunk.size = sizeof(fileformats::RandomMapChunk);
    chunk.map_size = mapSize;
    chunk.field0c = field0c;
    chunk.symmetry = symmetry;
    chunk.seed = seed;
    self->map_file->AddChunk(kChunkRandomMap, 0, &chunk);
}

// A map file. Returns whether it failed.
bool OpenMap(GameSettings* self, std::uint32_t checksum) {
    const std::string path = g_gameFolder + texts::kMapFolder.c_str() + self->map_name;
    self->map_file->Open(&path, fileformats::kOpenRead);
    if (self->map_file->GetChecksum() != checksum || !fileformats::IsWholeMap(*self->map_file)) {
        self->map_file->Close();
        return true;
    }
    return false;
}

// Whether the map name is "\Random".
bool IsRandomMapName(const GameSettings* self) {
    return self->map_name == std::string(texts::kBackslash.c_str()) + g_randomMapName;
}

}  // namespace

S3RE_METHOD(0x004322e0, GameSettings::RemoteSetup);

// On a client of a network game, takes the game setup the host sent (map or savegame, options, the number of players)
// into the game settings and opens the same map file (or the saved game, or builds the same random map); false when the
// file is missing, differs or is damaged (the original's looks at the first two alone: docs/known_differences.md).
bool GameSettings::RemoteSetup(std::uint32_t playerCount, std::uint32_t option2a, std::uint32_t byClan,
                               const std::string* mapName, std::uint32_t checksum, std::uint32_t startGoods,
                               std::uint32_t seed, std::uint32_t mapSize, std::uint32_t field0c, std::uint32_t symmetry,
                               std::uint32_t mapSeed, std::uint32_t savegame, const std::uint32_t* guid,
                               std::uint32_t counter, std::uint32_t savedSeed, std::uint32_t silenceChoice,
                               std::uint32_t amazons, std::uint32_t goodsObjective, std::uint32_t ngoTimeout) {
    const GameLock locked(&this->lock);
    DebugLog(texts::kNetRemoteSetupMap, mapName->c_str());
    const std::uint32_t amazonsByte = amazons & 0xff;
    DebugLog(texts::kNetRemoteSetupAmazons, amazonsByte);
    multiplayer = 1;
    is_host = 0;
    map_name = *mapName;
    this->option2a = static_cast<std::uint8_t>(option2a);
    by_clan = static_cast<std::uint8_t>(byClan);
    start_goods = startGoods;
    this->silence_choice = silenceChoice;
    // The seed and the two bytes after it, as the original.
    std::memcpy(&this->seed, &seed, sizeof(seed));
    std::memcpy(game_guid, guid, sizeof(game_guid));
    saved_seed = static_cast<std::uint16_t>(savedSeed);
    saved_tick = counter;
    randomRaceAmazons = static_cast<std::uint8_t>(amazons);
    goods_objective = static_cast<std::uint8_t>(goodsObjective);
    ngo_timeout = ngoTimeout;
    DebugLog(texts::kNetRemoteSetupAmazons2, amazonsByte, amazonsByte);

    map_file = std::make_unique<fileformats::CMapFile>(0);

    bool failed = false;
    if ((savegame & 0xff) != 0) {
        failed = OpenSavegame(this);
    } else if (IsRandomMapName(this)) {
        MakeRandomMap(this, mapSize, field0c, symmetry, mapSeed);
    } else {
        failed = OpenMap(this, checksum);
    }

    for (auto n = static_cast<std::int32_t>(playerCount); n > 0; --n) {
        player_setups.Append(DirkPlayer());
    }

    return !failed && map_file->GetError() == 0;
}

}  // namespace s3re::game
