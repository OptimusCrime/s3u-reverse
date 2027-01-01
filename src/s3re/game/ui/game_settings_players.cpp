// The player setups of the game settings, and saving the setup into a savegame (chunks: fileformats/savegame_chunks.h).
// The game has at most 20 players; only that many are saved.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/fileformats/map_file.h"
#include "game/fileformats/savegame_chunks.h"
#include "game/framework/critical_section.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "tooling/random_map_start.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::game {

using fileformats::CMapFile;
using fileformats::SaveChunk;

namespace {

// One record of chunk 0x14 from the local copy of a player setup.
void FillSavedPlayer(fileformats::SavedPlayerSetup& record, const DirkPlayer& setup, std::uint32_t index) {
    record.zero = 0;
    record.player_id = static_cast<std::uint8_t>(setup.player_id);
    record.index = static_cast<std::uint8_t>(index);
    record.party = static_cast<std::uint8_t>(setup.party);
    record.type = static_cast<std::uint8_t>(setup.type);
    record.race = static_cast<std::uint8_t>(setup.race);
    record.race_locked = setup.race_locked;
    record.zero_a = 0;
    for (std::uint32_t k = 0; k < 3; ++k) {
        record.saved_values[k] = setup.saved_values[k];
    }
}

template <typename Chunk>
void InitChunkHeader(Chunk& chunk, SaveChunk type) {
    chunk.key = static_cast<std::uint32_t>(type);  // sub index 0
    chunk.size = sizeof(Chunk);
}

void WriteChunk(CMapFile* file, SaveChunk type, const fileformats::ChunkHeader* chunk) {
    file->WriteChunk(static_cast<std::uint32_t>(type), 0, chunk);
}

}  // namespace

S3RE_METHOD(0x0049e8f0, DirkPlayer::DirkPlayer);
S3RE_METHOD(0x0049e9f0, DirkPlayer::DirkPlayer);
S3RE_METHOD(0x0049eaf0, DirkPlayer::DirkPlayer);  // the copy
S3RE_METHOD(0x0049ec80, DirkPlayer::~DirkPlayer);
S3RE_METHOD(0x0049edf0, DirkPlayer::operator=);
S3RE_METHOD(0x0049f120, DirkPlayer::Set);
S3RE_METHOD(0x004a01c0, DirkPlayer::LogSlot);

// All but the typed keys: a copy starts without any, an assignment keeps
// its own.
void DirkPlayer::CopyFields(const DirkPlayer& from) {
    net_player = from.net_player;
    id04 = from.id04;
    version = from.version;
    is_local = from.is_local;
    player_id = from.player_id;
    party = from.party;
    name = from.name;
    chat_line = from.chat_line;
    ready = from.ready;
    sync_flags = from.sync_flags;
    type = from.type;
    slot_locked = from.slot_locked;
    race = from.race;
    race_locked = from.race_locked;
    requested_race = from.requested_race;
    requested_party = from.requested_party;
    request_stamp = from.request_stamp;
    ping_count = from.ping_count;
    std::copy(std::begin(from.ping_times), std::end(from.ping_times), ping_times);
    ping_next = from.ping_next;
    std::copy(std::begin(from.saved_values), std::end(from.saved_values), saved_values);
    colour = from.colour;
    clan = from.clan;
    clan_text = from.clan_text;
}

DirkPlayer& DirkPlayer::operator=(const DirkPlayer& from) {
    if (this != &from) {
        CopyFields(from);
    }
    return *this;
}

// Fills in a player setup when the game settings are built, loaded or received (type, team, race, start position and
// colour).
void DirkPlayer::Set(std::uint32_t newType, std::uint32_t newSlotLocked, std::uint32_t newParty, std::uint32_t newRace,
                     std::uint32_t newRaceLocked, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                     std::uint32_t newColour) {
    tooling::ApplyHumanRaceOverride(newType, newParty, newRace, newRaceLocked);
    slot_locked = static_cast<std::uint8_t>(newSlotLocked);
    type = newType;
    party = newParty;
    if (requested_party == kUnset) {
        requested_party = newParty;
    }
    race = newRace;
    if (requested_race == kUnset) {
        requested_race = newRace;
    }
    race_locked = static_cast<std::uint8_t>(newRaceLocked);
    saved_values[0] = a;
    saved_values[1] = b;
    saved_values[2] = c;
    colour = newColour;
}

