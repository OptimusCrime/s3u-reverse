// Small accessors of the game settings (g_gameSettings, game_settings_layout.h). They take the settings' lock where the
// network threads use the value too.

#include "game/framework/virtuals.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/fileformats/map_file.h"
#include "game/framework/critical_section.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

// The random seed of the game being started (CLogicThread::OnStart seeds the simulation's random generator with it).
std::uint16_t GameSettings::GetRandomSeed() const { return seed; }

// Whether the game being set up is a savegame being loaded.
std::uint8_t GameSettings::IsSavegame() const { return is_savegame; }

// The second option of the new game (NewGame's argument 2).
std::uint8_t GameSettings::Option2A() const { return option2a; }

// Whether the local player's team is chosen by clan.
std::uint8_t GameSettings::ByClan() const { return by_clan; }

// Whether random races of this game include the Amazons.
std::uint8_t GameSettings::RandomRaceAmazons() const { return randomRaceAmazons; }

// Whether the goods objective of the "new game objectives" is on.
std::uint8_t GameSettings::GoodsObjective() const { return goods_objective; }

// Hands the network threads a text of the settings (probably the session or player name).
std::string* GameSettings::String18() {
    GameLock lock(&this->lock);
    return &string18;
}

// The id of the local player (saved with the setup).
std::uint32_t GameSettings::LocalPlayerId() {
    GameLock lock(&this->lock);
    return local_player_id;
}

// How many teams the game being set up has.
std::uint32_t GameSettings::TeamCount() {
    GameLock lock(&this->lock);
    return teams.size();
}

// Stores a value the console thread hands over at startup (meaning unknown).
void GameSettings::SetValue80(net::NetSession* value) {
    GameLock lock(&this->lock);
    value80 = value;
}

// Asks the network code to send the slot infos (player slots) again.
void GameSettings::RequestSlotInfos() {
    slot_infos_requested = 1;
    DebugLog(texts::kNetSendSlotInfosRequested);
}

// CFTPThread's done getter (0x4653c0) under the settings' type (S3RE_FOLDED, game/call.h; the method
// GameSettings::AreSlotInfosRequested): Whether the slot infos were asked for again (+0x8c).
std::uint8_t GameSettings::AreSlotInfosRequested() const { return slot_infos_requested; }

// Random-map chunk 5 (the same layout as in game_settings.cpp).
constexpr std::uint32_t kRandomMapChunkType = 5;

// Gives the network session the random map's parameters (size, symmetry, seed) and the game's seed.
void GameSettings::RandomMapParams(std::uint32_t* mapSize, std::uint32_t* field0c, std::uint32_t* symmetry,
                                   std::uint32_t* mapSeed, std::uint32_t* settingsSeed) const {
    const auto* chunk = static_cast<const fileformats::RandomMapChunk*>(map_file->GetChunk(kRandomMapChunkType, 0));
    if (chunk != nullptr) {
        *mapSize = chunk->map_size;
        *field0c = chunk->field0c;
        *symmetry = chunk->symmetry;
        *mapSeed = chunk->seed;
        map_file->ReleaseChunk(kRandomMapChunkType, 0);
    }
    // Reads the seed and the two bytes after it, as the original.
    std::uint32_t seed;
    std::memcpy(&seed, &this->seed, sizeof(seed));
    *settingsSeed = seed;
}

// Frees the map or savegame file once the world has been built from it.
void GameSettings::DeleteMapFile() { map_file.reset(); }

// A value of the settings the network code reads (unknown).
std::uint32_t GameSettings::ValueC8() { return valueC8; }

// Whether the first player of the setup has been given a party (probably: whether the setup has been filled in).
std::uint32_t GameSettings::FirstSetupHasParty() {
    constexpr std::uint32_t kNoParty = 0xffffffffu;
    GameLock lock(&this->lock);
    return !player_setups.empty() && player_setups[0].Party() != kNoParty ? 1 : 0;
}

S3RE_METHOD(0x00437050, GameSettings::GetRandomSeed);
S3RE_METHOD(0x004373c0, GameSettings::IsSavegame);
S3RE_METHOD(0x00435aa0, GameSettings::Option2A);
S3RE_METHOD(0x00435ab0, GameSettings::ByClan);
S3RE_METHOD(0x00437450, GameSettings::RandomRaceAmazons);
S3RE_METHOD(0x00437460, GameSettings::GoodsObjective);
S3RE_METHOD(0x00431880, GameSettings::String18);
S3RE_METHOD(0x00434cb0, GameSettings::LocalPlayerId);
S3RE_METHOD(0x00435660, GameSettings::TeamCount);
S3RE_METHOD(0x00435a70, GameSettings::SetValue80);
S3RE_METHOD(0x00437060, GameSettings::RequestSlotInfos);
S3RE_METHOD(0x00436f80, GameSettings::RandomMapParams);
S3RE_METHOD(0x00436f70, GameSettings::ValueC8);
S3RE_METHOD(0x00431900, GameSettings::FirstSetupHasParty);
S3RE_METHOD(0x004373d0, GameSettings::DeleteMapFile);

}  // namespace s3re::game
