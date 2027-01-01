// Loading a savegame's setup into the game settings: the first step of loading a game (CLogicThread::OnStart then loads
// the world from the same file). The chunks are described in fileformats/savegame_chunks.h; GameSettings::SaveSetup
// writes them.

#include "game/framework/win32_throwers.h"
#include "game/framework/virtuals.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/fileformats/map_file.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/framework/critical_section.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/game_settings_new_game.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/program.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <memory>

namespace s3re::game {

using fileformats::CMapFile;
using fileformats::SaveChunk;

namespace {

constexpr std::uint32_t kLoaded = 0;
constexpr std::uint32_t kUnreadable = 1;
constexpr std::uint32_t kNeedsAmazons = 2;

constexpr std::uint32_t kGuidErrorLine = 495;  // 0x1ef
constexpr std::uint32_t kNoValue = 0xffffffff;

// chunk 0x14 record types and the setup types they become
constexpr std::uint8_t kSavedLocalPlayer = 1;  // -> 0 (human)
constexpr std::uint8_t kSavedType3 = 3;        // -> 2 (computer)
constexpr std::uint32_t kHuman = 0;
constexpr std::uint32_t kComputer = 2;

template <typename Chunk>
const Chunk* GetChunk(CMapFile* file, SaveChunk type) {
    return static_cast<const Chunk*>(file->GetChunk(static_cast<std::uint32_t>(type), 0));
}

void ReleaseChunk(CMapFile* file, SaveChunk type) { file->ReleaseChunk(static_cast<std::uint32_t>(type), 0); }

}  // namespace

// Without chunk 0x1a: a new GUID; a failure throws (0x432e36..0x432f37;
// NewGame's 0x431b80..0x431c89 is the same code).
void CreateGameGuid(GameSettings* self, std::uint32_t line) {
    if (NewUniqueNumber(&self->game_guid) >= 0) {
        return;
    }
    const std::string location(texts::kEmpty.c_str());
    const std::int32_t result = NewUniqueNumber(&self->game_guid);
    Win32_ThrowHResult(texts::kErrorCheck.c_str(), texts::kGameParamsFile.c_str(), line, result, &location);
}

namespace {

// Chunks 0x1a, 0x1b and 0x1e.
void TakeGameValues(GameSettings* self, const fileformats::SaveSetup1AChunk* game,
                    const fileformats::SaveSetup1BChunk* options, const fileformats::SaveSetup1EChunk* objectives) {
    if (game == nullptr) {
        self->local_net_id = 0;
        CreateGameGuid(self, kGuidErrorLine);
    } else {
        self->local_net_id = game->local_player_id;
        for (int i = 0; i < 4; ++i) {
            self->game_guid[i] = game->game_guid[i];
        }
        self->saved_tick = game->tick;
        self->saved_seed = game->seed;
        DebugLog(texts::kCfgCounter, game->tick);
    }
    if (options != nullptr) {
        self->valueC8 = options->valueC8;
        self->start_goods = options->start_goods;
    } else {
        self->valueC8 = 0;
        self->start_goods = 0;
    }
    if (objectives != nullptr) {
        self->randomRaceAmazons = objectives->random_race_amazons;
        self->goods_objective = objectives->goods_objective;
    } else {
        self->randomRaceAmazons = 0;
        self->goods_objective = 0;
    }
}

// One record of chunk 0x14.
void TakePlayerRecord(GameSettings* self, const fileformats::SavedPlayerSetup& stored) {
    const fileformats::SavedPlayerSetup record = stored;
    const std::uint32_t netId = record.value10;
    const std::uint32_t slot = record.index;
    const std::uint32_t party = record.party;
    const std::uint8_t savedType = record.type;
    TeamVector& teams = self->teams;
    while (party >= teams.size()) {
        teams.Insert(CTeam(static_cast<std::int32_t>(teams.size())));
    }
    self->net_ids.Append(static_cast<int>(netId));
    teams[party].AddPlayerId(static_cast<std::int32_t>(slot));
    std::uint32_t type = savedType;
    if (savedType == kSavedLocalPlayer) {
        type = kHuman;
    } else if (savedType == kSavedType3) {
        type = kComputer;
    }
    DirkPlayer& setup = self->player_setups.At(static_cast<std::int32_t>(slot));
    setup.Set(type, type == kComputer ? 1 : 0, party, record.race, 1, record.saved_values[0], record.saved_values[1],
              record.saved_values[2], record.zero_a);
    setup.LogSlot();
}

void TakePlayers(GameSettings* self, const fileformats::SaveSetupPlayersChunk* chunk) {
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(chunk->count); ++i) {
        self->player_setups.Append(DirkPlayer());
    }
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(chunk->count); ++i) {
        TakePlayerRecord(self, chunk->players[i]);
    }
}