// Writes one player's setup to the debug log ("SLOT: Ids: ...") when the game settings are built or loaded.
void DirkPlayer::LogSlot() const {
    DebugLog(texts::kSlotLog, player_id, id04, version, party, type, race, clan, clan_text.c_str());
}

S3RE_METHOD(0x004351e0, GameSettings::PlayerSetup);
S3RE_METHOD(0x00433490, GameSettings::SaveSetup);
S3RE_METHOD(0x00435590, GameSettings::HasPlayerId);
S3RE_METHOD(0x00435390, GameSettings::PlayerSetupById);

// One player's setup by its number (outside the list the nearest).
DirkPlayer* GameSettings::PlayerSetup(std::int32_t index) {
    const GameLock locked(&this->lock);
    return &player_setups.At(index);
}

std::int32_t GameSettings::SetupIndexOf(std::uint32_t id) {
    for (std::uint32_t i = 0; i < player_setups.size(); ++i) {
        if (player_setups[i].player_id == id) {
            return static_cast<std::int32_t>(i);
        }
    }
    return -1;
}

// Finds the setup of the player with a network id (the first setup when there is none).
DirkPlayer* GameSettings::PlayerSetupById(std::uint32_t id) {
    const GameLock locked(&this->lock);
    return &player_setups.At(SetupIndexOf(id));
}

// Whether a player with this network id is in the game setup.
bool GameSettings::HasPlayerId(std::uint32_t id) {
    const GameLock locked(&this->lock);
    return SetupIndexOf(id) >= 0;
}

// Writes the game setup (the players, the local player, the game's id, the start goods and the other options) into a
// savegame.
void GameSettings::SaveSetup(CMapFile* file, std::uint32_t tick, std::uint32_t seed) {
    // Chunk 0x14: the count, then one record per player setup.
    fileformats::SaveSetupPlayersChunk players;
    std::memset(&players, 0, sizeof(players));
    InitChunkHeader(players, SaveChunk::SetupPlayers);
    players.count = player_setups.size();
    for (std::uint32_t i = 0; i < std::min<std::uint32_t>(player_setups.size(), fileformats::kSavedPlayerSetups); ++i) {
        FillSavedPlayer(players.players[i], player_setups[i], i);
    }
    WriteChunk(file, SaveChunk::SetupPlayers, &players);
    DebugLog(texts::kSavingLocalPlayerId, local_player_id);

    fileformats::SaveSetup1AChunk setup1A;
    std::memset(&setup1A, 0, sizeof(setup1A));
    InitChunkHeader(setup1A, SaveChunk::Setup1A);
    setup1A.local_player_id = local_player_id;
    for (std::uint32_t k = 0; k < 4; ++k) {
        setup1A.game_guid[k] = game_guid[k];
    }
    setup1A.tick = tick;
    setup1A.seed = static_cast<std::uint16_t>(seed);
    WriteChunk(file, SaveChunk::Setup1A, &setup1A);

    fileformats::SaveSetup1BChunk setup1B;
    InitChunkHeader(setup1B, SaveChunk::Setup1B);
    setup1B.silence_choice = silence_choice;
    setup1B.start_goods = start_goods;
    WriteChunk(file, SaveChunk::Setup1B, &setup1B);

    fileformats::SaveSetup1EChunk setup1E;
    InitChunkHeader(setup1E, SaveChunk::Setup1E);
    setup1E.random_race_amazons = randomRaceAmazons;
    setup1E.goods_objective = goods_objective;
    WriteChunk(file, SaveChunk::Setup1E, &setup1E);
}

}  // namespace s3re::game