// The loading proper; the result.
std::uint32_t ReadSetup(GameSettings* self, std::uint32_t multiplayer) {
    CMapFile* file = self->map_file.get();
    self->local_player_id = kNoValue;
    self->multiplayer = static_cast<std::uint8_t>(multiplayer);
    self->is_host = 1;
    self->option2a = 0;
    self->by_clan = 0;
    self->teams.Clear();
    self->player_setups.Clear();
    self->net_ids.Clear();
    self->local_net_id = kNoValue;

    const auto* const header = GetChunk<fileformats::SaveHeaderChunk>(file, SaveChunk::Header);
    if (header == nullptr) {
        return kUnreadable;
    }
    self->map_name = header->map_name;
    ReleaseChunk(file, SaveChunk::Header);
    const auto* const players = GetChunk<fileformats::SaveSetupPlayersChunk>(file, SaveChunk::SetupPlayers);
    const auto* const game = GetChunk<fileformats::SaveSetup1AChunk>(file, SaveChunk::Setup1A);
    const auto* const options = GetChunk<fileformats::SaveSetup1BChunk>(file, SaveChunk::Setup1B);
    const auto* const objectives = GetChunk<fileformats::SaveSetup1EChunk>(file, SaveChunk::Setup1E);
    if (players == nullptr) {
        return kUnreadable;
    }
    if (objectives != nullptr && objectives->random_race_amazons != 0 && (g_config.get().HasAmazons() & 0xff) == 0) {
        return kNeedsAmazons;
    }
    TakeGameValues(self, game, options, objectives);
    TakePlayers(self, players);
    ReleaseChunk(file, SaveChunk::SetupPlayers);
    if (game != nullptr) {
        ReleaseChunk(file, SaveChunk::Setup1A);
    }
    if (options != nullptr) {
        ReleaseChunk(file, SaveChunk::Setup1B);
    }
    if (objectives != nullptr) {
        ReleaseChunk(file, SaveChunk::Setup1E);
    }
    if (self->multiplayer == 0) {
        self->SetupLocalPlayer(nullptr, 0);
    }
    return kLoaded;
}

}  // namespace

S3RE_METHOD(0x00432b00, GameSettings::LoadSaveGame);
S3RE_METHOD(0x004318a0, GameSettings::IsHost);
S3RE_METHOD(0x004318d0, GameSettings::IsMultiplayer);

// The first step of loading a savegame: opens the file and takes the game's setup from it (map name, players, teams,
// network ids, options), so that the game can then be started from it.
std::uint32_t GameSettings::LoadSaveGame(const std::string& path, std::uint32_t multiplayer) {
    is_savegame = 1;
    map_file = std::make_unique<CMapFile>(0);
    map_file->Open(&path, fileformats::kOpenRead);
    std::uint32_t result = kUnreadable;
    if (static_cast<std::int32_t>(map_file->GetError()) >= 0) {
        result = ReadSetup(this, multiplayer);
    }
    if (result != kLoaded) {
        map_file->Close();
        map_file.reset();
    }
    for (std::uint32_t i = 0; i < net_ids.size(); ++i) {
        const auto id = static_cast<std::uint32_t>(net_ids[i]);
        DebugLog(texts::kNetMapping, id, i);
    }
    return result;
}

// Whether this computer hosts the game being set up (savegames loaded here are always hosted).
std::uint32_t GameSettings::IsHost() {
    GameLock lock(&this->lock);
    return is_host;
}

// Whether the game being set up is a multiplayer game (single player allows F12 fast-forward and names the local player
// "you").
std::uint32_t GameSettings::IsMultiplayer() {
    GameLock lock(&this->lock);
    return multiplayer;
}

}  // namespace s3re::game
